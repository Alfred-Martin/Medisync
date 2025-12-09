#include <HTTPClient.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <sqlite3.h>
#include <time.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <DHT.h>
#include <esp_task_wdt.h>
#include <vector>
#include <algorithm>

// ==================== HARDWARE PIN DEFINITIONS ====================

// DHT11 Sensor
#define DHTPIN 12
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Individual IR Sensors (one per servo) - FIXED: No duplicate pins
const int irPins[5] = {25, 33, 32, 35, 34}; // Fixed: Changed duplicate pins 34 to 26,27

// Servos (5 total) - 180° servos
const int servoPins[5] = {4, 16, 17, 5, 18};
Servo servos[5];

// RGB LED
const int RGB_RED = 19;
const int RGB_GREEN = 15;
const int RGB_BLUE = 2;

// Piezo Buzzer
const int BUZZER_PIN = 13;

// ==================== CAMERA CONFIGURATION ====================
String CAMERA_IP = "http://192.168.1.58"; // UPDATE WITH ESP32-CAM IP
bool cameraConfigured = false;

// ==================== HARDWARE MODULES ====================
LiquidCrystal_I2C lcd(0x27, 16, 2); // I2C address for LCD

// ==================== HARDWARE CONTROL VARIABLES ====================
// Servo Control Variables
bool alarmActive = false;
bool alarmTriggeredToday = false;
int lastTriggeredDay = -1;
int currentServoIndex = -1;
const unsigned long SERVO_PAUSE = 3000;

// Buzzer Timing Variables
unsigned long buzzerStartTime = 0;
bool buzzing = false;
bool buzzerActive = false;
int buzzStep = 0;
int buzzCount = 0;

unsigned long lastBuzzerToggle = 0;
bool buzzerState = false;

// Timing Variables
unsigned long lastLCDUpdate = 0;
unsigned long lastDHTRead = 0;
const unsigned long LCD_INTERVAL = 500;
const unsigned long DHT_INTERVAL = 60000;

// Sensor Data (Shared with Web Server)
float currentTemperature = 0;
float currentHumidity = 0;
bool isObjectDetected = false;

// Humidity threshold for blue LED alert
const float HUMIDITY_THRESHOLD = 70.0; // Adjust as needed
String systemStatus = "Initializing";

static int pillsToDispense = 0; // Total pills to dispense
static int pillsDispensed = 0;  // Pills dispensed so far

// ==================== NETWORK & COMMUNICATION CONFIGURATION ====================

struct ScheduledDispense
{
  int containerId;
  int servoIndex;
  String medicineName;
  int quantity;
  bool completed;
  unsigned long completedTime;
  unsigned long dispenseStartTime; // NEW: Track when dispense started
};

std::vector<ScheduledDispense> todaysDispenseQueue;
std::vector<ScheduledDispense> pendingDispenseQueue; // NEW: Containers waiting to dispense
int currentDispenseIndex = -1;

// Cooldown tracking structure
struct ContainerCooldown
{
  int containerId;
  unsigned long lastTriggerTime;
  int lastTriggerHour;
  int lastTriggerMinute;
};

std::vector<ContainerCooldown> containerCooldowns;

// ==================== 📶 MULTI-WIFI CONFIGURATION ====================
// Add as many WiFi networks as you need - ESP32 will try each one

struct WiFiNetwork
{
  const char *ssid;
  const char *password;
};

// 🔥 ADD YOUR NETWORKS HERE (you can add 10+ networks if needed)
WiFiNetwork wifiNetworks[] = {
    {"Converge_2.4GHz_EB55", "Rc3nCE5c"}, // Home network
    {"HUAWEI-VXz4_plus", "Ntn3yqpz"},
    {"POCO F5", "1234567890"},
    {"realme 6", "12345678"},
    {"Rudnie", "Rudnie123"},
    {"PCUDCOI 3960", "123456789"},
    {"PCU_STUDENT"},
    {"POCO X6 Pro 5G", "cutekasirjose"}};

const int NUM_WIFI_NETWORKS = sizeof(wifiNetworks) / sizeof(wifiNetworks[0]);

// NTP Configuration (Philippines UTC+8)
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 8 * 3600;
const int daylightOffset_sec = 0;

// SIM800L Configuration - FIXED: Changed pins to avoid conflicts
#define SIM800_TX 27  // Changed from 16 to avoid conflict
#define SIM800_RX 26  // Changed from 17 to avoid conflict
#define SIM800_RST 14 // Changed from 5 to avoid conflict

HardwareSerial sim800(1);
bool sim800Ready = false;
String lastSMSError = "";

// ==================== SERVER & DATABASE ====================
WebServer server(80);
sqlite3 *db;
const char *DB_PATH = "/littlefs/medisync.db";
const char *API_KEY = "medisync2024";

// ==================== SCHEDULE & SMS MANAGEMENT ====================
unsigned long lastScheduleCheck = 0;
const unsigned long SCHEDULE_CHECK_INTERVAL = 5000;
static unsigned long nextDispenseStartTime = 0;
bool pendingDispenseWaiting = false;
std::vector<String> sentSMSToday;

unsigned long lastSMSAttempt = 0;
const unsigned long SMS_COOLDOWN = 120000;

// Add at top with other globals
unsigned long lastWebRequest = 0;
const unsigned long WEB_REQUEST_TIMEOUT = 5000; // 5 seconds max per request

// Add this check in ALL web handlers
bool checkWebTimeout()
{
  if (millis() - lastWebRequest > WEB_REQUEST_TIMEOUT)
  {
    lastWebRequest = millis();
    esp_task_wdt_reset();
    return true;
  }
  return false;
}

// ==================== FORWARD DECLARATIONS ====================

// Network Functions
void setupRoutes();
void initNTP();

// Camera Functions ← ADD THIS SECTION
void handleTriggerCamera();
void handleUploadImage();
void handleGetImages();
void handleCameraConfig();
void triggerCameraCapture(String historyId);

// Queue Management Functions
void addToPendingQueue(ScheduledDispense dispense);
void startNextDispense();
void finishCurrentDispense();
void debugQueueStatus();
String getCurrentDateTime();
String getCurrentTime();
String getCurrentDate();
int getCurrentDayOfWeek();
bool initSIM800();
String sendATCommand(String cmd, int timeout);
bool sendSMS(String number, String message);
String formatPhoneNumber(String number, String format);
void checkMedicationSchedule();
String generateSMSMessage(String patientName, String medicine, int quantity, String time, int container, int minutesUntil);
bool initDB();

bool shouldDispenseNow(int startHour, int startMinute, int intervalHours, int intervalMinutes);
// Hardware Functions
void initHardware();
void updateLCD();
void readDHT();
void checkProximity();
void handleAlarmSystem();
void populateTodaysDispenseQueue();
void controlServo(int servoIndex, int angle);
void setRGBColor(int red, int green, int blue);
void activateBuzzer(bool activate);

// API Handlers
void getContainers();
void saveContainer();
void deleteContainer();
void getHistory();
void saveHistory();
void deleteHistory();
void getRefill();
void saveRefill();
void deleteRefill();
void getContacts();
void saveContact();
void deleteContact();
void getSettings();
void saveSettings();
void backupDB();
void resetData();
void debugPage();
void testSMS();
void getSMSStatus();

// Web Server Hardware Control Handlers
void handleControlServo();
void handleGetSensorData();
void handleGetSystemStatus();
void handleSetAlarmTime();
void handleRoot();

// Helper Functions
String formatTimeFromMinutes(int totalMinutes);
bool isContainerInCooldown(int containerId);
void addContainerToCooldown(int containerId);
void testIRSensorsContinuous()
{
  static unsigned long lastPrint = 0;

  if (millis() - lastPrint >= 500)
  { // Print every 500ms
    lastPrint = millis();

    Serial.println("\n🔍 LIVE IR SENSOR READINGS:");
    for (int i = 0; i < 5; i++)
    {
      int reading = digitalRead(irPins[i]);
      Serial.printf("  Sensor %d (Pin %d): %s %s\n",
                    i + 1,
                    irPins[i],
                    reading == HIGH ? "HIGH ✋" : "LOW  ⚫",
                    reading == HIGH ? "← HAND DETECTED!" : "");
    }
    Serial.println("─────────────────────────────");
  }
}
// ==================== TIME FUNCTIONS ====================

String getCurrentDateTime()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    return "Time Error";
  }

  char buffer[20];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buffer);
}

String getCurrentTime()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    return "00:00";
  }

  char buffer[10];
  strftime(buffer, sizeof(buffer), "%H:%M", &timeinfo);
  return String(buffer);
}

String getCurrentDate()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    return "1970-01-01";
  }

  char buffer[12];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d", &timeinfo);
  return String(buffer);
}

int getCurrentDayOfWeek()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    return 0;
  }
  return timeinfo.tm_wday;
}
// Add this function after forward declarations
void printIRStates()
{
  Serial.println("\n=== IR SENSOR STATUS ===");
  for (int i = 0; i < 5; i++)
  {
    int irValue = digitalRead(irPins[i]);
    Serial.printf("  IR Sensor %d (Pin %d): %s (raw=%d)\n",
                  i + 1, irPins[i],
                  irValue == LOW ? "DETECTED 🤚" : "CLEAR    ",
                  irValue);
  }
  Serial.println("========================\n");
}
// ==================== HARDWARE CONTROL FUNCTIONS ====================

String formatTimeFromMinutes(int totalMinutes)
{
  int hours = totalMinutes / 60;
  int minutes = totalMinutes % 60;
  char buffer[6];
  snprintf(buffer, sizeof(buffer), "%02d:%02d", hours, minutes);
  return String(buffer);
}

// Servo control function
void controlServo(int servoIndex, int angle)
{
  if (servoIndex < 0 || servoIndex >= 5)
  {
    Serial.printf("❌ Invalid servo index: %d\n", servoIndex);
    return;
  }

  Serial.printf("🔧 Controlling Servo %d to %d°\n", servoIndex + 1, angle);

  if (!servos[servoIndex].attached())
  {
    servos[servoIndex].attach(servoPins[servoIndex]);
    delay(100);
  }

  servos[servoIndex].write(angle);
  delay(500); // Wait for servo to reach position

  // Detach to prevent jitter
  servos[servoIndex].detach();

  Serial.printf("✓ Servo %d set to %d°\n", servoIndex + 1, angle);
}

// RGB LED control
void setRGBColor(int red, int green, int blue)
{
  analogWrite(RGB_RED, 255 - red); // Common anode - invert logic
  analogWrite(RGB_GREEN, 255 - green);
  analogWrite(RGB_BLUE, 255 - blue);
}

