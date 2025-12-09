#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Camera pins for ESP32-CAM-MB
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define FLASH_GPIO_NUM     4

// WiFi credentials (same as main ESP32)
const char* SSID = "realme 6";
const char* PASSWORD = "12345678";

// Main server details - CHANGE THIS TO YOUR MAIN ESP32 IP
String MAIN_SERVER = "http://10.97.18.238"; // UPDATE THIS!
WebServer server(80);

bool cameraInitialized = false;
bool isCapturing = false;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(5000);
  
  Serial.println("\n╔════════════════════════════════════╗");
  Serial.println("║  📸 ESP32-CAM Photo Capture Server ║");
  Serial.println("╚════════════════════════════════════╝\n");
  
  // Connect to WiFi with DHCP
  connectToWiFi();
  
  // Initialize camera
  initializeCamera();
  
  // Setup HTTP server endpoints
  setupHTTPServer();
  
  Serial.println("\n✅ ESP32-CAM Ready!");
  Serial.println("📸 Camera Server Endpoints:");
  Serial.println("   POST /capture - Trigger 7-second photo burst");
  Serial.println("   GET /status - Check camera status");
  Serial.println("   POST /config - Update server IP");
  Serial.println("\n⚠️  IMPORTANT: Update MAIN_SERVER variable with your main ESP32 IP!");
  Serial.println("    Current: " + MAIN_SERVER);
}

void connectToWiFi() {
  Serial.println("📡 Connecting to WiFi: " + String(SSID));
  
  WiFi.begin(SSID, PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(1000);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("📱 ESP32-CAM IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.println("\n💡 Configure this IP in your main ESP32 code:");
    Serial.println("   String CAMERA_IP = \"http://" + WiFi.localIP().toString() + "\";");
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
  }
}

void initializeCamera() {
  Serial.println("\n🔧 Initializing camera...");
  
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  // Use lower resolution for better reliability
  config.frame_size = FRAMESIZE_VGA;  // 640x480 - more reliable
  config.jpeg_quality = 12;           // Medium quality
  config.fb_count = 1;
  
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed with error 0x%x\n", err);
    return;
  }
  
  // Configure flash LED
  pinMode(FLASH_GPIO_NUM, OUTPUT);
  digitalWrite(FLASH_GPIO_NUM, LOW);
  
  cameraInitialized = true;
  Serial.println("✅ Camera initialized successfully");
  Serial.println("   Resolution: VGA (640x480)");
  Serial.println("   Quality: 12 (medium quality)");
}

void setupHTTPServer() {
  // Root endpoint - status page
  server.on("/", HTTP_GET, []() {
    String html = "<!DOCTYPE html><html><head><style>";
    html += "body{font-family:Arial;padding:20px;background:#1a1a1a;color:#0f0;}";
    html += "h1{color:#0f0;} .info{background:#003300;padding:15px;border-radius:8px;margin:10px 0;}";
    html += ".status{display:inline-block;padding:5px 10px;border-radius:5px;}";
    html += ".ok{background:#004400;} .error{background:#440000;color:#f00;}";
    html += "</style></head><body>";
    html += "<h1>📸 MediSync Camera Server</h1>";
    html += "<div class='info'>";
    html += "<p><strong>Status:</strong> <span class='status " + String(cameraInitialized ? "ok" : "error") + "'>";
    html += cameraInitialized ? "✅ Ready" : "❌ Error";
    html += "</span></p>";
    html += "<p><strong>IP Address:</strong> " + WiFi.localIP().toString() + "</p>";
    html += "<p><strong>Main Server:</strong> " + MAIN_SERVER + "</p>";
    html += "<p><strong>Currently Capturing:</strong> " + String(isCapturing ? "Yes 📸" : "No") + "</p>";
    html += "</div>";
    html += "<div class='info'><h3>API Endpoints:</h3><ul>";
    html += "<li><code>POST /capture</code> - Trigger 7-second photo burst</li>";
    html += "<li><code>GET /status</code> - Get camera status (JSON)</li>";
    html += "<li><code>POST /config</code> - Update main server IP</li>";
    html += "</ul></div>";
    html += "</body></html>";
    
    server.send(200, "text/html", html);
  });

  // Capture endpoint - triggers 7-second photo burst
  server.on("/capture", HTTP_POST, handleCaptureRequest);

  // Status endpoint (JSON)
  server.on("/status", HTTP_GET, []() {
    JsonDocument doc;
    doc["status"] = "online";
    doc["camera_initialized"] = cameraInitialized;
    doc["is_capturing"] = isCapturing;
    doc["ip_address"] = WiFi.localIP().toString();
    doc["main_server"] = MAIN_SERVER;
    
    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
  });

  // Config endpoint to update main server IP
  server.on("/config", HTTP_POST, handleConfigUpdate);

  // Start server
  server.begin();
  Serial.println("✅ HTTP server started on port 80");
}

void handleConfigUpdate() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Missing request body\"}");
    return;
  }
  
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  if (error) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  String newServer = doc["main_server"];
  if (newServer.length() > 0) {
    MAIN_SERVER = newServer;
    Serial.println("✅ Updated main server to: " + MAIN_SERVER);
    server.send(200, "application/json", "{\"success\":true, \"main_server\":\"" + MAIN_SERVER + "\"}");
  } else {
    server.send(400, "application/json", "{\"error\":\"Invalid server URL\"}");
  }
}