// Buzzer control
void activateBuzzer(bool activate)
{
  buzzing = activate;
  if (activate)
  {
    digitalWrite(BUZZER_PIN, HIGH);
    buzzerStartTime = millis();
  }
  else
  {
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// ==================== SETUP FUNCTION ====================
void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println("⏱️  Configuring watchdog timer (30 seconds)...");
  esp_task_wdt_init(30, true);
  esp_task_wdt_add(NULL);
  Serial.println("✅ Watchdog configured");

  Serial.println("\n╔═══════════════════════════════════╗");
  Serial.println("║  MediSync + Hardware System v4.0  ║");
  Serial.println("╚═══════════════════════════════════╝\n");
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());

  // Initialize LCD first for status display
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Booting...       ");

  // Initialize hardware components
  initHardware();

  // Initialize LittleFS
  lcd.setCursor(0, 1);
  lcd.print("Init Storage...  ");
  if (!LittleFS.begin(true))
  {
    Serial.println("✗ LittleFS Mount Failed");
    lcd.setCursor(0, 1);
    lcd.print("Storage Error!   ");
    return;
  }
  Serial.println("✓ LittleFS mounted");

  // Initialize database
  lcd.setCursor(0, 1);
  lcd.print("Init Database... ");
  if (!initDB())
  {
    Serial.println("✗ Database init failed");
    lcd.setCursor(0, 1);
    lcd.print("DB Error!        ");
    return;
  }
  Serial.println("✓ Database ready");

  Serial.println("\n✅ Alarm system will use container schedules");

  // ==================== 📶 MULTI-WIFI CONNECTION ====================
  lcd.setCursor(0, 1);
  lcd.print("Scanning WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);

  Serial.println("\n📡 ===== MULTI-WIFI SCAN =====");
  Serial.printf("Total configured networks: %d\n", NUM_WIFI_NETWORKS);

  // Scan for available networks
  int numNetworks = WiFi.scanNetworks();
  Serial.printf("Found %d WiFi networks nearby\n\n", numNetworks);

  bool connected = false;

  // Try each configured network in order
  for (int i = 0; i < NUM_WIFI_NETWORKS && !connected; i++)
  {
    Serial.printf("[%d/%d] Checking: %s\n", i + 1, NUM_WIFI_NETWORKS, wifiNetworks[i].ssid);

    // Check if this network is in range
    bool networkFound = false;
    for (int j = 0; j < numNetworks; j++)
    {
      if (WiFi.SSID(j) == wifiNetworks[i].ssid)
      {
        networkFound = true;
        Serial.printf("  ✅ Found! Signal: %d dBm\n", WiFi.RSSI(j));
        break;
      }
    }

    if (!networkFound)
    {
      Serial.println("  ⚠️  Not in range, skipping...");
      continue;
    }

    // Try to connect
    Serial.printf("  🔄 Attempting connection...\n");
    lcd.setCursor(0, 1);
    lcd.print("Trying WiFi...  ");

    WiFi.begin(wifiNetworks[i].ssid, wifiNetworks[i].password);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20)
    { // 10 seconds max per network
      delay(500);
      Serial.print(".");
      attempts++;
      esp_task_wdt_reset();
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
      connected = true;
      Serial.println("  ✅✅✅ CONNECTED! ✅✅✅");
      Serial.printf("  Network: %s\n", wifiNetworks[i].ssid);
      Serial.printf("  IP Address: %s\n", WiFi.localIP().toString().c_str());
      Serial.printf("  Signal Strength: %d dBm\n\n", WiFi.RSSI());

      lcd.setCursor(0, 1);
      lcd.print("WiFi: Connected!");
      delay(2000);
      break;
    }
    else
    {
      Serial.println("  ❌ Failed to connect\n");
      WiFi.disconnect();
      delay(100);
    }
  }

  if (!connected)
  {
    Serial.println("❌ ALL WIFI NETWORKS FAILED");
    Serial.println("⚠️  RUNNING IN OFFLINE MODE");
    Serial.println("Available networks were:");
    for (int i = 0; i < numNetworks; i++)
    {
      Serial.printf("  • %s (Signal: %d dBm)\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i));
    }

    lcd.setCursor(0, 1);
    lcd.print("No WiFi Found!  ");
    delay(3000);
  }
  else
  {
    Serial.println("✅ WiFi Connection Successful!");
    Serial.print("🌐 IP Address: ");
    Serial.println(WiFi.localIP());

    lcd.setCursor(0, 1);
    lcd.print("WiFi: Ready     ");
    delay(2000);

    // NOW initialize time sync
    Serial.println("\n🕐 Initializing NTP Time Sync...");

    const char *ntpServer1 = "pool.ntp.org";
    const char *ntpServer2 = "time.nist.gov";
    const char *ntpServer3 = "time.google.com";

    Serial.println("Configuring time with NTP servers...");
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer1, ntpServer2, ntpServer3);

    Serial.print("Waiting for NTP time sync: ");

    struct tm timeinfo;
    int ntpRetries = 0;
    int ntpMaxRetries = 40; // 40 seconds for NTP

    while (!getLocalTime(&timeinfo) && ntpRetries < ntpMaxRetries)
    {
      if (ntpRetries % 5 == 0)
      {
        Serial.print("[");
        Serial.print(ntpRetries);
        Serial.print("s]");
      }
      delay(1000);
      ntpRetries++;
      esp_task_wdt_reset(); // ✅ Reset watchdog during NTP sync too
    }

    Serial.println();

    if (ntpRetries < ntpMaxRetries)
    {
      Serial.println("✓✓✓ NTP TIME SYNCHRONIZED ✓✓✓");
      Serial.print("Current Date/Time: ");
      Serial.println(getCurrentDateTime());

      // ✅ Populate today's dispense queue
      Serial.println("\n🔄 Initializing today's medication queue...");
      populateTodaysDispenseQueue();

      // VERIFY IT WORKED:
      Serial.println("\n╔═══ QUEUE POPULATION CHECK ═══╗");
      Serial.printf("  Today's Queue Size: %d\n", todaysDispenseQueue.size());
      if (todaysDispenseQueue.size() == 0)
      {
        Serial.println("  ⚠️⚠️⚠️ QUEUE IS EMPTY! THIS IS A PROBLEM! ⚠️⚠️⚠️");
      }
      for (size_t i = 0; i < todaysDispenseQueue.size(); i++)
      {
        Serial.printf("    [%d] Container %d - %s\n",
                      i,
                      todaysDispenseQueue[i].containerId,
                      todaysDispenseQueue[i].medicineName.c_str());
      }
      Serial.println("╚═══════════════════════════════╝\n");
    }
    else
    {
      Serial.println("\n⌚ NTP SYNC FAILED after 40 seconds");
      Serial.println("⚠️ Using system time (may be incorrect)");
    }

    Serial.println("\n🔍 NTP DEBUG INFO:");
    Serial.print("WiFi Status: ");
    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.println("✓ Connected");
      Serial.print("IP: ");
      Serial.println(WiFi.localIP());
    }
    else
    {
      Serial.println("✗ NOT Connected");
    }

    if (getLocalTime(&timeinfo))
    {
      Serial.print("Current Time: ");
      Serial.println(getCurrentDateTime());
    }
    else
    {
      Serial.println("✗ Time not set");
    }

    IPAddress ntpIP;
    if (WiFi.hostByName("pool.ntp.org", ntpIP))
    {
      Serial.print("✓ pool.ntp.org resolves to: ");
      Serial.println(ntpIP);
    }
    else
    {
      Serial.println("✗ Cannot resolve pool.ntp.org (DNS issue?)");
    }

    // Debug: Print all configured containers
    Serial.println("\n📋 CONFIGURED CONTAINERS:");
    sqlite3_stmt *debugStmt;
    sqlite3_prepare_v2(db, "SELECT id, medicine_name, start_time, interval_hours, interval_minutes, selected_days FROM containers", -1, &debugStmt, 0);
    while (sqlite3_step(debugStmt) == SQLITE_ROW)
    {
      Serial.printf("Container %d: %s | Start: %s | Interval: %dh %dm | Days: %s\n",
                    sqlite3_column_int(debugStmt, 0),
                    sqlite3_column_text(debugStmt, 1),
                    sqlite3_column_text(debugStmt, 2),
                    sqlite3_column_int(debugStmt, 3),
                    sqlite3_column_int(debugStmt, 4),
                    sqlite3_column_text(debugStmt, 5));
    }
    sqlite3_finalize(debugStmt);
  }

  // Initialize SIM800L
  lcd.setCursor(0, 1);
  lcd.print("Init SIM800L... ");

  // ============================================
  // SIM800L PRE-FLIGHT CHECK
  // ============================================
  Serial.println("\n📱 === SIM800L PRE-FLIGHT CHECK ===");
  Serial.println("Pin Configuration:");
  Serial.println("  TX Pin: GPIO " + String(SIM800_TX) + " → SIM800L RX");
  Serial.println("  RX Pin: GPIO " + String(SIM800_RX) + " → SIM800L TX");
  Serial.println("  RST Pin: GPIO " + String(SIM800_RST));
  Serial.println("\n⚠️  CRITICAL POWER REQUIREMENTS:");
  Serial.println("  ❌ DO NOT power from ESP32's 3.3V pin!");
  Serial.println("  ✅ Use 3.7-4.2V supply (Li-ion battery or regulator)");
  Serial.println("  ✅ Peak current: 2A (use 100µF+ capacitor)");
  Serial.println("  ✅ Connect GND: ESP32 ↔ SIM800L ↔ Power Supply");
  Serial.println("\n🔌 Hardware Checklist:");
  Serial.println("  [ ] Antenna connected?");
  Serial.println("  [ ] SIM card inserted?");
  Serial.println("  [ ] SIM PIN disabled?");
  Serial.println("  [ ] Power supply adequate?");
  Serial.println("=====================================\n");

  sim800Ready = initSIM800();

  if (sim800Ready)
  {
    Serial.println("✅ SIM800L ready for SMS");
    lcd.setCursor(0, 1);
    lcd.print("SMS: Ready      ");
  }
  else
  {
    Serial.println("❌ SIM800L initialization failed - SMS disabled");
    Serial.println("Error: " + lastSMSError);
    lcd.setCursor(0, 1);
    lcd.print("SMS: Failed     ");
  }
  delay(1000);

  // Setup web server routes
  setupRoutes();

  server.on("/api/manualDispense", HTTP_POST, []()
            {
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"Missing request body\"}");
        return;
    }
    
    JsonDocument doc;
    if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }
    
    int containerId = doc["container"];
    
    if (containerId < 1 || containerId > 5) {
        server.send(400, "application/json", "{\"error\":\"Invalid container ID (1-5)\"}");
        return;
    }
    
    Serial.println("\n╔═══════════════════════════════════════════════════════════╗");
    Serial.println("║  🎯 MANUAL DISPENSE TRIGGERED (User clicked button)     ║");
    Serial.println("╚═══════════════════════════════════════════════════════════╝");
    Serial.printf("   Container: %d\n", containerId);
    
    // Create dispense item from database
    ScheduledDispense manualDispense;
    manualDispense.containerId = containerId;
    manualDispense.servoIndex = containerId - 1;
    manualDispense.completed = false;
    manualDispense.completedTime = 0;
    manualDispense.dispenseStartTime = 0;
    
    // Load container config
    sqlite3_stmt *stmt;
    sqlite3_prepare_v2(db, 
        "SELECT medicine_name, quantity FROM containers WHERE id = ?", 
        -1, &stmt, 0);
    sqlite3_bind_int(stmt, 1, containerId);
    
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        manualDispense.medicineName = (const char*)sqlite3_column_text(stmt, 0);
        manualDispense.quantity = sqlite3_column_int(stmt, 1); // 🔥 This is used now!
        
        Serial.printf("   Medicine: %s\n", manualDispense.medicineName.c_str());
        Serial.printf("   Quantity: %d pill(s)\n\n", manualDispense.quantity);
        
        sqlite3_finalize(stmt);
        
        // Add to queues...
        bool alreadyInTodaysQueue = false;
        for (size_t i = 0; i < todaysDispenseQueue.size(); i++) {
            if (todaysDispenseQueue[i].containerId == containerId) {
                alreadyInTodaysQueue = true;
                todaysDispenseQueue[i] = manualDispense;
                currentDispenseIndex = i;
                break;
            }
        }
        
        if (!alreadyInTodaysQueue) {
            todaysDispenseQueue.push_back(manualDispense);
            currentDispenseIndex = todaysDispenseQueue.size() - 1;
        }
        
        addToPendingQueue(manualDispense);
        
        if (!alarmActive) {
            Serial.println("   ⏳ Starting dispense immediately...\n");
            startNextDispense();
        } else {
            Serial.println("   ℹ️ Dispense already in progress, added to queue\n");
        }
        
        server.send(200, "application/json", 
            "{\"success\":true,\"message\":\"Manual dispense started\",\"container\":" + 
            String(containerId) + ",\"medicine\":\"" + manualDispense.medicineName + 
            "\",\"quantity\":" + String(manualDispense.quantity) + "}");
        
    } else {
        sqlite3_finalize(stmt);
        server.send(404, "application/json", 
            "{\"error\":\"Container " + String(containerId) + " not configured\"}");
    } });

  server.begin();
  Serial.println("✓ Web server started");

  // Final system ready display
  lcd.setCursor(0, 0);
  lcd.print("System Ready!   ");
  lcd.setCursor(0, 1);
  String ip = WiFi.localIP().toString();
  if (ip == "0.0.0.0")
  {
    lcd.print("No IP           ");
  }
  else
  {
    lcd.print("IP:");
    lcd.print(ip.substring(0, 13));
  }

  Serial.println("\n═══════════════════════════════════════");
  Serial.println("System ready!");
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("Access web UI at: http://" + ip);
  }
  else
  {
    Serial.println("Running in offline mode");
  }
  Serial.println("═══════════════════════════════════════\n");

  systemStatus = "Ready";
}

// =================== HARDWARE INITIALIZATION ====================
void initHardware()
{
  Serial.println("🔧 Initializing hardware components...");

  // Initialize DHT11
  lcd.setCursor(0, 1);
  lcd.print("Init DHT11...   ");
  dht.begin();
  delay(500);

  for (int i = 0; i < 3; i++)
  {
    float test = dht.readTemperature();
    if (!isnan(test))
    {
      Serial.println("✓ DHT11 OK");
      break;
    }
    delay(500);
  }

  esp_task_wdt_reset();

  // Setup 5 individual IR sensor pins
  for (int i = 0; i < 5; i++)
  {
    pinMode(irPins[i], INPUT);
  }
  Serial.println("✓ 5 IR Sensors initialized");
  esp_task_wdt_reset();

  // Setup RGB LED pins
  pinMode(RGB_RED, OUTPUT);
  pinMode(RGB_GREEN, OUTPUT);
  pinMode(RGB_BLUE, OUTPUT);
  digitalWrite(RGB_RED, HIGH); // Common anode - start HIGH (off)
  digitalWrite(RGB_GREEN, HIGH);
  digitalWrite(RGB_BLUE, HIGH);
  Serial.println("✓ RGB LED initialized");
  esp_task_wdt_reset();

  // Setup buzzer pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("✓ Buzzer initialized");

  // Initialize servos
  // Initialize 180° servos to default position (0°)
  lcd.setCursor(0, 1);
  lcd.print("Init Servos...  ");
  for (int i = 0; i < 5; i++)
  {
    servos[i].attach(servoPins[i]);
    delay(50);
    servos[i].write(0); // Default position: 0° (closed)
    delay(500);         // Wait for servo to reach position
    servos[i].detach();
    esp_task_wdt_reset();
  }
  Serial.println("✓ 5 Servos initialized to 0°");

  // Show hardware ready message
  lcd.setCursor(0, 0);
  lcd.print("Hardware Ready! ");
  delay(1500);
  esp_task_wdt_reset();
}

// ==================== DATABASE INITIALIZATION ====================
bool initDB()
{
  if (sqlite3_open(DB_PATH, &db))
  {
    Serial.printf("DB Error: %s\n", sqlite3_errmsg(db));
    return false;
  }

  char *err = 0;

  sqlite3_exec(db,
               "CREATE TABLE IF NOT EXISTS containers ("
               "id INTEGER PRIMARY KEY,"
               "medicine_name TEXT,"
               "quantity INTEGER,"
               "interval_hours INTEGER,"
               "interval_minutes INTEGER,"
               "start_time TEXT,"
               "selected_days TEXT"
               ");",
               0, 0, &err);
  if (err)
  {
    Serial.println(err);
    sqlite3_free(err);
    return false;
  }

  sqlite3_exec(db,
               "CREATE TABLE IF NOT EXISTS history ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "container_id INTEGER,"
               "medicine TEXT,"
               "quantity INTEGER,"
               "datetime TEXT,"
               "status TEXT"
               ");",
               0, 0, &err);
  if (err)
  {
    Serial.println(err);
    sqlite3_free(err);
    return false;
  }

  sqlite3_exec(db,
               "CREATE TABLE IF NOT EXISTS refill ("
               "container_id INTEGER PRIMARY KEY,"
               "total_pills INTEGER,"
               "remaining_pills INTEGER,"
               "last_refill TEXT"
               ");",
               0, 0, &err);
  if (err)
  {
    Serial.println(err);
    sqlite3_free(err);
    return false;
  }

  sqlite3_exec(db,
               "CREATE TABLE IF NOT EXISTS contacts ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "name TEXT,"
               "relation TEXT,"
               "phone TEXT"
               ");",
               0, 0, &err);
  if (err)
  {
    Serial.println(err);
    sqlite3_free(err);
    return false;
  }

  sqlite3_exec(db,
               "CREATE TABLE IF NOT EXISTS settings ("
               "key TEXT PRIMARY KEY,"
               "value TEXT"
               ");",
               0, 0, &err);
  if (err)
  {
    Serial.println(err);
    sqlite3_free(err);
    return false;
  }

  return true;
}

void loop()
{
  esp_task_wdt_reset();
  server.handleClient();
  esp_task_wdt_reset();

  unsigned long currentMillis = millis();

  if (currentMillis - lastLCDUpdate >= LCD_INTERVAL)
  {
    updateLCD();
    lastLCDUpdate = currentMillis;
  }

  if (currentMillis - lastDHTRead >= DHT_INTERVAL)
  {
    readDHT();
    lastDHTRead = currentMillis;
  }

  if (currentMillis - lastScheduleCheck >= SCHEDULE_CHECK_INTERVAL)
  {
    checkMedicationSchedule();
    handleAlarmSystem();
    lastScheduleCheck = currentMillis;
  }

  delay(10);
  esp_task_wdt_reset();
}

// ==================== HARDWARE CONTROL FUNCTIONS ====================

void updateLCD()
{
  unsigned long currentMillis = millis();

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    lcd.setCursor(0, 0);
    lcd.print("Time Sync Error ");
    return;
  }

  // First row: Time
  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);

  if (timeinfo.tm_hour < 10)
    lcd.print("0");
  lcd.print(timeinfo.tm_hour);
  lcd.print(":");
  if (timeinfo.tm_min < 10)
    lcd.print("0");
  lcd.print(timeinfo.tm_min);
  lcd.print(":");
  if (timeinfo.tm_sec < 10)
    lcd.print("0");
  lcd.print(timeinfo.tm_sec);

  // Second row: Status
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);

  if (alarmActive)
  {
    if (currentDispenseIndex >= 0 && currentDispenseIndex < todaysDispenseQueue.size())
    {
      ScheduledDispense &currentDispense = todaysDispenseQueue[currentDispenseIndex];
      lcd.print("Dispensing...");
    }
    else
    {
      lcd.print("Ready");
    }
  }
  else if (pendingDispenseQueue.size() > 0)
  {
    lcd.print("Pending: ");
    lcd.print(pendingDispenseQueue.size());
  }
  else
  {
    lcd.print("Ready");
  }
}

// ==================== ALARM SYSTEM FUNCTION ====================
void handleAlarmSystem()
{
  esp_task_wdt_reset();
  unsigned long currentMillis = millis();

  // Check if we're waiting to start next dispense
  if (pendingDispenseQueue.size() > 0 && !alarmActive && pendingDispenseWaiting)
  {
    if (currentMillis >= nextDispenseStartTime)
    {
      pendingDispenseWaiting = false;
      startNextDispense();
    }
    else
    {
      return;
    }
  }

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println("❌ Failed to get local time!");
    return;
  }

  int currentDay = timeinfo.tm_mday;

  // Reset completed flags after 60 seconds
  for (auto &item : todaysDispenseQueue)
  {
    if (item.completed && (currentMillis - item.completedTime > 60000))
    {
      item.completed = false;
      Serial.printf("♻️ Cooldown expired - Container %d ready for next dose\n", item.containerId);
    }
  }

  // Reset daily tracking
  if (currentDay != lastTriggeredDay)
  {
    lastTriggeredDay = currentDay;
    Serial.println("\n🌅 NEW DAY - Resetting completed flags");
    for (auto &item : todaysDispenseQueue)
    {
      item.completed = false;
    }
    pendingDispenseQueue.clear();
  }

  // ========== CHECK FOR NEW MEDICATIONS TO SCHEDULE ==========
  if (pendingDispenseQueue.size() == 0 && !alarmActive)
  {
    String dayNames[] = {"sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday"};
    int currentDayOfWeek = getCurrentDayOfWeek();
    String todayName = dayNames[currentDayOfWeek];

    sqlite3_stmt *stmt;
    sqlite3_prepare_v2(db,
                       "SELECT id, medicine_name, quantity, start_time, interval_hours, interval_minutes, selected_days FROM containers",
                       -1, &stmt, 0);

    std::vector<int> containersToDispense;

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
      int containerId = sqlite3_column_int(stmt, 0);
      String medicineName = (const char *)sqlite3_column_text(stmt, 1);
      int quantity = sqlite3_column_int(stmt, 2);
      String startTime = (const char *)sqlite3_column_text(stmt, 3);
      int intervalHours = sqlite3_column_int(stmt, 4);
      int intervalMinutes = sqlite3_column_int(stmt, 5);
      String selectedDaysJson = (const char *)sqlite3_column_text(stmt, 6);

      JsonDocument daysDoc;
      deserializeJson(daysDoc, selectedDaysJson);
      JsonArray selectedDays = daysDoc.as<JsonArray>();

      esp_task_wdt_reset();

      bool isScheduledToday = false;
      for (JsonVariant day : selectedDays)
      {
        if (day.as<String>() == todayName)
        {
          isScheduledToday = true;
          break;
        }
      }

      if (!isScheduledToday)
        continue;

      int startHour = startTime.substring(0, 2).toInt();
      int startMinute = startTime.substring(3, 5).toInt();

      if (shouldDispenseNow(startHour, startMinute, intervalHours, intervalMinutes))
      {
        bool recentlyTriggered = isContainerInCooldown(containerId);

        if (!recentlyTriggered)
        {
          Serial.println("✅ CONTAINER READY FOR DISPENSE!");
          Serial.printf("   Container %d: %s\n", containerId, medicineName.c_str());
          containersToDispense.push_back(containerId);
        }
      }
    }
    sqlite3_finalize(stmt);

    if (containersToDispense.size() > 0)
    {
      Serial.println("\n╔══════════════════════════════════════════╗");
      Serial.printf("║  %d CONTAINER(S) READY - BUILDING QUEUE        ║\n", containersToDispense.size());
      Serial.println("╚══════════════════════════════════════════╝");

      for (int cId : containersToDispense)
      {
        sqlite3_stmt *containerStmt;
        sqlite3_prepare_v2(db,
                           "SELECT medicine_name, quantity FROM containers WHERE id = ?",
                           -1, &containerStmt, 0);
        sqlite3_bind_int(containerStmt, 1, cId);

        if (sqlite3_step(containerStmt) == SQLITE_ROW)
        {
          ScheduledDispense dispense;
          dispense.containerId = cId;
          dispense.servoIndex = cId - 1;
          dispense.medicineName = (const char *)sqlite3_column_text(containerStmt, 0);
          dispense.quantity = sqlite3_column_int(containerStmt, 1);
          dispense.completed = false;
          dispense.completedTime = 0;
          dispense.dispenseStartTime = 0;

          bool alreadyInTodaysQueue = false;
          for (size_t i = 0; i < todaysDispenseQueue.size(); i++)
          {
            if (todaysDispenseQueue[i].containerId == cId)
            {
              alreadyInTodaysQueue = true;
              todaysDispenseQueue[i] = dispense;
              break;
            }
          }

          if (!alreadyInTodaysQueue)
          {
            todaysDispenseQueue.push_back(dispense);
          }

          addToPendingQueue(dispense);
        }

        sqlite3_finalize(containerStmt);
      }

      startNextDispense();
    }
  }

  // ========== ACTIVE ALARM LOGIC - MULTI-PILL SUPPORT ==========
  if (alarmActive)
  {
    // Safety check
    if (currentDispenseIndex < 0 || currentDispenseIndex >= todaysDispenseQueue.size())
    {
      Serial.println("❌ ERROR: Invalid index - stopping alarm");
      alarmActive = false;
      currentDispenseIndex = -1;
      if (currentServoIndex >= 0)
      {
        servos[currentServoIndex].write(0);
        delay(500);
        servos[currentServoIndex].detach();
      }
      digitalWrite(BUZZER_PIN, LOW);
      setRGBColor(0, 0, 0);
      return;
    }

    ScheduledDispense &currentDispense = todaysDispenseQueue[currentDispenseIndex];

    // ========== 🟢 MULTI-PILL DISPENSE: 0→90→180→0 (REPEATED) ==========
    static unsigned long dispenseStartTime = 0;
    static int dispensePhase = 0;
    static int beepCount = 0;
    static unsigned long lastBeepTime = 0;
    static unsigned long phaseStartTime = 0;

    // Initialize first pill
    if (dispenseStartTime == 0)
    {
      dispenseStartTime = currentMillis;
      phaseStartTime = currentMillis;
      dispensePhase = 0;
      beepCount = 0;
      Serial.printf("\n🔄 DISPENSING PILL %d/%d\n", pillsDispensed + 1, pillsToDispense);
      Serial.println("🔊 5 beeps will play");
      setRGBColor(0, 255, 0);
    }

    unsigned long phaseElapsed = currentMillis - phaseStartTime;

    // 5 BEEPS (200ms on, 200ms off) - only during first 2 seconds
    if (beepCount < 10 && phaseElapsed < 2000 && currentMillis - lastBeepTime >= 200)
    {
      digitalWrite(BUZZER_PIN, beepCount % 2 == 0 ? HIGH : LOW);
      lastBeepTime = currentMillis;
      if (beepCount % 2 == 0)
      {
        Serial.printf("🔊 Beep %d/5\n", (beepCount / 2) + 1);
      }
      beepCount++;
    }

    // Stop beeps after 2 seconds
    if (phaseElapsed >= 2000 && beepCount >= 10)
    {
      digitalWrite(BUZZER_PIN, LOW);
    }

    // SERVO PHASES (ONE CYCLE = ONE PILL)
    if (dispensePhase == 0 && phaseElapsed >= 0)
    {
      servos[currentServoIndex].write(90);
      Serial.println("  ↗️ Servo moving to 90°...");
      dispensePhase = 1;
    }
    else if (dispensePhase == 1 && phaseElapsed >= 800)
    {
      servos[currentServoIndex].write(180);
      Serial.println("  ↗️ Servo moving to 180° (dispensing pill)...");
      dispensePhase = 2;
    }
    else if (dispensePhase == 2 && phaseElapsed >= 2500)
    {
      servos[currentServoIndex].write(90);
      Serial.println("  ↘️ Returning to 90°...");
      dispensePhase = 3;
    }
    else if (dispensePhase == 3 && phaseElapsed >= 3300)
    {
      servos[currentServoIndex].write(0);
      Serial.println("  ↘️ Returning to 0° (closed)...");
      dispensePhase = 4;
    }
    else if (dispensePhase == 4 && phaseElapsed >= 4100)
    {
      // 🔥 ONE PILL COMPLETE
      pillsDispensed++;
      Serial.printf("\n✅ PILL %d/%d DISPENSED\n", pillsDispensed, pillsToDispense);

      // 🔥 CHECK IF MORE PILLS NEEDED
      if (pillsDispensed < pillsToDispense)
      {
        // Reset for next pill
        Serial.printf("\n⏳ Waiting 1 second before next pill...\n");
        delay(1000);

        phaseStartTime = currentMillis;
        dispensePhase = 0;
        beepCount = 0;
        Serial.printf("\n🔄 DISPENSING PILL %d/%d\n", pillsDispensed + 1, pillsToDispense);
      }
      else
      {
        // 🔥 ALL PILLS DISPENSED - FINISH
        servos[currentServoIndex].detach();
        Serial.println("\n✅✅✅ ALL PILLS DISPENSED ✅✅✅\n");

        setRGBColor(0, 0, 0);
        digitalWrite(BUZZER_PIN, LOW);

        // Reset static variables
        dispenseStartTime = 0;
        dispensePhase = 0;
        beepCount = 0;
        pillsDispensed = 0;
        pillsToDispense = 0;

        finishCurrentDispense();
      }
    }
  }
}
// ==================== QUEUE POPULATION FUNCTION ====================