void handleCaptureRequest() {
  if (isCapturing) {
    server.send(409, "application/json", "{\"error\":\"Camera is already capturing\"}");
    return;
  }
  
  if (!cameraInitialized) {
    server.send(503, "application/json", "{\"error\":\"Camera not initialized\"}");
    return;
  }
  
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Missing request body\"}");
    return;
  }
  
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  if (error) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }
  
  String historyId = doc["history_id"];
  if (historyId.length() == 0) {
    server.send(400, "application/json", "{\"error\":\"Missing history_id\"}");
    return;
  }
  
  // Send immediate 202 response, then start capture in background
  server.send(202, "application/json", "{\"success\":true, \"message\":\"Photo burst started\", \"duration_seconds\":7}");
  
  // Start 7-second capture process
  captureBurstPhotos(historyId);
}

void captureBurstPhotos(String historyId) {
  isCapturing = true;
  
  Serial.println("\n╔════════════════════════════════════════════╗");
  Serial.println("║  📸 STARTING 7-SECOND PHOTO BURST         ║");
  Serial.println("╚════════════════════════════════════════════╝");
  Serial.println("History ID: " + historyId);
  Serial.println("Duration: 7 seconds (1 photo per second)\n");
  
  int successfulUploads = 0;
  int failedUploads = 0;
  
  for (int i = 0; i < 7; i++) {
    Serial.printf("📷 [%d/7] Capturing frame %d... ", i + 1, i);
    
    // Turn on flash for better lighting
    digitalWrite(FLASH_GPIO_NUM, HIGH);
    delay(100); // Let flash stabilize
    
    // Capture frame
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("❌ FAILED - Camera error");
      digitalWrite(FLASH_GPIO_NUM, LOW);
      failedUploads++;
      delay(1000);
      continue;
    }
    
    // Turn off flash immediately after capture
    digitalWrite(FLASH_GPIO_NUM, LOW);
    
    Serial.printf("✓ Captured (%d bytes) ", fb->len);
    
    // Upload to main server
    if (uploadImageToServer(fb, historyId, i)) {
      successfulUploads++;
      Serial.println("✅ Uploaded");
    } else {
      failedUploads++;
      Serial.println("❌ Upload failed");
    }
    
    // Return the frame buffer back to driver
    esp_camera_fb_return(fb);
    
    // Wait 1 second between photos (except after the last one)
    if (i < 6) {
      delay(1000);
    }
  }
  
  Serial.println("\n╔════════════════════════════════════════════╗");
  Serial.println("║  ✅ PHOTO BURST COMPLETED                 ║");
  Serial.println("╚════════════════════════════════════════════╝");
  Serial.printf("   Successful: %d/%d\n", successfulUploads, 7);
  Serial.printf("   Failed: %d/%d\n\n", failedUploads, 7);
  
  isCapturing = false;
}

// 🔥 FIXED: Use multipart/form-data instead of raw binary
bool uploadImageToServer(camera_fb_t* fb, String historyId, int sequence) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("(WiFi disconnected) ");
    return false;
  }
  
  HTTPClient http;
  String url = MAIN_SERVER + "/api/uploadImage";
  
  // Create multipart boundary
  String boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW";
  
  http.begin(url);
  http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);
  http.addHeader("X-History-Id", historyId);
  http.addHeader("X-Sequence", String(sequence));
  http.setTimeout(15000);
  
  // Build multipart body
  String bodyStart = "--" + boundary + "\r\n";
  bodyStart += "Content-Disposition: form-data; name=\"image\"; filename=\"" + String(sequence) + ".jpg\"\r\n";
  bodyStart += "Content-Type: image/jpeg\r\n\r\n";
  
  String bodyEnd = "\r\n--" + boundary + "--\r\n";
  
  // Calculate total size
  int totalSize = bodyStart.length() + fb->len + bodyEnd.length();
  
  // Create buffer with full multipart request
  uint8_t* buffer = (uint8_t*)malloc(totalSize);
  if (!buffer) {
    Serial.print("(Memory allocation failed) ");
    http.end();
    return false;
  }
  
  // Copy parts into buffer
  memcpy(buffer, bodyStart.c_str(), bodyStart.length());
  memcpy(buffer + bodyStart.length(), fb->buf, fb->len);
  memcpy(buffer + bodyStart.length() + fb->len, bodyEnd.c_str(), bodyEnd.length());
  
  // Send request
  int httpResponseCode = http.POST(buffer, totalSize);
  
  // Free buffer
  free(buffer);
  
  bool success = (httpResponseCode == 200);
  
  if (success) {
    Serial.printf("(HTTP %d) ", httpResponseCode);
  } else {
    Serial.printf("(HTTP %d - ERROR) ", httpResponseCode);
    String errorResponse = http.getString();
    if (errorResponse.length() > 0 && errorResponse.length() < 200) {
      Serial.print("Response: " + errorResponse + " ");
    }
  }
  
  http.end();
  return success;
}

void loop() {
  server.handleClient();
  delay(2);
}