void populateTodaysDispenseQueue()
{
  todaysDispenseQueue.clear();
  esp_task_wdt_reset();

  String currentDate = getCurrentDate();
  int currentDay = getCurrentDayOfWeek();

  String dayNames[] = {"sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday"};
  String todayName = dayNames[currentDay];

  Serial.println("\n📋 Populating today's dispense queue...");
  Serial.print("Today is: ");
  Serial.println(todayName);

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT id, medicine_name, quantity, interval_hours, interval_minutes, start_time, selected_days FROM containers", -1, &stmt, 0);

  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    int containerId = sqlite3_column_int(stmt, 0);
    String medicineName = (const char *)sqlite3_column_text(stmt, 1);
    int quantity = sqlite3_column_int(stmt, 2);
    int intervalHours = sqlite3_column_int(stmt, 3);
    int intervalMinutes = sqlite3_column_int(stmt, 4);
    String startTime = (const char *)sqlite3_column_text(stmt, 5);
    String selectedDaysJson = (const char *)sqlite3_column_text(stmt, 6);

    // ADD DEBUG:
    Serial.printf("Container %d: %s | Start: %s | Interval: %dh %dm\n",
                  containerId, medicineName.c_str(), startTime.c_str(),
                  intervalHours, intervalMinutes);
    Serial.println("Selected days: " + selectedDaysJson);

    JsonDocument daysDoc;
    deserializeJson(daysDoc, selectedDaysJson);
    JsonArray selectedDays = daysDoc.as<JsonArray>();

    // Check if scheduled for today
    bool isScheduledToday = false;
    for (JsonVariant day : selectedDays)
    {
      Serial.print("  Checking day: ");
      Serial.println(day.as<String>());
      if (day.as<String>() == todayName)
      {
        isScheduledToday = true;
        break;
      }
    }

    if (isScheduledToday)
    {
      ScheduledDispense dispense;
      dispense.containerId = containerId;
      dispense.servoIndex = containerId - 1;
      dispense.medicineName = medicineName;
      dispense.quantity = quantity;
      dispense.completed = false;
      dispense.completedTime = 0;
      dispense.dispenseStartTime = 0;
      todaysDispenseQueue.push_back(dispense);

      Serial.print("  ✓ Added Container ");
      Serial.print(containerId);
      Serial.print(" → Servo ");
      Serial.print(dispense.servoIndex);
      Serial.print(": ");
      Serial.println(medicineName);
    }
    else
    {
      Serial.println("  ✗ Not scheduled for today");
    }
  }
  sqlite3_finalize(stmt);
  esp_task_wdt_reset();

  Serial.print("\n✓ Queue populated with ");
  Serial.print(todaysDispenseQueue.size());
  Serial.println(" containers\n");
}
// ==================== COOLDOWN MANAGEMENT FUNCTIONS ====================

bool isContainerInCooldown(int containerId)
{
  unsigned long currentMillis = millis();

  for (auto &cooldown : containerCooldowns)
  {
    if (cooldown.containerId == containerId)
    {
      // Check if still in 90-second cooldown
      if (currentMillis - cooldown.lastTriggerTime < 90000)
      {
        return true;
      }
    }
  }
  return false;
}

void addContainerToCooldown(int containerId)
{
  unsigned long currentMillis = millis();
  struct tm timeinfo;
  getLocalTime(&timeinfo);

  // Check if container already exists in cooldown list
  bool found = false;
  for (auto &cooldown : containerCooldowns)
  {
    if (cooldown.containerId == containerId)
    {
      // Update existing entry
      cooldown.lastTriggerTime = currentMillis;
      cooldown.lastTriggerHour = timeinfo.tm_hour;
      cooldown.lastTriggerMinute = timeinfo.tm_min;
      found = true;
      break;
    }
  }

  // If not found, add new entry
  if (!found)
  {
    ContainerCooldown newCooldown;
    newCooldown.containerId = containerId;
    newCooldown.lastTriggerTime = currentMillis;
    newCooldown.lastTriggerHour = timeinfo.tm_hour;
    newCooldown.lastTriggerMinute = timeinfo.tm_min;
    containerCooldowns.push_back(newCooldown);
  }

  Serial.printf("⏱️ Container %d added to cooldown (90 seconds)\n", containerId);
}

bool shouldDispenseNow(int startHour, int startMinute, int intervalHours, int intervalMinutes)
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    return false;
  }

  int currentHour = timeinfo.tm_hour;
  int currentMinute = timeinfo.tm_min;
  int currentTotalMinutes = (currentHour * 60) + currentMinute;

  int startTotalMinutes = (startHour * 60) + startMinute;
  int intervalTotalMinutes = (intervalHours * 60) + intervalMinutes;

  // Check if interval is set (greater than 0)
  if (intervalTotalMinutes == 0)
  {
    // One-time dose - check if current time matches start time
    return (currentHour == startHour && currentMinute == startMinute);
  }

  // Calculate all possible dose times for today
  for (int i = 0; i < 24; i++)
  {
    int doseTimeMinutes = startTotalMinutes + (i * intervalTotalMinutes);

    // Stop if we've gone past midnight
    if (doseTimeMinutes >= 1440)
      break;

    // Check if current time matches this dose time (within 1 minute tolerance)
    if (abs(currentTotalMinutes - doseTimeMinutes) <= 1)
    {
      return true;
    }
  }

  return false;
}

void readDHT()
{
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (!isnan(temp) && !isnan(hum))
  {
    currentTemperature = temp;
    currentHumidity = hum;
  }
}
// ==================== QUEUE MANAGEMENT FUNCTIONS ====================

void debugQueueStatus()
{
  Serial.println("\n╔════ COMPREHENSIVE QUEUE DEBUG ════╗");

  Serial.printf("  Pending Queue Size: %d\n", pendingDispenseQueue.size());
  Serial.printf("  Today's Queue Size: %d\n", todaysDispenseQueue.size());
  Serial.printf("  Alarm Active: %s\n", alarmActive ? "YES" : "NO");
  Serial.printf("  Current Dispense Index: %d\n", currentDispenseIndex);
  Serial.printf("  Current Servo Index: %d\n", currentServoIndex);

  // CRITICAL: Show what's in todaysDispenseQueue
  Serial.println("\n  === TODAY'S DISPENSE QUEUE ===");
  if (todaysDispenseQueue.size() == 0)
  {
    Serial.println("    ⚠️ EMPTY! This is the problem!");
  }
  else
  {
    for (size_t i = 0; i < todaysDispenseQueue.size(); i++)
    {
      Serial.printf("    [%d] Container %d - %s (Completed: %s)\n",
                    i,
                    todaysDispenseQueue[i].containerId,
                    todaysDispenseQueue[i].medicineName.c_str(),
                    todaysDispenseQueue[i].completed ? "YES" : "NO");
    }
  }

  // Show pending queue
  Serial.println("\n  === PENDING DISPENSE QUEUE ===");
  if (pendingDispenseQueue.size() == 0)
  {
    Serial.println("    (empty)");
  }
  else
  {
    for (size_t i = 0; i < pendingDispenseQueue.size(); i++)
    {
      Serial.printf("    [%d] Container %d - %s\n",
                    i,
                    pendingDispenseQueue[i].containerId,
                    pendingDispenseQueue[i].medicineName.c_str());
    }
  }

  Serial.println("╚═══════════════════════════════╝\n");
}

// ==================== QUEUE FUNCTIONS ====================

void addToPendingQueue(ScheduledDispense dispense)
{
  // Check if already in pending queue
  for (auto &item : pendingDispenseQueue)
  {
    if (item.containerId == dispense.containerId)
    {
      Serial.printf("Container %d already in pending queue, skipping...\n", dispense.containerId);
      return;
    }
  }

  pendingDispenseQueue.push_back(dispense);
  Serial.printf("✓ Added Container %d to pending queue (Queue size: %d)\n",
                dispense.containerId, pendingDispenseQueue.size());
}

void startNextDispense()
{
  if (pendingDispenseQueue.size() == 0)
  {
    Serial.println("❌ No containers to dispense");
    alarmActive = false;
    currentDispenseIndex = -1;
    currentServoIndex = -1;
    setRGBColor(0, 0, 0);
    return;
  }

  ScheduledDispense nextDispense = pendingDispenseQueue[0];

  currentDispenseIndex = -1;
  for (size_t i = 0; i < todaysDispenseQueue.size(); i++)
  {
    if (todaysDispenseQueue[i].containerId == nextDispense.containerId)
    {
      currentDispenseIndex = i;
      break;
    }
  }

  currentServoIndex = nextDispense.servoIndex;

  // 🔥 NEW: Initialize pill counters
  pillsToDispense = nextDispense.quantity;
  pillsDispensed = 0;

  Serial.println("\n╔══════════════════════════════════════════════════════╗");
  Serial.printf("║  ▶▶▶ STARTING: Container %d (%s) ◀◀◀              ║\n",
                nextDispense.containerId, nextDispense.medicineName.c_str());
  Serial.printf("║  📊 Quantity to dispense: %d pills                    ║\n", pillsToDispense);
  Serial.println("╚══════════════════════════════════════════════════════╝");
  Serial.println("🟢 LED: GREEN");
  Serial.println("🔊 Buzzer: 5 beeps per pill");
  Serial.println("🔄 Servo: Will cycle " + String(pillsToDispense) + " times");
  Serial.println("⏱️ Total time: ~" + String(pillsToDispense * 4) + " seconds\n");

  alarmActive = true;

  if (currentDispenseIndex >= 0)
  {
    todaysDispenseQueue[currentDispenseIndex].dispenseStartTime = millis();
  }

  Serial.printf("🔧 Attaching servo %d...\n", currentServoIndex);
  servos[currentServoIndex].attach(servoPins[currentServoIndex]);
  delay(200);

  Serial.println("✅ DISPENSE STARTED\n");
}

void finishCurrentDispense()
{
  // 🔇 FORCE BUZZER OFF IMMEDIATELY
  buzzerActive = false;
  buzzerState = false;
  buzzing = false;
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("🔇 Buzzer force stopped in finishCurrentDispense()");

  if (currentDispenseIndex < 0 || currentDispenseIndex >= todaysDispenseQueue.size())
  {
    return;
  }

  ScheduledDispense &currentDispense = todaysDispenseQueue[currentDispenseIndex];

  Serial.printf("✓ Servo %d detached after pause\n", currentServoIndex);

  // Mark as completed
  currentDispense.completed = true;
  currentDispense.completedTime = millis();
  addContainerToCooldown(currentDispense.containerId);

  Serial.printf("✓ Container %d dispensing complete\n", currentDispense.containerId);

  // Log to history
  sqlite3_stmt *histStmt;
  sqlite3_prepare_v2(db,
                     "INSERT INTO history(container_id, medicine, quantity, datetime, status) VALUES(?,?,?,?,'dispensed')",
                     -1, &histStmt, 0);
  sqlite3_bind_int(histStmt, 1, currentDispense.containerId);
  sqlite3_bind_text(histStmt, 2, currentDispense.medicineName.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int(histStmt, 3, currentDispense.quantity);
  sqlite3_bind_text(histStmt, 4, getCurrentDateTime().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_step(histStmt);
  sqlite3_finalize(histStmt);

  // Calculate next dose time
  sqlite3_stmt *containerStmt;
  sqlite3_prepare_v2(db,
                     "SELECT start_time, interval_hours, interval_minutes FROM containers WHERE id = ?",
                     -1, &containerStmt, 0);
  sqlite3_bind_int(containerStmt, 1, currentDispense.containerId);

  if (sqlite3_step(containerStmt) == SQLITE_ROW)
  {
    String startTime = (const char *)sqlite3_column_text(containerStmt, 0);
    int intervalHours = sqlite3_column_int(containerStmt, 1);
    int intervalMinutes = sqlite3_column_int(containerStmt, 2);

    int intervalTotalMinutes = (intervalHours * 60) + intervalMinutes;

    struct tm timeinfo;
    getLocalTime(&timeinfo);
    int currentTotalMinutes = (timeinfo.tm_hour * 60) + timeinfo.tm_min;

    int nextDoseMinutes = currentTotalMinutes + intervalTotalMinutes;

    if (nextDoseMinutes < 1440)
    { // Still within today (24 hours = 1440 minutes)
      int nextHour = nextDoseMinutes / 60;
      int nextMinute = nextDoseMinutes % 60;

      Serial.println("\n🔄 ===== NEXT DOSE SCHEDULED =====");
      Serial.printf("   Container: %d (%s)\n", currentDispense.containerId, currentDispense.medicineName.c_str());
      Serial.printf("   Next dose at: %02d:%02d\n", nextHour, nextMinute);
      Serial.printf("   Interval: %dh %dm\n", intervalHours, intervalMinutes);
      Serial.println("==================================\n");

      // Reset completion flag after cooldown (90 seconds)
      // This allows the same container to be triggered again
      currentDispense.completed = true;
      currentDispense.completedTime = millis();
    }
    else
    {
      Serial.printf("⏭️ Next dose is tomorrow for Container %d\n", currentDispense.containerId);
    }
  }
  sqlite3_finalize(containerStmt);

  // Remove from pending queue
  if (pendingDispenseQueue.size() > 0)
  {
    pendingDispenseQueue.erase(pendingDispenseQueue.begin());
  }

  Serial.printf("Pending queue size after removal: %d\n", pendingDispenseQueue.size());

  // Reset alarm state
  alarmActive = false;
  currentDispenseIndex = -1;
  currentServoIndex = -1;

  setRGBColor(0, 0, 0); // Off
  buzzerActive = false;

  // Detach all servos
  // Ensure current servo is at 0° and detached
  if (currentServoIndex >= 0 && currentServoIndex < 5)
  {
    servos[currentServoIndex].write(0);
    delay(500);
    servos[currentServoIndex].detach();

    // Reset servo states
  }

  // Check if there are more containers to dispense
  if (pendingDispenseQueue.size() > 0)
  {
    Serial.printf("\n➜ %d container(s) still in queue, waiting 5 seconds before next...\n",
                  pendingDispenseQueue.size());
    nextDispenseStartTime = millis() + 5000; // 5 second non-blocking wait
    pendingDispenseWaiting = true;
  }
  else
  {
    Serial.println("\n✓✓✓ ALL CONTAINERS DISPENSED ✓✓✓\n");
    pendingDispenseWaiting = false;
  }
}

// ==================== SIM800L FUNCTIONS ====================
String sendATCommand(String cmd, int timeout)
{
  while (sim800.available())
    sim800.read();

  sim800.println(cmd);

  long start = millis();
  String response = "";

  while (millis() - start < timeout)
  {
    while (sim800.available())
    {
      char c = sim800.read();
      response += c;
    }
    if (response.indexOf("OK") != -1 || response.indexOf("ERROR") != -1)
    {
      break;
    }
  }

  return response;
}

bool initSIM800()
{
  Serial.println("\n🔧 === SIM800L INITIALIZATION ===");

  // Try different baud rates
  int baudRates[] = {9600, 19200, 38400, 57600, 115200};
  bool connected = false;

  for (int i = 0; i < 5; i++)
  {
    Serial.print("Trying baud rate: ");
    Serial.println(baudRates[i]);

    sim800.begin(baudRates[i], SERIAL_8N1, SIM800_RX, SIM800_TX);
    delay(500);

    while (sim800.available())
      sim800.read();

    sim800.println("AT");
    delay(500);

    String response = "";
    while (sim800.available())
    {
      response += (char)sim800.read();
    }

    if (response.indexOf("OK") != -1)
    {
      Serial.println("✓ Connected at " + String(baudRates[i]) + " baud");
      connected = true;
      break;
    }
  }

  if (!connected)
  {
    lastSMSError = "Cannot communicate with SIM800L";
    return false;
  }

  delay(2000);

  // Check signal
  String csq = sendATCommand("AT+CSQ", 2000);
  if (csq.indexOf("+CSQ:") != -1)
  {
    int signalStart = csq.indexOf(":") + 2;
    int signalEnd = csq.indexOf(",");
    if (signalEnd > signalStart)
    {
      int signal = csq.substring(signalStart, signalEnd).toInt();
      Serial.print("Signal Strength: ");
      Serial.print(signal);
      if (signal >= 9 && signal <= 31)
      {
        Serial.println(" ✓ GOOD");
      }
      else if (signal == 99)
      {
        Serial.println(" ✗ NO SIGNAL");
        lastSMSError = "No signal - check antenna";
        return false;
      }
      else
      {
        Serial.println(" ⚠ WEAK");
      }
    }
  }

  // Check SIM
  String cpin = sendATCommand("AT+CPIN?", 2000);
  if (cpin.indexOf("READY") == -1)
  {
    lastSMSError = "SIM card not ready";
    return false;
  }
  Serial.println("✓ SIM Ready");

  // Check network registration
  bool registered = false;
  for (int i = 0; i < 20; i++)
  {
    String creg = sendATCommand("AT+CREG?", 2000);
    if (creg.indexOf(",1") != -1 || creg.indexOf(",5") != -1)
    {
      Serial.println("✓ Network Registered");
      registered = true;
      break;
    }
    Serial.print(".");
    delay(3000);
  }

  if (!registered)
  {
    lastSMSError = "Network registration failed";
    return false;
  }

  // Configure SMS
  sendATCommand("AT+CMGF=1", 1000);       // Text mode
  sendATCommand("AT+CSCS=\"GSM\"", 1000); // Character set

  // Set SMS center (Smart Philippines)
  sendATCommand("AT+CSCA=\"+639274162186\"", 2000);

  Serial.println("✓ SMS configuration complete");
  return true;
}

bool sendSMS(String number, String message)
{
  if (!sim800Ready)
  {
    Serial.println("✗ SIM800L not ready");
    lastSMSError = "SIM800L not initialized";
    return false;
  }

  Serial.println("\n════════════════════════════════════════");
  Serial.println("          SENDING SMS");
  Serial.println("════════════════════════════════════════");
  Serial.print("To: ");
  Serial.println(number);
  Serial.print("Message: ");
  Serial.println(message);
  Serial.println("════════════════════════════════════════\n");

  while (sim800.available())
  {
    sim800.read();
    delay(10);
  }

  delay(500);

  Serial.println("Setting text mode...");
  sim800.println("AT+CMGF=1");
  delay(1000);
  while (sim800.available())
  {
    char c = sim800.read();
    Serial.write(c);
  }

  Serial.println("Setting character set...");
  sim800.println("AT+CSCS=\"GSM\"");
  delay(1000);
  while (sim800.available())
  {
    char c = sim800.read();
    Serial.write(c);
  }

  Serial.println("Checking signal...");
  sim800.println("AT+CSQ");
  delay(1000);
  String signalResp = "";
  while (sim800.available())
  {
    char c = sim800.read();
    signalResp += c;
    Serial.write(c);
  }

  int signalStart = signalResp.indexOf("+CSQ: ");
  if (signalStart != -1)
  {
    int signal = signalResp.substring(signalStart + 6, signalResp.indexOf(",", signalStart)).toInt();
    Serial.print("Signal strength: ");
    Serial.println(signal);
    if (signal < 9 || signal == 99)
    {
      Serial.println("✗ Signal too weak!");
      lastSMSError = "Signal too weak";
      return false;
    }
  }

  while (sim800.available())
    sim800.read();
  delay(500);

  Serial.println("Sending AT+CMGS command...");
  sim800.print("AT+CMGS=\"");
  sim800.print(number);
  sim800.println("\"");

  Serial.println("Waiting for '>' prompt...");
  long start = millis();
  String resp = "";
  bool gotPrompt = false;

  while (millis() - start < 5000)
  {
    while (sim800.available())
    {
      char c = sim800.read();
      resp += c;
      Serial.write(c);
      if (c == '>')
      {
        gotPrompt = true;
        break;
      }
    }
    if (gotPrompt)
      break;
    delay(10);
  }

  if (!gotPrompt)
  {
    Serial.println("\n✗ No prompt received!");
    Serial.println("Response was: " + resp);
    lastSMSError = "No SMS prompt - check signal/credit";

    sim800.write(27);
    delay(500);
    while (sim800.available())
      sim800.read();

    return false;
  }

  Serial.println("\n✓ Prompt received, sending message...");
  sim800.print(message);
  delay(500);

  Serial.println("Sending Ctrl+Z...");
  sim800.write(26);

  Serial.println("Waiting for confirmation (up to 60 seconds)...");
  start = millis();
  resp = "";
  bool success = false;
  bool failed = false;

  while (millis() - start < 60000)
  {
    while (sim800.available())
    {
      char c = sim800.read();
      resp += c;
      Serial.write(c);
    }

    if (resp.indexOf("+CMGS:") != -1)
    {
      success = true;
      break;
    }

    if (resp.indexOf("ERROR") != -1)
    {
      failed = true;
      break;
    }

    if ((millis() - start) % 10000 < 100)
    {
      Serial.print(".");
    }

    delay(100);
  }

  Serial.println();

  if (success)
  {
    Serial.println("\n════════════════════════════════════════");
    Serial.println("  ✓✓✓ SMS SENT SUCCESSFULLY! ✓✓✓");
    Serial.println("════════════════════════════════════════\n");
    lastSMSError = "";
    return true;
  }

  if (failed)
  {
    Serial.println("\n✗ SEND FAILED!");
    Serial.println("Error response: " + resp);
    if (resp.indexOf("515") != -1)
    {
      lastSMSError = "Error 515: Wrong SMS center";
    }
    else if (resp.indexOf("500") != -1)
    {
      lastSMSError = "Error 500: Check SIM credit";
    }
    else
    {
      lastSMSError = "SMS send error";
    }
    return false;
  }

  Serial.println("\n⚠ TIMEOUT after 60 seconds");
  Serial.println("Response was: " + resp);
  Serial.println("\n⚠ SMS STATUS UNKNOWN");
  lastSMSError = "Timeout - SMS may still be sending";

  return true;
}

String formatPhoneNumber(String number, String format)
{
  String cleaned = "";
  for (char c : number)
  {
    if (isdigit(c) || c == '+')
    {
      cleaned += c;
    }
  }

  if (format == "philippines")
  {
    // Remove + if present
    if (cleaned.startsWith("+"))
    {
      cleaned = cleaned.substring(1);
    }

    // Handle 639XXXXXXXXX format (NEW - 12 digits starting with 63)
    if (cleaned.startsWith("63") && cleaned.length() == 12)
    {
      return "+" + cleaned; // → +639XXXXXXXXX
    }
    // Handle 09XXXXXXXXX format (11 digits starting with 09)
    else if (cleaned.startsWith("09") && cleaned.length() == 11)
    {
      return "+63" + cleaned.substring(1); // → +639XXXXXXXXX
    }
    // Handle 9XXXXXXXXX format (10 digits starting with 9)
    else if (cleaned.startsWith("9") && cleaned.length() == 10)
    {
      return "+63" + cleaned; // → +639XXXXXXXXX
    }
    // Already has +63 (should have 13 chars total)
    else if (cleaned.startsWith("63"))
    {
      return "+" + cleaned;
    }
  }

  // For international or fallback
  if (!cleaned.startsWith("+"))
  {
    return "+" + cleaned;
  }

  return cleaned;
}

// ==================== SMS MESSAGE GENERATION ====================

String generateSMSMessage(String patientName, String medicine, int quantity, String time, int container, int minutesUntil)
{
  // Get settings
  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT value FROM settings WHERE key = 'smsSettings'", -1, &stmt, 0);

  JsonDocument smsSettings;
  String message = "";

  if (sqlite3_step(stmt) == SQLITE_ROW)
  {
    String settingsJson = (const char *)sqlite3_column_text(stmt, 0);
    deserializeJson(smsSettings, settingsJson);

    String selectedTemplate = smsSettings["selectedTemplate"].as<String>();

    if (minutesUntil > 0)
    {
      // PRE-REMINDER MESSAGE (with "in X minutes")
      if (selectedTemplate == "default")
      {
        message = "Reminder: " + patientName + " needs to take " + medicine + " (" + String(quantity) + " pill(s)) at " + time + " (in " + String(minutesUntil) + " minutes)";
      }
      else if (selectedTemplate == "simple")
      {
        message = patientName + " - " + medicine + " at " + time + " (in " + String(minutesUntil) + " minutes)";
      }
      else if (selectedTemplate == "detailed")
      {
        message = "Hello! This is a reminder that " + patientName + " needs to take " + String(quantity) + " pill(s) of " + medicine + " at " + time + " (in " + String(minutesUntil) + " minutes) from Container " + String(container) + ". Please ensure medication is taken on time.";
      }
      else if (selectedTemplate == "custom")
      {
        message = smsSettings["customMessage"].as<String>();
        message.replace("[PATIENT]", patientName);
        message.replace("[MEDICINE]", medicine);
        message.replace("[QUANTITY]", String(quantity));
        message.replace("[TIME]", time);
        message.replace("[CONTAINER]", String(container));
        message.replace("[MINUTES_UNTIL]", String(minutesUntil));
        message.replace("[DATE]", getCurrentDate());
      }
    }
    else
    {
      // EXACT TIME MESSAGE (original logic)
      if (selectedTemplate == "default")
      {
        message = "Reminder: " + patientName + " needs to take " + medicine + " (" + String(quantity) + " pill(s)) at " + time;
      }
      else if (selectedTemplate == "simple")
      {
        message = patientName + " - Time to take " + medicine + " at " + time;
      }
      else if (selectedTemplate == "detailed")
      {
        message = "Hello! This is a reminder that " + patientName + " needs to take " + String(quantity) + " pill(s) of " + medicine + " at " + time + " from Container " + String(container) + ". Please ensure medication is taken on time.";
      }
      else if (selectedTemplate == "custom")
      {
        message = smsSettings["customMessage"].as<String>();
        message.replace("[PATIENT]", patientName);
        message.replace("[MEDICINE]", medicine);
        message.replace("[QUANTITY]", String(quantity));
        message.replace("[TIME]", time);
        message.replace("[CONTAINER]", String(container));
        message.replace("[DATE]", getCurrentDate());
      }
    }
  }
  else
  {
    // Fallback
    if (minutesUntil > 0)
    {
      message = "Reminder: " + patientName + " needs to take " + medicine + " (" + String(quantity) + " pill(s)) at " + time + " (in " + String(minutesUntil) + " minutes)";
    }
    else
    {
      message = "Reminder: " + patientName + " needs to take " + medicine + " (" + String(quantity) + " pill(s)) at " + time;
    }
  }

  sqlite3_finalize(stmt);
  return message;
}

void checkMedicationSchedule()
{
  if (!sim800Ready)
    return;

  String currentTime = getCurrentTime();
  String currentDate = getCurrentDate();
  int currentDay = getCurrentDayOfWeek();

  String dayNames[] = {"sunday", "monday", "tuesday", "wednesday", "thursday", "friday", "saturday"};
  String todayName = dayNames[currentDay];

  // Get SMS settings
  sqlite3_stmt *settingsStmt;
  sqlite3_prepare_v2(db, "SELECT value FROM settings WHERE key = 'smsSettings'", -1, &settingsStmt, 0);

  JsonDocument smsSettings;
  if (sqlite3_step(settingsStmt) == SQLITE_ROW)
  {
    String settingsJson = (const char *)sqlite3_column_text(settingsStmt, 0);
    deserializeJson(smsSettings, settingsJson);
  }
  sqlite3_finalize(settingsStmt);

  // Get patient name
  sqlite3_prepare_v2(db, "SELECT value FROM settings WHERE key = 'patientName'", -1, &settingsStmt, 0);
  String patientName = "Patient";
  if (sqlite3_step(settingsStmt) == SQLITE_ROW)
  {
    patientName = (const char *)sqlite3_column_text(settingsStmt, 0);
  }
  sqlite3_finalize(settingsStmt);

  if (!smsSettings["phoneNumbers"].is<JsonArray>() || smsSettings["phoneNumbers"].size() == 0)
  {
    return;
  }

  // Get phone number
  String phoneNumber = smsSettings["phoneNumbers"][0].as<String>();
  String phoneFormat = smsSettings["phoneFormat"].as<String>();
  phoneNumber = formatPhoneNumber(phoneNumber, phoneFormat);

  // Check each container for scheduled medication
  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT id, medicine_name, quantity, interval_hours, interval_minutes, start_time, selected_days FROM containers", -1, &stmt, 0);

  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    int containerId = sqlite3_column_int(stmt, 0);
    String medicineName = (const char *)sqlite3_column_text(stmt, 1);
    int quantity = sqlite3_column_int(stmt, 2);
    int intervalHours = sqlite3_column_int(stmt, 3);
    int intervalMinutes = sqlite3_column_int(stmt, 4);
    String startTime = (const char *)sqlite3_column_text(stmt, 5);
    String selectedDaysJson = (const char *)sqlite3_column_text(stmt, 6);

    JsonDocument daysDoc;
    deserializeJson(daysDoc, selectedDaysJson);
    JsonArray selectedDays = daysDoc.as<JsonArray>();

    // Check if scheduled for today
    bool isScheduledToday = false;
    for (JsonVariant day : selectedDays)
    {
      if (day.as<String>() == todayName)
      {
        isScheduledToday = true;
        break;
      }
    }

    if (!isScheduledToday)
      continue;

    // Calculate times
    int startHour = startTime.substring(0, 2).toInt();
    int startMinute = startTime.substring(3, 5).toInt();
    int totalIntervalMinutes = (intervalHours * 60) + intervalMinutes;
    int startTimeMinutes = (startHour * 60) + startMinute;

    int currentHour = currentTime.substring(0, 2).toInt();
    int currentMinute = currentTime.substring(3, 5).toInt();
    int currentTimeMinutes = (currentHour * 60) + currentMinute;

    // Get SMS timing settings
    String smsTiming = smsSettings["smsTiming"].as<String>();
    int minutesBefore = smsSettings["minutesBefore"].as<int>();

    // Check all possible dose times for today
    for (int i = 0; i < 24; i++)
    {
      int doseTimeMinutes = startTimeMinutes + (i * totalIntervalMinutes);
      if (doseTimeMinutes >= 1440)
        break;

      // Handle "before" timing (pre-reminder)
      if (smsTiming == "before" && minutesBefore > 0)
      {
        int reminderTimeMinutes = doseTimeMinutes - minutesBefore;
        if (reminderTimeMinutes >= 0 && abs(currentTimeMinutes - reminderTimeMinutes) <= 1)
        {
          String doseId = String(containerId) + "_" + currentDate + "_" + String(reminderTimeMinutes) + "_pre";

          // Check if already sent
          bool alreadySent = false;
          for (String &sentId : sentSMSToday)
          {
            if (sentId == doseId)
            {
              alreadySent = true;
              break;
            }
          }

          if (!alreadySent && (millis() - lastSMSAttempt >= SMS_COOLDOWN))
          {
            Serial.println("\n🔔 PRE-REMINDER MEDICATION NOTIFICATION!");
            Serial.print("  Container ");
            Serial.print(containerId);
            Serial.print(": ");
            Serial.println(medicineName);

            String doseTimeFormatted = formatTimeFromMinutes(doseTimeMinutes);
            String message = generateSMSMessage(patientName, medicineName, quantity,
                                                doseTimeFormatted, containerId, minutesBefore);

            lastSMSAttempt = millis();
            bool sent = sendSMS(phoneNumber, message);

            if (sent)
            {
              sentSMSToday.push_back(doseId);

              // Log to history
              sqlite3_stmt *histStmt;
              sqlite3_prepare_v2(db, "INSERT INTO history(container_id, medicine, quantity, datetime, status) VALUES(?,?,?,?,'pre_reminder_sent')", -1, &histStmt, 0);
              sqlite3_bind_int(histStmt, 1, containerId);
              sqlite3_bind_text(histStmt, 2, medicineName.c_str(), -1, SQLITE_TRANSIENT);
              sqlite3_bind_int(histStmt, 3, quantity);
              sqlite3_bind_text(histStmt, 4, getCurrentDateTime().c_str(), -1, SQLITE_TRANSIENT);
              sqlite3_step(histStmt);
              sqlite3_finalize(histStmt);
            }
          }
        }
      }

      // Check for exact time
      if (abs(currentTimeMinutes - doseTimeMinutes) <= 1)
      {
        String doseId = String(containerId) + "_" + currentDate + "_" + String(doseTimeMinutes);

        // Check if already sent
        bool alreadySent = false;
        for (String &sentId : sentSMSToday)
        {
          if (sentId == doseId)
          {
            alreadySent = true;
            break;
          }
        }

        if (!alreadySent && (millis() - lastSMSAttempt >= SMS_COOLDOWN))
        {
          Serial.println("\n🔔 MEDICATION REMINDER TIME!");
          Serial.print("  Container ");
          Serial.print(containerId);
          Serial.print(": ");
          Serial.println(medicineName);

          String message = generateSMSMessage(patientName, medicineName, quantity,
                                              getCurrentTime(), containerId, 0);

          lastSMSAttempt = millis();
          bool sent = sendSMS(phoneNumber, message);

          if (sent)
          {
            sentSMSToday.push_back(doseId);

            // Log to history
            sqlite3_stmt *histStmt;
            sqlite3_prepare_v2(db, "INSERT INTO history(container_id, medicine, quantity, datetime, status) VALUES(?,?,?,?,'reminder_sent')", -1, &histStmt, 0);
            sqlite3_bind_int(histStmt, 1, containerId);
            sqlite3_bind_text(histStmt, 2, medicineName.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(histStmt, 3, quantity);
            sqlite3_bind_text(histStmt, 4, getCurrentDateTime().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(histStmt);
            sqlite3_finalize(histStmt);
          }
        }
      }
    }
  }
  sqlite3_finalize(stmt);
}

// ==================== WEB SERVER ROUTES SETUP ====================
void setupRoutes()
{
  // Debug endpoint to list all files in LittleFS
  server.on("/list-files", HTTP_GET, []()
            {
    String html = "<html><head><style>";
    html += "body{font-family:monospace;padding:20px;background:#1a1a1a;color:#0f0;}";
    html += "h1{color:#0f0;}";
    html += "ul{list-style:none;padding:0;}";
    html += "li{background:#003300;padding:10px;margin:5px 0;border-radius:5px;}";
    html += "</style></head><body><h1>📁 LittleFS Files</h1><ul>";
    
    File root = LittleFS.open("/");
    File file = root.openNextFile();
    
    if (!file) {
      html += "<li>⚠️ No files found!</li>";
    }
    
    while(file) {
      html += "<li>📄 " + String(file.name()) + " (" + String(file.size()) + " bytes)</li>";
      file = root.openNextFile();
    }
    
    html += "</ul><br><p><a href='/'>← Try Homepage</a> | <a href='/debug'>Debug Page</a></p></body></html>";
    server.send(200, "text/html", html); });

  // Manual file serving with better error handling
  server.on("/MediSyncEnhanced_3.html", HTTP_GET, []()
            {
    Serial.println("Request: /MediSyncEnhanced_3.html");
    if (LittleFS.exists("/MediSyncEnhanced_3.html")) {
      File file = LittleFS.open("/MediSyncEnhanced_3.html", "r");
      server.streamFile(file, "text/html");
      file.close();
    } else {
      server.send(404, "text/plain", "MediSyncEnhanced_3.html not found in LittleFS");
    } });

  server.on("/MediSyncEnhanced_3.css", HTTP_GET, []()
            {
    Serial.println("Request: /MediSyncEnhanced_3.css");
    if (LittleFS.exists("/MediSyncEnhanced_3.css")) {
      File file = LittleFS.open("/MediSyncEnhanced_3.css", "r");
      server.streamFile(file, "text/css");
      file.close();
    } else {
      server.send(404, "text/plain", "CSS file not found");
    } });

  server.on("/MediSyncEnhanced_3.js", HTTP_GET, []()
            {
    Serial.println("Request: /MediSyncEnhanced_3.js");
    if (LittleFS.exists("/MediSyncEnhanced_3.js")) {
      File file = LittleFS.open("/MediSyncEnhanced_3.js", "r");
      server.streamFile(file, "application/javascript");
      file.close();
    } else {
      server.send(404, "text/plain", "JS file not found");
    } });

  server.on("/manifest.json", HTTP_GET, []()
            {
    Serial.println("Request: /manifest.json");
    if (LittleFS.exists("/manifest.json")) {
      File file = LittleFS.open("/manifest.json", "r");
      server.streamFile(file, "application/json");
      file.close();
    } else {
      server.send(404, "text/plain", "manifest.json not found");
    } });

  server.on("/icon-192.png", HTTP_GET, []()
            {
    Serial.println("Request: /icon-192.png");
    if (LittleFS.exists("/icon-192.png")) {
      File file = LittleFS.open("/icon-192.png", "r");
      server.streamFile(file, "image/png");
      file.close();
    } else {
      server.send(404, "text/plain", "Icon not found");
    } });

  server.on("/icon-512.png", HTTP_GET, []()
            {
    Serial.println("Request: /icon-512.png");
    if (LittleFS.exists("/icon-512.png")) {
      File file = LittleFS.open("/icon-512.png", "r");
      server.streamFile(file, "image/png");
      file.close();
    } else {
      server.send(404, "text/plain", "Icon not found");
    } });

  server.on("/service-worker.js", HTTP_GET, []()
            {
    Serial.println("Request: /service-worker.js");
    if (LittleFS.exists("/service-worker.js")) {
      File file = LittleFS.open("/service-worker.js", "r");
      server.sendHeader("Cache-Control", "no-cache");
      server.sendHeader("Service-Worker-Allowed", "/");
      server.streamFile(file, "application/javascript");
      file.close();
    } else {
      server.send(404, "text/plain", "service-worker.js not found");
    } });

  // Fallback for root path
  server.on("/", HTTP_GET, []()
            {
    Serial.println("Root path requested");
    
    // List of possible index files to try
    const char* indexFiles[] = {
      "/MediSyncEnhanced_3.html",
      "/index.html",
      "MediSyncEnhanced_3.html",
      "index.html"
    };
    
    for (int i = 0; i < 4; i++) {
      Serial.print("Checking: ");
      Serial.println(indexFiles[i]);
      if (LittleFS.exists(indexFiles[i])) {
        Serial.print("✓ Found file: ");
        Serial.println(indexFiles[i]);
        File file = LittleFS.open(indexFiles[i], "r");
        if (file) {
          server.streamFile(file, "text/html");
          file.close();
          return;
        }
      }
    }
    
    // If no files found, show helpful error page
    String html = "<!DOCTYPE html><html><head>";
    html += "<title>MediSync - Setup Required</title>";
    html += "<style>body{font-family:Arial;padding:40px;background:#1a1a1a;color:#0f0;}";
    html += "h1{color:#f00;}a{color:#0ff;}</style></head><body>";
    html += "<h1>❌ Web Interface Files Not Found</h1>";
    html += "<p>The web interface files are not uploaded to LittleFS.</p>";
    html += "<h3>Next Steps:</h3>";
    html += "<ol><li>Check what files are uploaded: <a href='/list-files'>View Files</a></li>";
    html += "<li>View system status: <a href='/debug'>Debug Page</a></li>";
    html += "<li>Re-upload files using ESP32 Sketch Data Upload tool</li></ol>";
    html += "</body></html>";
    server.send(404, "text/html", html); });

  // Original API routes
  server.on("/api/containers", HTTP_GET, getContainers);
  server.on("/api/containers", HTTP_POST, saveContainer);
  server.on("/api/containers", HTTP_DELETE, deleteContainer);

  server.on("/api/history", HTTP_GET, getHistory);
  server.on("/api/history", HTTP_POST, saveHistory);
  server.on("/api/history", HTTP_DELETE, deleteHistory);

  server.on("/api/refill", HTTP_GET, getRefill);
  server.on("/api/refill", HTTP_POST, saveRefill);
  server.on("/api/refill", HTTP_DELETE, deleteRefill);

  server.on("/api/contacts", HTTP_GET, getContacts);
  server.on("/api/contacts", HTTP_POST, saveContact);
  server.on("/api/contacts", HTTP_DELETE, deleteContact);

  server.on("/api/settings", HTTP_GET, getSettings);
  server.on("/api/settings", HTTP_POST, saveSettings);

  server.on("/api/backup", HTTP_GET, backupDB);
  server.on("/api/reset", HTTP_POST, resetData);
  server.on("/debug", HTTP_GET, debugPage);

  // SMS specific endpoints
  server.on("/api/sms/test", HTTP_POST, testSMS);
  server.on("/api/sms/status", HTTP_GET, getSMSStatus);

  // Hardware control endpoints
  server.on("/api/controlServo", HTTP_POST, handleControlServo);
  server.on("/api/sensorData", HTTP_GET, handleGetSensorData);
  server.on("/api/systemStatus", HTTP_GET, handleGetSystemStatus);
  server.on("/api/setAlarmTime", HTTP_POST, handleSetAlarmTime);

  // Camera routes
  server.on("/api/triggerCamera", HTTP_POST, handleTriggerCamera);
  server.on("/api/uploadImage", HTTP_POST, handleUploadImage);
  server.on("/api/images", HTTP_GET, handleGetImages);
  server.on("/api/cameraConfig", HTTP_POST, handleCameraConfig);

  // Image serving route
  server.on("/api/image", HTTP_GET, []()
            {
    String historyId = server.arg("historyId");
    String seq = server.arg("seq");
    
    if (historyId.length() == 0 || seq.length() == 0) {
      server.send(400, "text/plain", "Missing parameters");
      return;
    }
    
    String imagePath = "/images/" + historyId + "/" + seq + ".jpg";
    
    if (LittleFS.exists(imagePath)) {
      File file = LittleFS.open(imagePath, "r");
      if (file) {
        server.sendHeader("Content-Type", "image/jpeg");
        server.sendHeader("Cache-Control", "max-age=3600");
        server.streamFile(file, "image/jpeg");
        file.close();
      } else {
        server.send(500, "text/plain", "Error reading image");
      }
    } else {
      server.send(404, "text/plain", "Image not found");
    } });

  // Handle not found
  server.onNotFound([]()
                    {
    String message = "File Not Found\n\n";
    message += "URI: ";
    message += server.uri();
    message += "\nMethod: ";
    message += (server.method() == HTTP_GET) ? "GET" : "POST";
    message += "\nArguments: ";
    message += server.args();
    message += "\n";
    for (uint8_t i = 0; i < server.args(); i++) {
      message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
    }
    server.send(404, "text/plain", message); });

  server.enableCORS(true);
}

void sendCORS()
{
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,DELETE,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

// ==================== WEB SERVER HARDWARE HANDLERS ====================

void handleControlServo()
{
  Serial.println("POST /api/controlServo");

  if (!server.hasArg("servo") || !server.hasArg("angle"))
  {
    server.send(400, "application/json", "{\"error\":\"Missing parameters\"}");
    return;
  }

  int servoIndex = server.arg("servo").toInt();
  int angle = server.arg("angle").toInt();

  if (servoIndex < 0 || servoIndex >= 5)
  {
    server.send(400, "application/json", "{\"error\":\"Invalid servo index\"}");
    return;
  }

  if (angle < 0 || angle > 180)
  {
    server.send(400, "application/json", "{\"error\":\"Invalid angle\"}");
    return;
  }

  controlServo(servoIndex, angle);

  server.send(200, "application/json", "{\"success\":true,\"message\":\"Servo controlled\"}");
}

void handleGetSensorData()
{
  Serial.println("GET /api/sensorData");

  JsonDocument doc;
  doc["temperature"] = currentTemperature;
  doc["humidity"] = currentHumidity;
  doc["highHumidity"] = (currentHumidity > HUMIDITY_THRESHOLD);
  doc["objectDetected"] = isObjectDetected;
  doc["alarmActive"] = alarmActive;
  doc["systemStatus"] = systemStatus;
  doc["currentServo"] = currentServoIndex;
  doc["currentTime"] = getCurrentDateTime();

  String response;
  serializeJson(doc, response);

  server.send(200, "application/json", response);
}

void handleGetSystemStatus()
{
  Serial.println("GET /api/systemStatus");

  JsonDocument doc;
  doc["wifiStatus"] = (WiFi.status() == WL_CONNECTED) ? "connected" : "disconnected";
  doc["ipAddress"] = WiFi.localIP().toString();
  doc["sim800Ready"] = sim800Ready;
  doc["alarmTime"] = "Based on container schedules";
  doc["currentDateTime"] = getCurrentDateTime();
  doc["smsSentToday"] = sentSMSToday.size();
  doc["temperature"] = currentTemperature;
  doc["humidity"] = currentHumidity;
  doc["highHumidity"] = (currentHumidity > HUMIDITY_THRESHOLD);

  String response;
  serializeJson(doc, response);

  server.send(200, "application/json", response);
}

void handleSetAlarmTime()
{
  Serial.println("POST /api/setAlarmTime");

  // This endpoint is deprecated - alarm times are now based on container schedules
  server.send(200, "application/json",
              "{\"success\":true,\"message\":\"Alarm times are controlled by container schedules\"}");
}

// ==================== CAMERA HANDLERS ====================

void handleCameraConfig()
{
  Serial.println("POST /api/cameraConfig");

  if (!server.hasArg("plain"))
  {
    server.send(400, "application/json", "{\"error\":\"Missing request body\"}");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok)
  {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  String cameraIP = doc["camera_ip"];
  if (cameraIP.length() > 0)
  {
    CAMERA_IP = cameraIP;
    cameraConfigured = true;
    Serial.println("✅ Camera IP configured: " + CAMERA_IP);
    server.send(200, "application/json", "{\"success\":true}");
  }
  else
  {
    server.send(400, "application/json", "{\"error\":\"Invalid camera IP\"}");
  }
}

void handleTriggerCamera()
{
  Serial.println("POST /api/triggerCamera");

  if (!server.hasArg("plain"))
  {
    server.send(400, "application/json", "{\"error\":\"Missing request body\"}");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok)
  {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  String historyId = doc["history_id"];
  if (historyId.length() == 0)
  {
    server.send(400, "application/json", "{\"error\":\"Missing history_id\"}");
    return;
  }

  if (!cameraConfigured)
  {
    server.send(500, "application/json", "{\"error\":\"Camera not configured\"}");
    return;
  }

  triggerCameraCapture(historyId);
  server.send(200, "application/json", "{\"success\":true, \"message\":\"Camera triggered\"}");
}

void triggerCameraCapture(String historyId)
{
  if (!cameraConfigured)
  {
    Serial.println("❌ Camera not configured - skipping photo capture");
    return;
  }

  Serial.println("📸 Triggering camera capture for history: " + historyId);

  HTTPClient http;
  String cameraURL = CAMERA_IP + "/capture";

  http.begin(cameraURL);
  http.addHeader("Content-Type", "application/json");

  JsonDocument doc;
  doc["history_id"] = historyId;

  String requestBody;
  serializeJson(doc, requestBody);

  int httpCode = http.POST(requestBody);

  if (httpCode == 202)
  {
    Serial.println("✅ Camera trigger successful - burst started");
  }
  else
  {
    Serial.println("❌ Camera trigger failed: " + String(httpCode));

    // Try to get error response
    String response = http.getString();
    Serial.println("   Response: " + response);
  }

  http.end();
}

void handleUploadImage()
{
  Serial.println("POST /api/uploadImage - Binary image upload");

  esp_task_wdt_reset();

  String historyId = server.header("X-History-Id");
  String sequence = server.header("X-Sequence");

  if (historyId.length() == 0 || sequence.length() == 0)
  {
    server.send(400, "application/json", "{\"error\":\"Missing headers\"}");
    return;
  }

  // Create directory for this history entry
  String imageDir = "/images/" + historyId;
  if (!LittleFS.exists(imageDir))
  {
    LittleFS.mkdir(imageDir);
  }

  // Save image as binary file
  String filename = imageDir + "/" + sequence + ".jpg";
  File file = LittleFS.open(filename, "w");

  if (!file)
  {
    Serial.println("❌ Failed to open file for writing: " + filename);
    server.send(500, "application/json", "{\"error\":\"Failed to save image\"}");
    return;
  }

  // Get the content length
  String contentLengthStr = server.header("Content-Length");
  int contentLength = contentLengthStr.toInt();

  if (contentLength == 0)
  {
    file.close();
    server.send(400, "application/json", "{\"error\":\"No image data\"}");
    return;
  }

  // Read binary data directly from client
  int bytesWritten = 0;
  uint8_t buffer[512];
  esp_task_wdt_reset();

  unsigned long uploadStartTime = millis();
  const unsigned long MAX_UPLOAD_TIME = 30000; // 30 seconds

  while (bytesWritten < contentLength)
  {
    if (millis() - uploadStartTime > MAX_UPLOAD_TIME)
    {
      file.close();
      LittleFS.remove(filename);
      server.send(408, "application/json", "{\"error\":\"Upload timeout\"}");
      return;
    }
    size_t bytesAvailable = server.client().available();
    if (bytesAvailable > 0)
    {
      int bytesToRead = min((size_t)sizeof(buffer), bytesAvailable);
      int bytesRead = server.client().readBytes(buffer, bytesToRead);
      file.write(buffer, bytesRead);
      bytesWritten += bytesRead;
    }
    else
    {
      delay(10);
      esp_task_wdt_reset();
    }
  }

  file.close();

  Serial.printf("✅ Image saved: %s (%d bytes)\n", filename.c_str(), bytesWritten);
  server.send(200, "application/json", "{\"success\":true}");
}

void handleGetImages()
{
  String historyId = server.arg("historyId");

  if (historyId.length() == 0)
  {
    server.send(400, "application/json", "{\"error\":\"Missing historyId\"}");
    return;
  }

  String imageDir = "/images/" + historyId;

  if (!LittleFS.exists(imageDir))
  {
    server.send(404, "application/json", "{\"error\":\"No images found\"}");
    return;
  }

  // Return list of available images
  JsonDocument doc;
  JsonArray images = doc.to<JsonArray>();

  for (int i = 0; i < 7; i++)
  {
    String imagePath = imageDir + "/" + String(i) + ".jpg";
    if (LittleFS.exists(imagePath))
    {
      images.add("/api/image?historyId=" + historyId + "&seq=" + String(i));
    }
  }

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void testSMS()
{
  Serial.println("POST /api/sms/test");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));

  String phoneNumber = doc["phoneNumber"].as<String>();
  String message = doc["message"].as<String>();
  String phoneFormat = doc["phoneFormat"].as<String>();

  if (phoneNumber.length() == 0 || message.length() == 0)
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"Phone number and message required\"}");
    return;
  }

  phoneNumber = formatPhoneNumber(phoneNumber, phoneFormat);

  Serial.println("Test SMS request:");
  Serial.println("To: " + phoneNumber);
  Serial.println("Message: " + message);

  if (!sim800Ready)
  {
    sendCORS();
    server.send(503, "application/json", "{\"error\":\"SIM800L not ready\",\"details\":\"" + lastSMSError + "\"}");
    return;
  }

  bool sent = sendSMS(phoneNumber, message);

  if (sent)
  {
    sendCORS();
    server.send(200, "application/json", "{\"success\":true,\"message\":\"SMS sent successfully\"}");
  }
  else
  {
    sendCORS();
    server.send(500, "application/json", "{\"error\":\"SMS send failed\",\"details\":\"" + lastSMSError + "\"}");
  }
}

void getSMSStatus()
{
  Serial.println("GET /api/sms/status");

  JsonDocument doc;
  doc["sim800Ready"] = sim800Ready;
  doc["lastError"] = lastSMSError;
  doc["smsSentToday"] = sentSMSToday.size();

  String response;
  serializeJson(doc, response);
  sendCORS();
  server.send(200, "application/json", response);
}

void resetData()
{
  Serial.println("POST /api/reset");

  char *err = 0;
  sqlite3_exec(db, "DELETE FROM containers", 0, 0, &err);
  if (err)
    sqlite3_free(err);
  sqlite3_exec(db, "DELETE FROM history", 0, 0, &err);
  if (err)
    sqlite3_free(err);
  sqlite3_exec(db, "DELETE FROM refill", 0, 0, &err);
  if (err)
    sqlite3_free(err);
  sqlite3_exec(db, "DELETE FROM contacts", 0, 0, &err);
  if (err)
    sqlite3_free(err);
  sqlite3_exec(db, "DELETE FROM settings", 0, 0, &err);
  if (err)
    sqlite3_free(err);

  sentSMSToday.clear();

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void getContainers()
{
  Serial.println("GET /api/containers");

  esp_task_wdt_reset();

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT id,medicine_name,quantity,interval_hours,interval_minutes,start_time,selected_days FROM containers", -1, &stmt, 0);

  JsonDocument doc;
  JsonObject obj = doc.to<JsonObject>();

  int rowCount = 0;
  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    String id = String(sqlite3_column_int(stmt, 0));
    JsonObject c = obj[id].to<JsonObject>();
    c["medicineName"] = (const char *)sqlite3_column_text(stmt, 1);
    c["quantity"] = sqlite3_column_int(stmt, 2);
    c["intervalHours"] = sqlite3_column_int(stmt, 3);
    c["intervalMinutes"] = sqlite3_column_int(stmt, 4);
    c["startTime"] = (const char *)sqlite3_column_text(stmt, 5);

    JsonDocument days;
    deserializeJson(days, (const char *)sqlite3_column_text(stmt, 6));
    c["selectedDays"] = days.as<JsonArray>();

    if (++rowCount % 5 == 0)
    {
      esp_task_wdt_reset();
    }
  }
  sqlite3_finalize(stmt);

  String res;
  serializeJson(doc, res);
  sendCORS();
  server.send(200, "application/json", res);
}

void saveContainer()
{
  Serial.println("POST /api/containers");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));

  String days;
  serializeJson(doc["selectedDays"], days);

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO containers VALUES(?,?,?,?,?,?,?)", -1, &stmt, 0);

  sqlite3_bind_int(stmt, 1, doc["id"]);
  sqlite3_bind_text(stmt, 2, doc["medicineName"].as<String>().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int(stmt, 3, doc["quantity"]);
  sqlite3_bind_int(stmt, 4, doc["intervalHours"]);
  sqlite3_bind_int(stmt, 5, doc["intervalMinutes"]);
  sqlite3_bind_text(stmt, 6, doc["startTime"].as<String>().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 7, days.c_str(), -1, SQLITE_TRANSIENT);

  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  Serial.println("✓ Container saved");
  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void deleteContainer()
{
  Serial.println("DELETE /api/containers");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  int id = doc["id"];

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "DELETE FROM containers WHERE id = ?", -1, &stmt, 0);
  sqlite3_bind_int(stmt, 1, id);
  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void getHistory()
{
  lastWebRequest = millis();
  esp_task_wdt_reset();

  Serial.println("GET /api/history");

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT id,container_id,medicine,quantity,datetime,status FROM history ORDER BY datetime DESC LIMIT 100", -1, &stmt, 0);

  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();

  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    JsonObject item = arr.add<JsonObject>();
    item["id"] = sqlite3_column_int(stmt, 0);
    item["container"] = sqlite3_column_int(stmt, 1);
    item["medicine"] = (const char *)sqlite3_column_text(stmt, 2);
    item["quantity"] = sqlite3_column_int(stmt, 3);
    item["datetime"] = (const char *)sqlite3_column_text(stmt, 4);
    item["status"] = (const char *)sqlite3_column_text(stmt, 5);
  }
  sqlite3_finalize(stmt);

  String res;
  serializeJson(doc, res);
  sendCORS();
  server.send(200, "application/json", res);
}

void saveHistory()
{
  Serial.println("POST /api/history");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "INSERT INTO history(container_id,medicine,quantity,datetime,status) VALUES(?,?,?,?,?)", -1, &stmt, 0);
  sqlite3_bind_int(stmt, 1, doc["container"]);
  sqlite3_bind_text(stmt, 2, doc["medicine"].as<String>().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int(stmt, 3, doc["quantity"]);
  sqlite3_bind_text(stmt, 4, doc["datetime"].as<String>().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 5, doc["status"].as<String>().c_str(), -1, SQLITE_TRANSIENT);

  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void deleteHistory()
{
  Serial.println("DELETE /api/history");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  int id = doc["id"];

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "DELETE FROM history WHERE id = ?", -1, &stmt, 0);
  sqlite3_bind_int(stmt, 1, id);
  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void getRefill()
{
  Serial.println("GET /api/refill");

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT container_id,total_pills,remaining_pills,last_refill FROM refill", -1, &stmt, 0);

  JsonDocument doc;
  JsonObject obj = doc.to<JsonObject>();

  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    String id = String(sqlite3_column_int(stmt, 0));
    JsonObject r = obj[id].to<JsonObject>();
    r["totalPills"] = sqlite3_column_int(stmt, 1);
    r["remainingPills"] = sqlite3_column_int(stmt, 2);
    r["lastRefill"] = (const char *)sqlite3_column_text(stmt, 3);
  }
  sqlite3_finalize(stmt);

  String res;
  serializeJson(doc, res);
  sendCORS();
  server.send(200, "application/json", res);
}

void saveRefill()
{
  Serial.println("POST /api/refill");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO refill VALUES(?,?,?,?)", -1, &stmt, 0);
  sqlite3_bind_int(stmt, 1, doc["containerId"]);
  sqlite3_bind_int(stmt, 2, doc["totalPills"]);
  sqlite3_bind_int(stmt, 3, doc["remainingPills"]);
  sqlite3_bind_text(stmt, 4, doc["lastRefill"].as<String>().c_str(), -1, SQLITE_TRANSIENT);

  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void deleteRefill()
{
  Serial.println("DELETE /api/refill");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  int containerId = doc["containerId"];

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "DELETE FROM refill WHERE container_id = ?", -1, &stmt, 0);
  sqlite3_bind_int(stmt, 1, containerId);
  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void getContacts()
{
  Serial.println("GET /api/contacts");

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT id,name,relation,phone FROM contacts", -1, &stmt, 0);

  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();

  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    JsonObject c = arr.add<JsonObject>();
    c["id"] = sqlite3_column_int(stmt, 0);
    c["name"] = (const char *)sqlite3_column_text(stmt, 1);
    c["relation"] = (const char *)sqlite3_column_text(stmt, 2);
    c["phone"] = (const char *)sqlite3_column_text(stmt, 3);
  }
  sqlite3_finalize(stmt);

  String res;
  serializeJson(doc, res);
  sendCORS();
  server.send(200, "application/json", res);
}

void saveContact()
{
  Serial.println("POST /api/contacts");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "INSERT INTO contacts(name,relation,phone) VALUES(?,?,?)", -1, &stmt, 0);
  sqlite3_bind_text(stmt, 1, doc["name"].as<String>().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, doc["relation"].as<String>().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, doc["phone"].as<String>().c_str(), -1, SQLITE_TRANSIENT);

  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void deleteContact()
{
  Serial.println("DELETE /api/contacts");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));
  int id = doc["id"];

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "DELETE FROM contacts WHERE id = ?", -1, &stmt, 0);
  sqlite3_bind_int(stmt, 1, id);
  sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void getSettings()
{
  Serial.println("GET /api/settings");

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT key,value FROM settings", -1, &stmt, 0);

  JsonDocument doc;
  JsonObject obj = doc.to<JsonObject>();

  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    String key = (const char *)sqlite3_column_text(stmt, 0);
    String val = (const char *)sqlite3_column_text(stmt, 1);

    JsonDocument vDoc;
    if (deserializeJson(vDoc, val) == DeserializationError::Ok)
    {
      obj[key] = vDoc.as<JsonVariant>();
    }
    else
    {
      obj[key] = val;
    }
  }
  sqlite3_finalize(stmt);

  String res;
  serializeJson(doc, res);
  sendCORS();
  server.send(200, "application/json", res);
}

void saveSettings()
{
  Serial.println("POST /api/settings");

  if (!server.hasArg("plain"))
  {
    sendCORS();
    server.send(400, "application/json", "{\"error\":\"No data\"}");
    return;
  }

  JsonDocument doc;
  deserializeJson(doc, server.arg("plain"));

  for (JsonPair kv : doc.as<JsonObject>())
  {
    String key = kv.key().c_str();
    String val;
    serializeJson(kv.value(), val);

    sqlite3_stmt *stmt;
    sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO settings VALUES(?,?)", -1, &stmt, 0);
    sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, val.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
  }

  Serial.println("✓ Settings saved");
  sendCORS();
  server.send(200, "application/json", "{\"success\":true}");
}

void backupDB()
{
  Serial.println("GET /api/backup");

  sqlite3_close(db);
  File f = LittleFS.open(DB_PATH, "r");
  if (!f)
  {
    sqlite3_open(DB_PATH, &db);
    sendCORS();
    server.send(500, "application/json", "{\"error\":\"Failed\"}");
    return;
  }

  server.sendHeader("Content-Disposition", "attachment; filename=medisync_backup.db");
  server.streamFile(f, "application/octet-stream");
  f.close();
  sqlite3_open(DB_PATH, &db);
}

void debugPage()
{
  String html = "<html><head><style>";
  html += "body{font-family:monospace;padding:20px;background:#1a1a1a;color:#0f0;}";
  html += "table{border-collapse:collapse;width:100%;margin:20px 0;}";
  html += "th,td{border:1px solid #0f0;padding:8px;text-align:left;}";
  html += "th{background:#0a0;color:#000;}";
  html += "h1,h2{color:#0f0;}";
  html += ".info{background:#003300;padding:15px;border-radius:8px;margin:20px 0;}";
  html += ".status{padding:10px;margin:10px 0;border-radius:5px;}";
  html += ".ok{background:#004400;color:#0f0;}";
  html += ".error{background:#440000;color:#f00;}";
  html += "</style></head><body>";
  html += "<h1>💊 MediSync + SMS System Debug</h1>";

  // System info
  html += "<div class='info'>";
  html += "<h2>📱 System Status</h2>";
  html += "<p><strong>Current Time:</strong> " + getCurrentDateTime() + "</p>";
  html += "<p><strong>WiFi:</strong> " + String(WiFi.status() == WL_CONNECTED ? "Connected (" + WiFi.localIP().toString() + ")" : "Disconnected") + "</p>";
  html += "<p><strong>Alarm Time:</strong> Based on container schedules</p>";
  html += "<p><strong>Temperature:</strong> " + String(currentTemperature) + "°C</p>";
  html += "<p><strong>Humidity:</strong> " + String(currentHumidity) + "%</p>";
  html += "<p><strong>Object Detected:</strong> " + String(isObjectDetected ? "Yes" : "No") + "</p>";
  html += "</div>";

  // SMS Status
  html += "<div class='info'>";
  html += "<h2>📨 SMS Module Status</h2>";
  html += "<div class='status " + String(sim800Ready ? "ok" : "error") + "'>";
  html += "<p><strong>SIM800L Status:</strong> " + String(sim800Ready ? "✓ Ready" : "✗ Not Ready") + "</p>";
  if (!sim800Ready && lastSMSError.length() > 0)
  {
    html += "<p><strong>Error:</strong> " + lastSMSError + "</p>";
  }
  html += "<p><strong>SMS Sent Today:</strong> " + String(sentSMSToday.size()) + "</p>";
  html += "</div></div>";

  // Hardware Status
  html += "<div class='info'>";
  html += "<h2>🔧 Hardware Status</h2>";
  html += "<div class='status " + String(alarmActive ? "error" : "ok") + "'>";
  html += "<p><strong>Alarm Active:</strong> " + String(alarmActive ? "Yes" : "No") + "</p>";
  html += "<p><strong>Current Servo:</strong> " + String(currentServoIndex) + "</p>";
  html += "</div></div>";

  // Containers
  html += "<h2>📦 Medicine Containers</h2><table><tr><th>ID</th><th>Medicine</th><th>Qty</th><th>Start Time</th><th>Days</th></tr>";
  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(db, "SELECT id,medicine_name,quantity,start_time,selected_days FROM containers", -1, &stmt, 0);
  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    html += "<tr><td>" + String(sqlite3_column_int(stmt, 0)) + "</td>";
    html += "<td>" + String((char *)sqlite3_column_text(stmt, 1)) + "</td>";
    html += "<td>" + String(sqlite3_column_int(stmt, 2)) + "</td>";
    html += "<td>" + String((char *)sqlite3_column_text(stmt, 3)) + "</td>";
    html += "<td>" + String((char *)sqlite3_column_text(stmt, 4)) + "</td></tr>";
  }
  html += "</table>";
  sqlite3_finalize(stmt);

  // Recent history
  html += "<h2>📜 Recent History</h2><table><tr><th>Container</th><th>Medicine</th><th>DateTime</th><th>Status</th></tr>";
  sqlite3_prepare_v2(db, "SELECT container_id,medicine,datetime,status FROM history ORDER BY datetime DESC LIMIT 10", -1, &stmt, 0);
  while (sqlite3_step(stmt) == SQLITE_ROW)
  {
    html += "<tr><td>" + String(sqlite3_column_int(stmt, 0)) + "</td>";
    html += "<td>" + String((char *)sqlite3_column_text(stmt, 1)) + "</td>";
    html += "<td>" + String((char *)sqlite3_column_text(stmt, 2)) + "</td>";
    html += "<td>" + String((char *)sqlite3_column_text(stmt, 3)) + "</td></tr>";
  }
  html += "</table>";
  sqlite3_finalize(stmt);

  html += "<br><p><a href='/'>← Back to MediSync</a></p>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}