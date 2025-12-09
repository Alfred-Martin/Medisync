#define LV_MEM_SIZE (256U * 1024U)

#include <Arduino.h>
#include <lvgl.h>
#include "lovyanGfxSetup.h"
#include "ui/ui.h"
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <Preferences.h>
#include <qrcode.h>

// ===== Persistent Storage =====
Preferences prefs;
bool settings_loaded = false;

int min(int a, int b) {
    return (a < b) ? a : b;
}

// Medicine list - stored in FLASH memory to save RAM
const char medicine_0[] PROGMEM = "Acarbose";
const char medicine_1[] PROGMEM = "Acetaminophen";
const char medicine_2[] PROGMEM = "Alendronate";
const char medicine_3[] PROGMEM = "Allopurinol";
const char medicine_4[] PROGMEM = "Amlodipine";
const char medicine_5[] PROGMEM = "Amoxicillin";
const char medicine_6[] PROGMEM = "Apixaban";
const char medicine_7[] PROGMEM = "Aspirin";
const char medicine_8[] PROGMEM = "Atorvastatin";
const char medicine_9[] PROGMEM = "Azithromycin";
const char medicine_10[] PROGMEM = "Bisoprolol";
const char medicine_11[] PROGMEM = "Bupropion";
const char medicine_12[] PROGMEM = "Buspirone";
const char medicine_13[] PROGMEM = "Calcium Carbonate";
const char medicine_14[] PROGMEM = "Carvedilol";
const char medicine_15[] PROGMEM = "Cefalexin";
const char medicine_16[] PROGMEM = "Cetirizine";
const char medicine_17[] PROGMEM = "Ciprofloxacin";
const char medicine_18[] PROGMEM = "Clarithromycin";
const char medicine_19[] PROGMEM = "Clopidogrel";
const char medicine_20[] PROGMEM = "Colchicine";
const char medicine_21[] PROGMEM = "Dapagliflozin";
const char medicine_22[] PROGMEM = "Decolgen";
const char medicine_23[] PROGMEM = "Diclofenac";
const char medicine_24[] PROGMEM = "Digoxin";
const char medicine_25[] PROGMEM = "Doxycycline";
const char medicine_26[] PROGMEM = "Duloxetine";
const char medicine_27[] PROGMEM = "Empagliflozin";
const char medicine_28[] PROGMEM = "Enalapril";
const char medicine_29[] PROGMEM = "Esomeprazole";
const char medicine_30[] PROGMEM = "Ezetimibe";
const char medicine_31[] PROGMEM = "Ferrous Sulfate";
const char medicine_32[] PROGMEM = "Folic Acid";
const char medicine_33[] PROGMEM = "Furosemide";
const char medicine_34[] PROGMEM = "Gabapentin";
const char medicine_35[] PROGMEM = "Gliclazide";
const char medicine_36[] PROGMEM = "Haloperidol";
const char medicine_37[] PROGMEM = "Hydrochlorothiazide";
const char medicine_38[] PROGMEM = "Hydroxychloroquine";
const char medicine_39[] PROGMEM = "Ibuprofen";
const char medicine_40[] PROGMEM = "Isoniazid";
const char medicine_41[] PROGMEM = "Isosorbide Mononitrate";
const char medicine_42[] PROGMEM = "Lamotrigine";
const char medicine_43[] PROGMEM = "Lansoprazole";
const char medicine_44[] PROGMEM = "Levetiracetam";
const char medicine_45[] PROGMEM = "Levothyroxine";
const char medicine_46[] PROGMEM = "Linagliptin";
const char medicine_47[] PROGMEM = "Lisinopril";
const char medicine_48[] PROGMEM = "Loratadine";
const char medicine_49[] PROGMEM = "Losartan";
const char medicine_50[] PROGMEM = "Magnesium Oxide";
const char medicine_51[] PROGMEM = "Mefenamic Acid";
const char medicine_52[] PROGMEM = "Meloxicam";
const char medicine_53[] PROGMEM = "Metformin";
const char medicine_54[] PROGMEM = "Metoprolol";
const char medicine_55[] PROGMEM = "Montelukast";
const char medicine_56[] PROGMEM = "Multivitamins";
const char medicine_57[] PROGMEM = "Naproxen";
const char medicine_58[] PROGMEM = "Nitroglycerin";
const char medicine_59[] PROGMEM = "Omeprazole";
const char medicine_60[] PROGMEM = "Ondansetron";
const char medicine_61[] PROGMEM = "Pantoprazole";
const char medicine_62[] PROGMEM = "Potassium Chloride";
const char medicine_63[] PROGMEM = "Prednisone";
const char medicine_64[] PROGMEM = "Propranolol";
const char medicine_65[] PROGMEM = "Quetiapine";
const char medicine_66[] PROGMEM = "Rosuvastatin";
const char medicine_67[] PROGMEM = "Sertraline";
const char medicine_68[] PROGMEM = "Simvastatin";
const char medicine_69[] PROGMEM = "Spironolactone";
const char medicine_70[] PROGMEM = "Tamsulosin";
const char medicine_71[] PROGMEM = "Telmisartan";
const char medicine_72[] PROGMEM = "Tramadol";
const char medicine_73[] PROGMEM = "Valsartan";
const char medicine_74[] PROGMEM = "Warfarin";

const char* const medicines[] PROGMEM = {
    medicine_0, medicine_1, medicine_2, medicine_3, medicine_4,
    medicine_5, medicine_6, medicine_7, medicine_8, medicine_9,
    medicine_10, medicine_11, medicine_12, medicine_13, medicine_14,
    medicine_15, medicine_16, medicine_17, medicine_18, medicine_19,
    medicine_20, medicine_21, medicine_22, medicine_23, medicine_24,
    medicine_25, medicine_26, medicine_27, medicine_28, medicine_29,
    medicine_30, medicine_31, medicine_32, medicine_33, medicine_34,
    medicine_35, medicine_36, medicine_37, medicine_38, medicine_39,
    medicine_40, medicine_41, medicine_42, medicine_43, medicine_44,
    medicine_45, medicine_46, medicine_47, medicine_48, medicine_49,
    medicine_50, medicine_51, medicine_52, medicine_53, medicine_54,
    medicine_55, medicine_56, medicine_57, medicine_58, medicine_59,
    medicine_60, medicine_61, medicine_62, medicine_63, medicine_64,
    medicine_65, medicine_66, medicine_67, medicine_68, medicine_69,
    medicine_70, medicine_71, medicine_72, medicine_73, medicine_74
};

const int MEDICINE_COUNT = 75;

// Helper function to read medicine names from PROGMEM
void get_medicine_name(int index, char* buffer, size_t bufsize) {
    char* med_ptr = (char*)pgm_read_ptr(&medicines[index]);
    strncpy_P(buffer, med_ptr, bufsize - 1);
    buffer[bufsize - 1] = '\0';
}

bool skip_validation = false;

// QR Code screen objects
lv_obj_t* qr_screen = NULL;
lv_obj_t* qr_canvas = NULL;

// Settings management
lv_obj_t* settings_btn = NULL;
lv_obj_t* settings_dialog = NULL;

// UI objects for medicine selector
lv_obj_t* medicine_screen = NULL;
lv_obj_t* search_box = NULL;
lv_obj_t* medicine_list = NULL;
lv_obj_t* selected_container = NULL;
lv_obj_t* selected_label = NULL;
lv_obj_t* next_btn = NULL;
lv_obj_t* back_btn_medicine = NULL;
lv_obj_t* keyboard = NULL;

// UI objects for START TIME picker (12-hour format)
lv_obj_t* start_time_screen = NULL;
lv_obj_t* start_hour_roller = NULL;
lv_obj_t* start_minute_roller = NULL;
lv_obj_t* start_ampm_roller = NULL;
lv_obj_t* start_time_colon_label = NULL;

// UI objects for time picker
lv_obj_t* time_picker_screen = NULL;
lv_obj_t* hour_roller = NULL;
lv_obj_t* minute_roller = NULL;
lv_obj_t* time_colon_label = NULL;

lv_obj_t* start_time_next_btn = NULL;
lv_obj_t* repeat_time_next_btn = NULL;

// UI objects for "Use Another Container?" screen
lv_obj_t* another_container_screen = NULL;

// UI objects for Summary screen
lv_obj_t* summary_screen = NULL;
lv_obj_t* summary_list = NULL;
lv_obj_t* confirmation_dialog = NULL;
lv_obj_t* back_confirmation_dialog = NULL; 

// ===== NEW: Medication Schedule Screen =====
lv_obj_t* schedule_screen = NULL;
lv_obj_t* next_medication_container = NULL;
lv_obj_t* countdown_label = NULL;
lv_obj_t* upcoming_list = NULL;
lv_timer_t* schedule_timer = NULL;
lv_obj_t* current_time_label = NULL;
lv_obj_t* schedule_title = NULL;
lv_obj_t* next_med_label = NULL;
lv_obj_t* upcoming_title = NULL;
lv_obj_t* refresh_btn = NULL;

// ===== SMS NUMBER ENTRY SCREEN OBJECTS =====
lv_obj_t* sms_number_screen = NULL;
lv_obj_t* phone_input = NULL;
lv_obj_t* phone_keyboard = NULL;
lv_obj_t* save_phone_btn = NULL;
String saved_phone_number = "";

lv_obj_t* active_dialog = NULL;

// ===== Toast and Loading Indicator Objects =====
lv_obj_t* toast_container = NULL;
lv_obj_t* loading_spinner = NULL;
lv_obj_t* loading_overlay = NULL;
lv_timer_t* toast_timer = NULL;
lv_timer_t* loading_timer = NULL;
lv_anim_t shake_anim;

// Custom medicines storage (shared across all containers)
#define MAX_CUSTOM_MEDICINES 50

// Multi-container support
#define NUM_CONTAINERS 5
char selected_medicines[NUM_CONTAINERS][50] = {"", "", "", "", ""};
int current_container = 0;

// Configuration validation - REDUCED SIZE
struct ValidationError {
    char message[100];  // Reduced from 150 to 100
    int container_idx;
    bool is_warning;
};

#define MAX_VALIDATION_ERRORS 10  // Reduced from 10 to 5
ValidationError *validation_errors = nullptr;
int validation_error_count = 0;

// START TIME support (12-hour format)
int32_t start_hours_12[NUM_CONTAINERS] = {0, 0, 0, 0, 0};
int32_t start_minutes[NUM_CONTAINERS] = {0, 0, 0, 0, 0};
int32_t start_ampm[NUM_CONTAINERS] = {0, 0, 0, 0, 0};
char start_time_display_buffer[16];

// Quantity support
int32_t pill_quantities[NUM_CONTAINERS] = {0, 0, 0, 0, 0};
int32_t current_quantity_container = 0;
char quantity_text_buffer[16];

// Time picker support
int32_t selected_hours[NUM_CONTAINERS] = {0, 0, 0, 0, 0};
int32_t selected_minutes[NUM_CONTAINERS] = {0, 0, 0, 0, 0};
char time_display_buffer[16];

// Days selection support
bool selected_days[NUM_CONTAINERS][7] = {
    {false, false, false, false, false, false, false},
    {false, false, false, false, false, false, false},
    {false, false, false, false, false, false, false},
    {false, false, false, false, false, false, false},
    {false, false, false, false, false, false, false}
};

// Container configuration status tracking
bool container_configured[NUM_CONTAINERS] = {false, false, false, false, false};

// Custom medicines storage
char (*custom_medicines)[50] = nullptr;
int custom_medicine_count = 0;

// ===== NEW: Medication Schedule Data Structures =====
struct MedicationSchedule {
    int container_idx;
    char medicine_name[50];
    int quantity;
    int hour_24;        // 24-hour format hour
    int minute;
    bool is_am;         // For display purposes
    int repeat_hours;
    int repeat_minutes;
    bool days[7];       // Days of week
    time_t next_dose_time; // Next scheduled dose time
    bool is_taken;      // Track if dose was taken
};

MedicationSchedule schedules[NUM_CONTAINERS];
bool schedules_initialized = false;
time_t current_system_time = 0;
int current_day_of_week = 0; // 0=Sunday, 1=Monday, etc.

// ===== MEDICATION HISTORY TRACKING =====
#define MAX_HISTORY_ENTRIES 50
#define HISTORY_RETENTION_DAYS 30

enum DoseStatus {
    DOSE_ON_TIME,
    DOSE_LATE,
    DOSE_MISSED
};

struct MedicationHistoryEntry {
    time_t timestamp;
    time_t scheduled_time;
    int container_idx;
    char medicine_name[50];
    int quantity;
    DoseStatus status;
    bool is_valid;
};

// Use dynamic allocation for PSRAM
MedicationHistoryEntry *medication_history = nullptr;
int history_count = 0;
lv_obj_t* history_screen = NULL;
lv_obj_t* history_list = NULL;
lv_obj_t* history_stats_container = NULL;

// ===== SIMPLIFIED SENIOR-FRIENDLY ANIMATION SYSTEM =====
struct SeniorAnimationSettings {
    bool enable_animations = true;  // Can be disabled if issues persist
    int animation_speed = 600;      // Safe speed for seniors
};

SeniorAnimationSettings senior_settings;

// ===== Toast Message System =====
enum ToastType {
    TOAST_ERROR,
    TOAST_SUCCESS,
    TOAST_WARNING,
    TOAST_INFO
};

void saveConfiguration();
void loadConfiguration();
void clearAllSettings();
void show_settings_dialog();

void show_toast(const char* message, ToastType type);
void hide_toast(lv_timer_t* timer);
void shake_animation(lv_obj_t* obj);

// ===== Configuration Validation Forward Declarations =====
void clear_validation_errors();
void add_validation_error(const char* message, int container_idx, bool is_warning);
bool check_time_overlap(int container1, int container2);
bool validate_repeat_interval(int container_idx);
bool validate_daily_dose_count(int container_idx);
bool validate_high_quantity(int container_idx);
bool validate_same_medicine_multiple_containers();
bool validate_scheduling_conflicts();
bool validate_all_configurations();
void show_validation_errors_dialog();

// ===== SIMPLIFIED SENIOR-FRIENDLY ANIMATION FUNCTIONS =====
void senior_simple_button_feedback(lv_obj_t* btn);
void senior_safe_load_screen(lv_obj_t* target_screen, const char* loading_msg = "Loading...");
void setup_senior_friendly_animations();

// ===== Loading Indicator System =====
void show_loading(const char* message = "Loading...");
void hide_loading(lv_timer_t* timer);

// ===== NEW: Medication Schedule Functions =====
void initialize_medication_schedules();
void calculate_next_dose_times();
void create_schedule_screen();
void load_schedule_screen();
void update_schedule_display();
void update_countdown_timer(lv_timer_t* timer);
time_t calculate_next_dose_time(int container_idx);
const char* format_time_remaining(time_t seconds);
const char* format_time_24_to_12(int hour, int minute, bool is_am);
void update_current_time_display();
void mark_medication_taken(int container_idx);
void reset_daily_schedules();

// ===== MEDICATION HISTORY FUNCTIONS =====
void add_medication_history(int container_idx, DoseStatus status);
void save_medication_history();
void load_medication_history();
void clear_old_history();
void create_history_screen();
void load_history_screen();

void create_sms_number_screen();
void load_sms_number_screen();
void loadSMSConfiguration();

void calculate_compliance_stats(int* total, int* on_time, int* late, int* missed);
const char* format_history_timestamp(time_t timestamp);
const char* get_status_text(DoseStatus status);
uint32_t get_status_color(DoseStatus status);
const char* get_status_icon(DoseStatus status);

// Forward declarations (keep all your existing ones)
void create_start_time_screen(int container_num);
void load_start_time_screen(int container_num);
void list_event_handler(lv_event_t* e);
void filter_medicines(const char* search_text);
void add_custom_medicine_handler(lv_event_t* e);
void emergency_memory_cleanup();  // ← ADD THIS LINE
void enhanced_memory_cleanup();  
void create_medicine_selector(int container_num);
void load_medicine_screen(int container_num);
void check_start_time_button_state();
void check_repeat_time_button_state();
void create_time_picker_screen(int container_num);
void load_time_picker_screen(int container_num);
void create_another_container_screen();
void load_another_container_screen();
void create_summary_screen();
void load_summary_screen();
void update_pill_container_buttons();
void show_confirmation_dialog();
void get_selected_days_string(int container_idx, char* buffer, size_t buffer_size);
void show_back_confirmation(lv_obj_t* destination_screen);

// ===== NEW: Medication Schedule Functions =====
void initialize_medication_schedules();
void calculate_next_dose_times();
void create_schedule_screen();
void load_schedule_screen();
void update_schedule_display();
void update_countdown_timer(lv_timer_t* timer);
time_t calculate_next_dose_time(int container_idx);
const char* format_time_remaining(time_t seconds);
const char* format_time_24_to_12(int hour, int minute, bool is_am);
void update_current_time_display();
void mark_medication_taken(int container_idx);
void reset_daily_schedules();

void get_medicine_name(int index, char* buffer, size_t bufsize);

// Implement the getter and setter functions
extern "C" {
    const char* get_var_quantity() {
        snprintf(quantity_text_buffer, sizeof(quantity_text_buffer), 
                 "%d", pill_quantities[current_quantity_container]);
        return quantity_text_buffer;
    }
    
    void set_var_quantity(int32_t value) {
        pill_quantities[current_quantity_container] = value;
        if (pill_quantities[current_quantity_container] < 1) {
            pill_quantities[current_quantity_container] = 1;
        }
        Serial.printf("Quantity set to: %d for container %d\n", 
                      value, current_quantity_container);
    }
}

// ===== SIMPLIFIED SENIOR-FRIENDLY ANIMATION IMPLEMENTATION =====

void senior_simple_button_feedback(lv_obj_t* btn) {
    if(!senior_settings.enable_animations) return;
    
    lv_obj_add_event_cb(btn, [](lv_event_t* e) {
        lv_event_code_t code = lv_event_get_code(e);
        lv_obj_t* target = lv_event_get_target_obj(e);
        
        if(code == LV_EVENT_PRESSED) {
            // Simple opacity change for pressed state
            lv_obj_set_style_opa(target, LV_OPA_70, 0);
            
        } else if(code == LV_EVENT_RELEASED) {
            // Return to normal opacity
            lv_obj_set_style_opa(target, LV_OPA_COVER, 0);
        }
    }, LV_EVENT_ALL, NULL);
}

void senior_safe_load_screen(lv_obj_t* target_screen, const char* loading_msg) {
    // Simple direct screen load - safest approach
    if(senior_settings.enable_animations) {
        // Show loading briefly for feedback
        show_loading(loading_msg);
        
        if(loading_timer != NULL) {
            lv_timer_del(loading_timer);
            loading_timer = NULL;
        }
        
        loading_timer = lv_timer_create([](lv_timer_t* timer) {
            lv_obj_t* target = (lv_obj_t*)timer->user_data;
            hide_loading(NULL);
            lv_scr_load(target);
        }, 300, target_screen);
        
        lv_timer_set_repeat_count(loading_timer, 1);
    } else {
        // No animations - direct load
        lv_scr_load(target_screen);
    }
}

void setup_senior_friendly_animations() {
    // Apply simple button feedback to main navigation buttons
    senior_simple_button_feedback(objects.start_up_btn);
    senior_simple_button_feedback(objects.back_btn);
    senior_simple_button_feedback(objects.device_btn);
    senior_simple_button_feedback(objects.no_btn);
    senior_simple_button_feedback(objects.back_btn_1);
    senior_simple_button_feedback(objects.back_btn_2);
    senior_simple_button_feedback(objects.back_btn_13);
    senior_simple_button_feedback(objects.back_btn_14);
    
    // Apply to pill container buttons
    senior_simple_button_feedback(objects.pill_btn_1);
    senior_simple_button_feedback(objects.pill_btn_2);
    senior_simple_button_feedback(objects.pill_btn_3);
    senior_simple_button_feedback(objects.pill_btn_4);
    senior_simple_button_feedback(objects.pill_btn_5);
    
    // Apply to action buttons
    senior_simple_button_feedback(objects.next_btn);
    senior_simple_button_feedback(objects.next_btn_1);
    senior_simple_button_feedback(objects.plus_button);
    senior_simple_button_feedback(objects.minus_button);
    
    // Apply to day selection buttons
    senior_simple_button_feedback(objects.monday_btn);
    senior_simple_button_feedback(objects.tuesday_btn);
    senior_simple_button_feedback(objects.wednesday_btn);
    senior_simple_button_feedback(objects.thursday_btn);
    senior_simple_button_feedback(objects.friday_btn);
    senior_simple_button_feedback(objects.saturday_btn);
    senior_simple_button_feedback(objects.sunday_btn);
}

// ===== TOAST MESSAGE IMPLEMENTATION =====

void hide_toast(lv_timer_t* timer) {
    if(toast_container != NULL) {
        lv_obj_del(toast_container);
        toast_container = NULL;
    }
    
    if(toast_timer != NULL) {
        lv_timer_del(toast_timer);
        toast_timer = NULL;
    }
}

void show_toast(const char* message, ToastType type) {
    // Remove existing toast
    if(toast_container != NULL) {
        lv_obj_del(toast_container);
        toast_container = NULL;
    }
    if(toast_timer != NULL) {
        lv_timer_del(toast_timer);
        toast_timer = NULL;
    }
    
    // Create toast container
    toast_container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(toast_container, 600, 90);  // Increased height for better readability
    lv_obj_align(toast_container, LV_ALIGN_BOTTOM_MID, 0, -30);  // Better positioning
    lv_obj_clear_flag(toast_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(toast_container, 12, 0);
    lv_obj_set_style_border_width(toast_container, 3, 0);  // Thicker border
    lv_obj_set_style_shadow_width(toast_container, 20, 0);
    lv_obj_set_style_shadow_opa(toast_container, LV_OPA_30, 0);
    lv_obj_set_style_pad_all(toast_container, 15, 0);  // Better padding
    
    // Set color based on type
    uint32_t bg_color, border_color, text_color;
    const char* icon;
    
    switch(type) {
        case TOAST_ERROR:
            bg_color = 0xFFEBEE;
            border_color = 0xE74C3C;
            text_color = 0xC62828;
            icon = LV_SYMBOL_WARNING;
            break;
        case TOAST_SUCCESS:
            bg_color = 0xE8F5E9;
            border_color = 0x27AE60;
            text_color = 0x2E7D32;
            icon = LV_SYMBOL_OK;
            break;
        case TOAST_WARNING:
            bg_color = 0xFFF9C4;
            border_color = 0xFF9800;
            text_color = 0xF57C00;
            icon = LV_SYMBOL_WARNING;
            break;
        case TOAST_INFO:
            bg_color = 0xE3F2FD;
            border_color = 0x3498DB;
            text_color = 0x1976D2;
            icon = LV_SYMBOL_LIST;
            break;
    }
    
    lv_obj_set_style_bg_color(toast_container, lv_color_hex(bg_color), 0);
    lv_obj_set_style_border_color(toast_container, lv_color_hex(border_color), 0);
    
    // ========== USE FLEX LAYOUT FOR PROPER CENTERING ==========
    lv_obj_set_flex_flow(toast_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(toast_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(toast_container, 0, 0);
    lv_obj_set_style_pad_column(toast_container, 15, 0);
    // ===========================================================
    
    // Icon - properly centered with flex
    lv_obj_t* icon_label = lv_label_create(toast_container);
    lv_label_set_text(icon_label, icon);
    lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(icon_label, lv_color_hex(text_color), 0);
    // Flex handles positioning automatically - no lv_obj_set_pos needed
    
    // Message - properly centered with flex
    lv_obj_t* msg_label = lv_label_create(toast_container);
    lv_label_set_text(msg_label, message);
    lv_obj_set_style_text_font(msg_label, &lv_font_montserrat_22, 0);  // Larger font
    lv_obj_set_style_text_color(msg_label, lv_color_hex(text_color), 0);
    lv_obj_set_width(msg_label, 500);
    lv_label_set_long_mode(msg_label, LV_LABEL_LONG_WRAP);
    // Flex handles positioning automatically - no lv_obj_set_pos needed
    
    // Auto-hide after 3 seconds
    toast_timer = lv_timer_create(hide_toast, 3000, NULL);
    lv_timer_set_repeat_count(toast_timer, 1);
}
// ===== SHAKE ANIMATION FOR VALIDATION =====

void shake_animation(lv_obj_t* obj) {
    if(obj == NULL || !senior_settings.enable_animations) return;
    
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, obj);
    
    static int16_t original_x;
    original_x = lv_obj_get_x(obj);
    
    lv_anim_set_exec_cb(&anim, [](void* var, int32_t value) {
        lv_obj_set_x((lv_obj_t*)var, original_x + value);
    });
    
    lv_anim_set_values(&anim, 0, 10);
    lv_anim_set_time(&anim, 50);
    lv_anim_set_playback_time(&anim, 50);
    lv_anim_set_repeat_count(&anim, 2);
    lv_anim_start(&anim);
}

// ===== LOADING INDICATOR IMPLEMENTATION =====

void hide_loading(lv_timer_t* timer) {
    if(loading_overlay != NULL) {
        lv_obj_del(loading_overlay);
        loading_overlay = NULL;
        loading_spinner = NULL;
    }
    
    if(loading_timer != NULL) {
        lv_timer_del(loading_timer);
        loading_timer = NULL;
    }
}

void show_loading(const char* message) {
    // Remove existing loading indicator
    if(loading_overlay != NULL) {
        lv_obj_del(loading_overlay);
        loading_overlay = NULL;
    }
    
    // Create semi-transparent overlay
    loading_overlay = lv_obj_create(lv_scr_act());
    lv_obj_set_size(loading_overlay, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_pos(loading_overlay, 0, 0);
    lv_obj_set_style_bg_color(loading_overlay, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(loading_overlay, LV_OPA_40, 0);
    lv_obj_clear_flag(loading_overlay, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create loading box
    lv_obj_t* loading_box = lv_obj_create(loading_overlay);
    lv_obj_set_size(loading_box, 300, 200);
    lv_obj_center(loading_box);
    lv_obj_set_style_bg_color(loading_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(loading_box, 3, 0);
    lv_obj_set_style_border_color(loading_box, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(loading_box, 15, 0);
    lv_obj_clear_flag(loading_box, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create spinner
    loading_spinner = lv_spinner_create(loading_box);
    lv_obj_set_size(loading_spinner, 80, 80);
    lv_obj_align(loading_spinner, LV_ALIGN_CENTER, 0, -20);
    lv_obj_set_style_arc_color(loading_spinner, lv_color_hex(0x3498DB), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(loading_spinner, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(loading_spinner, lv_color_hex(0xE0E0E0), LV_PART_MAIN);
    lv_obj_set_style_arc_width(loading_spinner, 8, LV_PART_MAIN);
    
    // Loading message
    lv_obj_t* loading_label = lv_label_create(loading_box);
    lv_label_set_text(loading_label, message);
    lv_obj_set_style_text_font(loading_label, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(loading_label, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(loading_label, LV_ALIGN_BOTTOM_MID, 0, -30);
}

// ===== VALIDATION FUNCTIONS =====

bool validate_medicine_selection() {
    if(strlen(selected_medicines[current_container]) == 0) {
        show_toast("Please select a medicine first", TOAST_ERROR);
        shake_animation(search_box);
        return false;
    }
    return true;
}

bool validate_quantity() {
    if(pill_quantities[current_container] < 1) {
        show_toast("Quantity must be at least 1 pill", TOAST_ERROR);
        shake_animation(objects.label_number);
        return false;
    }
    if(pill_quantities[current_container] > 10) {
        show_toast("Maximum quantity is 10 pills", TOAST_WARNING);
        return false;
    }
    return true;
}

bool validate_days_selection() {
    bool has_day = false;
    for(int i = 0; i < 7; i++) {
        if(selected_days[current_container][i]) {
            has_day = true;
            break;
        }
    }
    
    if(!has_day) {
        show_toast("Please select at least one day", TOAST_ERROR);
        return false;
    }
    return true;
}

bool validate_start_time() {
    int selected_hour = lv_roller_get_selected(start_hour_roller);
    int selected_minute = lv_roller_get_selected(start_minute_roller);
    
    if(selected_hour == 0 && selected_minute == 0) {
        show_toast("Start time cannot be 00:00", TOAST_ERROR);
        shake_animation(start_hour_roller);
        return false;
    }
    return true;
}

bool validate_repeat_time() {
    int selected_hour = lv_roller_get_selected(hour_roller);
    int selected_minute = lv_roller_get_selected(minute_roller);
    
    if(selected_hour == 0 && selected_minute == 0) {
        show_toast("Repeat time cannot be 00:00", TOAST_ERROR);
        shake_animation(hour_roller);
        return false;
    }
    return true;
}

// ===== NEW: MEDICATION SCHEDULE IMPLEMENTATION =====

void initialize_medication_schedules() {
    if (!schedules_initialized) {
        // Initialize system time (simulated - in real implementation, use RTC)
        current_system_time = 8 * 3600; // 8:00 AM in seconds since midnight
        current_day_of_week = 1; // Monday
        
        for (int i = 0; i < NUM_CONTAINERS; i++) {
            if (container_configured[i]) {
                schedules[i].container_idx = i;
                strncpy(schedules[i].medicine_name, selected_medicines[i], 49);
                schedules[i].medicine_name[49] = '\0';
                schedules[i].quantity = pill_quantities[i];
                
                // Convert 12-hour format to 24-hour for calculations
                int hour_24 = start_hours_12[i];
                if (start_ampm[i] == 1 && hour_24 != 12) { // PM and not 12
                    hour_24 += 12;
                } else if (start_ampm[i] == 0 && hour_24 == 12) { // AM and 12
                    hour_24 = 0;
                }
                
                schedules[i].hour_24 = hour_24;
                schedules[i].minute = start_minutes[i];
                schedules[i].is_am = (start_ampm[i] == 0);
                schedules[i].repeat_hours = selected_hours[i];
                schedules[i].repeat_minutes = selected_minutes[i];
                schedules[i].is_taken = false;
                
                // Copy days selection
                for (int d = 0; d < 7; d++) {
                    schedules[i].days[d] = selected_days[i][d];
                }
                
                // Calculate next dose time
                schedules[i].next_dose_time = calculate_next_dose_time(i);
                
                Serial.printf("Schedule initialized for Container %d: %s at %02d:%02d\n", 
                    i + 1, schedules[i].medicine_name, schedules[i].hour_24, schedules[i].minute);
            }
        }
        
        schedules_initialized = true;
        Serial.println("All medication schedules initialized successfully");
    }
}

time_t calculate_next_dose_time(int container_idx) {
    if (!container_configured[container_idx]) {
        return 0; // Not configured
    }
    
    MedicationSchedule& schedule = schedules[container_idx];
    
    // Calculate today's dose time in seconds since midnight
    time_t todays_dose_time = schedule.hour_24 * 3600 + schedule.minute * 60;
    
    // Check if today's dose is still upcoming and today is a scheduled day
    if (todays_dose_time >= current_system_time && schedule.days[current_day_of_week] && !schedule.is_taken) {
        return todays_dose_time;
    }
    
    // Find next scheduled day
    for (int day_offset = 1; day_offset <= 7; day_offset++) {
        int next_day = (current_day_of_week + day_offset) % 7;
        if (schedule.days[next_day]) {
            // Found next scheduled day
            time_t next_dose = (current_system_time - (current_system_time % 86400)) + 
                              (day_offset * 86400) + todays_dose_time;
            schedule.is_taken = false; // Reset taken status for new day
            return next_dose;
        }
    }
    
    return 0; // No scheduled doses found
}

void calculate_next_dose_times() {
    for (int i = 0; i < NUM_CONTAINERS; i++) {
        if (container_configured[i]) {
            schedules[i].next_dose_time = calculate_next_dose_time(i);
        }
    }
}

const char* format_time_remaining(time_t seconds) {
    static char buffer[32];
    
    if (seconds <= 0) {
        snprintf(buffer, sizeof(buffer), "NOW");
        return buffer;
    }
    
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;
    
    if (hours > 0) {
        snprintf(buffer, sizeof(buffer), "%dh %02dm", hours, minutes);
    } else if (minutes > 0) {
        snprintf(buffer, sizeof(buffer), "%d min", minutes);
    } else {
        snprintf(buffer, sizeof(buffer), "%d sec", secs);
    }
    
    return buffer;
}

const char* format_time_24_to_12(int hour, int minute, bool is_am) {
    static char buffer[16];
    int display_hour = hour % 12;
    if (display_hour == 0) display_hour = 12;
    
    snprintf(buffer, sizeof(buffer), "%d:%02d %s", 
             display_hour, minute, is_am ? "AM" : "PM");
    return buffer;
}

void update_current_time_display() {
    if (current_time_label == NULL) return;
    
    static char time_buffer[32];
    int current_hour = (current_system_time / 3600) % 24;
    int current_minute = (current_system_time % 3600) / 60;
    int current_second = current_system_time % 60;
    
    snprintf(time_buffer, sizeof(time_buffer), "Current Time: %d:%02d:%02d %s",
             (current_hour % 12 == 0) ? 12 : current_hour % 12,
             current_minute,
             current_second,
             (current_hour < 12) ? "AM" : "PM");
    
    lv_label_set_text(current_time_label, time_buffer);
}

void mark_medication_taken(int container_idx) {
    if (container_idx >= 0 && container_idx < NUM_CONTAINERS && container_configured[container_idx]) {
        // Determine if taken on time or late
        time_t time_diff = current_system_time - schedules[container_idx].next_dose_time;
        DoseStatus status;
        
        if(time_diff <= 900) { // Within 15 minutes = on time
            status = DOSE_ON_TIME;
        } else {
            status = DOSE_LATE;
        }
        
        // Add to history
        add_medication_history(container_idx, status);
        
        schedules[container_idx].is_taken = true;
        schedules[container_idx].next_dose_time = calculate_next_dose_time(container_idx);
        show_toast("Medication marked as taken!", TOAST_SUCCESS);
        Serial.printf("Container %d medication marked as taken (%s)\n", 
                     container_idx + 1,
                     status == DOSE_ON_TIME ? "on-time" : "late");
    }
}

void reset_daily_schedules() {
    // Check if day has changed (simplified - in real implementation, check actual date)
    static int last_day = -1;
    if (last_day != current_day_of_week) {
        for (int i = 0; i < NUM_CONTAINERS; i++) {
            if (container_configured[i]) {
                schedules[i].is_taken = false;
            }
        }
        last_day = current_day_of_week;
        Serial.println("Daily schedules reset for new day");
    }
}

// ===== MEDICATION HISTORY IMPLEMENTATION =====

void add_medication_history(int container_idx, DoseStatus status) {
    if(!container_configured[container_idx]) return;
    
    // Find an empty slot or replace oldest entry
    int insert_idx = -1;
    
    if(history_count < MAX_HISTORY_ENTRIES) {
        // Find first invalid slot
        for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
            if(!medication_history[i].is_valid) {
                insert_idx = i;
                break;
            }
        }
        if(insert_idx != -1) {
            history_count++;
        }
    }
    
    // If no empty slot, replace oldest entry
    if(insert_idx == -1) {
        time_t oldest_time = medication_history[0].timestamp;
        insert_idx = 0;
        
        for(int i = 1; i < MAX_HISTORY_ENTRIES; i++) {
            if(medication_history[i].is_valid && medication_history[i].timestamp < oldest_time) {
                oldest_time = medication_history[i].timestamp;
                insert_idx = i;
            }
        }
    }
    
    // Add the new entry
    medication_history[insert_idx].timestamp = current_system_time;
    medication_history[insert_idx].scheduled_time = schedules[container_idx].next_dose_time;
    medication_history[insert_idx].container_idx = container_idx;
    strncpy(medication_history[insert_idx].medicine_name, 
            schedules[container_idx].medicine_name, 49);
    medication_history[insert_idx].medicine_name[49] = '\0';
    medication_history[insert_idx].quantity = schedules[container_idx].quantity;
    medication_history[insert_idx].status = status;
    medication_history[insert_idx].is_valid = true;
    
    Serial.printf("✓ Added to history: %s (%s)\n", 
                  medication_history[insert_idx].medicine_name,
                  status == DOSE_ON_TIME ? "On-time" : 
                  status == DOSE_LATE ? "Late" : "Missed");
    
    save_medication_history();
}

void save_medication_history() {
    prefs.begin("medreminder", false);
    
    prefs.putInt("hist_count", history_count);
    
    int saved_count = 0;
    for(int i = 0; i < MAX_HISTORY_ENTRIES && saved_count < history_count; i++) {
        if(medication_history[i].is_valid) {
            String prefix = "h" + String(saved_count) + "_";
            
            prefs.putULong((prefix + "ts").c_str(), medication_history[i].timestamp);
            prefs.putULong((prefix + "sch").c_str(), medication_history[i].scheduled_time);
            prefs.putInt((prefix + "cid").c_str(), medication_history[i].container_idx);
            prefs.putString((prefix + "med").c_str(), medication_history[i].medicine_name);
            prefs.putInt((prefix + "qty").c_str(), medication_history[i].quantity);
            prefs.putInt((prefix + "sts").c_str(), (int)medication_history[i].status);
            
            saved_count++;
        }
    }
    
    prefs.end();
    Serial.printf("✓ Saved %d history entries\n", saved_count);
}

void load_medication_history() {
    prefs.begin("medreminder", true);
    
    history_count = prefs.getInt("hist_count", 0);
    
    if(history_count == 0) {
        prefs.end();
        Serial.println("No medication history found");
        return;
    }
    
    Serial.printf("Loading %d history entries...\n", history_count);
    
    // Clear existing history
    for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
        medication_history[i].is_valid = false;
    }
    
    // Load saved entries
    for(int i = 0; i < history_count && i < MAX_HISTORY_ENTRIES; i++) {
        String prefix = "h" + String(i) + "_";
        
        medication_history[i].timestamp = prefs.getULong((prefix + "ts").c_str(), 0);
        medication_history[i].scheduled_time = prefs.getULong((prefix + "sch").c_str(), 0);
        medication_history[i].container_idx = prefs.getInt((prefix + "cid").c_str(), 0);
        
        String med = prefs.getString((prefix + "med").c_str(), "");
        strncpy(medication_history[i].medicine_name, med.c_str(), 49);
        medication_history[i].medicine_name[49] = '\0';
        
        medication_history[i].quantity = prefs.getInt((prefix + "qty").c_str(), 0);
        medication_history[i].status = (DoseStatus)prefs.getInt((prefix + "sts").c_str(), 0);
        medication_history[i].is_valid = true;
    }
    
    prefs.end();
    Serial.printf("✓ Loaded %d history entries\n", history_count);
}

void clear_old_history() {
    time_t cutoff_time = current_system_time - (HISTORY_RETENTION_DAYS * 86400);
    int cleared = 0;
    
    for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
        if(medication_history[i].is_valid && 
           medication_history[i].timestamp < cutoff_time) {
            medication_history[i].is_valid = false;
            history_count--;
            cleared++;
        }
    }
    
    if(cleared > 0) {
        save_medication_history();
        Serial.printf("✓ Cleared %d old history entries\n", cleared);
    }
}

void calculate_compliance_stats(int* total, int* on_time, int* late, int* missed) {
    *total = 0;
    *on_time = 0;
    *late = 0;
    *missed = 0;
    
    time_t week_ago = current_system_time - (7 * 86400);
    
    for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
        if(medication_history[i].is_valid && 
           medication_history[i].timestamp >= week_ago) {
            (*total)++;
            
            switch(medication_history[i].status) {
                case DOSE_ON_TIME:
                    (*on_time)++;
                    break;
                case DOSE_LATE:
                    (*late)++;
                    break;
                case DOSE_MISSED:
                    (*missed)++;
                    break;
            }
        }
    }
}

const char* format_history_timestamp(time_t timestamp) {
    static char buffer[64];
    
    time_t diff = current_system_time - timestamp;
    int hour = (timestamp / 3600) % 24;
    int minute = (timestamp % 3600) / 60;
    
    if(diff < 86400) {
        snprintf(buffer, sizeof(buffer), "Today at %d:%02d %s",
                 (hour % 12 == 0) ? 12 : hour % 12,
                 minute,
                 (hour < 12) ? "AM" : "PM");
    } else if(diff < 172800) {
        snprintf(buffer, sizeof(buffer), "Yesterday at %d:%02d %s",
                 (hour % 12 == 0) ? 12 : hour % 12,
                 minute,
                 (hour < 12) ? "AM" : "PM");
    } else {
        int days = diff / 86400;
        snprintf(buffer, sizeof(buffer), "%d days ago at %d:%02d %s",
                 days,
                 (hour % 12 == 0) ? 12 : hour % 12,
                 minute,
                 (hour < 12) ? "AM" : "PM");
    }
    
    return buffer;
}

const char* get_status_text(DoseStatus status) {
    switch(status) {
        case DOSE_ON_TIME: return "Taken on time";
        case DOSE_LATE: return "Taken late";
        case DOSE_MISSED: return "Missed";
        default: return "Unknown";
    }
}

uint32_t get_status_color(DoseStatus status) {
    switch(status) {
        case DOSE_ON_TIME: return 0x27AE60;
        case DOSE_LATE: return 0xFF9800;
        case DOSE_MISSED: return 0xE74C3C;
        default: return 0x95A5A6;
    }
}

const char* get_status_icon(DoseStatus status) {
    switch(status) {
        case DOSE_ON_TIME: return LV_SYMBOL_OK;
        case DOSE_LATE: return LV_SYMBOL_WARNING;
        case DOSE_MISSED: return LV_SYMBOL_CLOSE;
        default: return LV_SYMBOL_DUMMY;
    }
}

void create_history_screen() {
    if(history_screen != NULL) {
        lv_obj_del(history_screen);
        history_screen = NULL;
    }
    
    history_screen = lv_obj_create(NULL);
    lv_obj_set_size(history_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(history_screen, lv_color_hex(0xFFF8DC), 0);
    lv_obj_set_style_pad_all(history_screen, 10, 0);
    
    // Back button
    lv_obj_t* back_btn = lv_btn_create(history_screen);
    lv_obj_set_size(back_btn, 140, 70);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0xFF6B35), 0);
    lv_obj_set_style_radius(back_btn, 15, 0);
    senior_simple_button_feedback(back_btn);

    lv_obj_add_event_cb(back_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("History back button pressed");
        
        // Delete history screen
        if(history_screen != NULL) {
            lv_obj_del(history_screen);
            history_screen = NULL;
        }
        
        // Go back to main screen
        lv_scr_load(objects.main);
        
        // Reopen settings dialog after a brief delay
        lv_timer_t* timer = lv_timer_create([](lv_timer_t* t) {
            show_settings_dialog();
            lv_timer_del(t);
        }, 200, NULL);
        lv_timer_set_repeat_count(timer, 1);
    }
}, LV_EVENT_CLICKED, NULL);

lv_obj_t* back_label = lv_label_create(back_btn);
lv_label_set_text(back_label, LV_SYMBOL_LEFT " Back");
lv_obj_set_style_text_font(back_label, &lv_font_montserrat_24, 0);
lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
lv_obj_center(back_label);
    
    // Title
    lv_obj_t* title = lv_label_create(history_screen);
    lv_label_set_text(title, LV_SYMBOL_LIST " MEDICATION HISTORY");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);
    
    // Statistics container
    history_stats_container = lv_obj_create(history_screen);
    lv_obj_set_size(history_stats_container, 750, 140);
    lv_obj_align(history_stats_container, LV_ALIGN_TOP_MID, 0, 110);
    lv_obj_set_style_bg_color(history_stats_container, lv_color_hex(0xE8F5E9), 0);
    lv_obj_set_style_border_width(history_stats_container, 3, 0);
    lv_obj_set_style_border_color(history_stats_container, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(history_stats_container, 15, 0);
    lv_obj_clear_flag(history_stats_container, LV_OBJ_FLAG_SCROLLABLE);
    
    // Calculate stats
    int total, on_time, late, missed;
    calculate_compliance_stats(&total, &on_time, &late, &missed);
    
    int compliance = (total > 0) ? (on_time * 100 / total) : 0;
    
    lv_obj_t* stats_title = lv_label_create(history_stats_container);
    lv_label_set_text(stats_title, "7-Day Compliance");
    lv_obj_set_style_text_font(stats_title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(stats_title, lv_color_hex(0x2C3E50), 0);
    lv_obj_set_pos(stats_title, 20, 15);
    
    lv_obj_t* compliance_label = lv_label_create(history_stats_container);
    char compliance_text[100];
    snprintf(compliance_text, sizeof(compliance_text), "%d%%", compliance);
    lv_label_set_text(compliance_label, compliance_text);
    lv_obj_set_style_text_font(compliance_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(compliance_label, 
                                 lv_color_hex(compliance >= 80 ? 0x27AE60 : 
                                             compliance >= 60 ? 0xFF9800 : 0xE74C3C), 0);
    lv_obj_set_pos(compliance_label, 620, 25);
    
    lv_obj_t* details_label = lv_label_create(history_stats_container);
    char details_text[150];
    snprintf(details_text, sizeof(details_text), 
             "Total: %d  |  " LV_SYMBOL_OK " %d  |  " LV_SYMBOL_WARNING " %d  |  " LV_SYMBOL_CLOSE " %d",
             total, on_time, late, missed);
    lv_label_set_text(details_label, details_text);
    lv_obj_set_style_text_font(details_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(details_label, lv_color_hex(0x666666), 0);
    lv_obj_set_pos(details_label, 20, 90);
    
    // History list
    history_list = lv_obj_create(history_screen);
    lv_obj_set_size(history_list, 750, 340);
    lv_obj_align(history_list, LV_ALIGN_TOP_MID, 0, 270);
    lv_obj_set_style_bg_color(history_list, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(history_list, 3, 0);
    lv_obj_set_style_border_color(history_list, lv_color_hex(0xBDC3C7), 0);
    lv_obj_set_style_radius(history_list, 15, 0);
    lv_obj_set_flex_flow(history_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(history_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(history_list, 15, 0);
    lv_obj_set_style_pad_row(history_list, 10, 0);
    
    // Populate history list
    int displayed = 0;
    
    struct SortedEntry {
        int index;
        time_t timestamp;
    };
    SortedEntry sorted[MAX_HISTORY_ENTRIES];
    int valid_count = 0;
    
    for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
        if(medication_history[i].is_valid) {
            sorted[valid_count].index = i;
            sorted[valid_count].timestamp = medication_history[i].timestamp;
            valid_count++;
        }
    }
    
    for(int i = 0; i < valid_count - 1; i++) {
        for(int j = 0; j < valid_count - i - 1; j++) {
            if(sorted[j].timestamp < sorted[j + 1].timestamp) {
                SortedEntry temp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = temp;
            }
        }
    }
    
    for(int s = 0; s < valid_count && displayed < 15; s++) {
        int i = sorted[s].index;
        
        lv_obj_t* entry_card = lv_obj_create(history_list);
        lv_obj_set_size(entry_card, 710, 100);
        lv_obj_set_style_bg_color(entry_card, lv_color_hex(0xFFFBF0), 0);
        lv_obj_set_style_border_width(entry_card, 2, 0);
        lv_obj_set_style_border_color(entry_card, 
                                      lv_color_hex(get_status_color(medication_history[i].status)), 0);
        lv_obj_set_style_radius(entry_card, 10, 0);
        lv_obj_clear_flag(entry_card, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t* status_icon = lv_label_create(entry_card);
        lv_label_set_text(status_icon, get_status_icon(medication_history[i].status));
        lv_obj_set_style_text_font(status_icon, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_color(status_icon, 
                                    lv_color_hex(get_status_color(medication_history[i].status)), 0);
        lv_obj_set_pos(status_icon, 15, 30);
        
        lv_obj_t* med_label = lv_label_create(entry_card);
        char med_text[100];
        snprintf(med_text, sizeof(med_text), "%s - %d pill%s",
                medication_history[i].medicine_name,
                medication_history[i].quantity,
                medication_history[i].quantity > 1 ? "s" : "");
        lv_label_set_text(med_label, med_text);
        lv_obj_set_style_text_font(med_label, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(med_label, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_pos(med_label, 65, 12);
        
        lv_obj_t* status_label = lv_label_create(entry_card);
        lv_label_set_text(status_label, get_status_text(medication_history[i].status));
        lv_obj_set_style_text_font(status_label, &lv_font_montserrat_18, 0);
        lv_obj_set_style_text_color(status_label, 
                                    lv_color_hex(get_status_color(medication_history[i].status)), 0);
        lv_obj_set_pos(status_label, 65, 42);
        
        lv_obj_t* time_label = lv_label_create(entry_card);
        lv_label_set_text(time_label, format_history_timestamp(medication_history[i].timestamp));
        lv_obj_set_style_text_font(time_label, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(time_label, lv_color_hex(0x888888), 0);
        lv_obj_set_pos(time_label, 65, 68);
        
        displayed++;
    }
    
    if(displayed == 0) {
        lv_obj_t* no_history_label = lv_label_create(history_list);
        lv_label_set_text(no_history_label, "No medication history yet\n\nStart taking medications to see\nyour history here");
        lv_obj_set_style_text_font(no_history_label, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_align(no_history_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(no_history_label, lv_color_hex(0x999999), 0);
        lv_obj_center(no_history_label);
    }
    
    // Clear history button
    lv_obj_t* clear_btn = lv_btn_create(history_screen);
    lv_obj_set_size(clear_btn, 250, 65);
    lv_obj_align(clear_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(clear_btn, lv_color_hex(0xE74C3C), 0);
    lv_obj_set_style_radius(clear_btn, 15, 0);
    senior_simple_button_feedback(clear_btn);
    
    lv_obj_add_event_cb(clear_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            active_dialog = lv_obj_create(lv_scr_act());
            lv_obj_set_size(active_dialog, LV_HOR_RES, LV_VER_RES);
            lv_obj_set_pos(active_dialog, 0, 0);
            lv_obj_set_style_bg_color(active_dialog, lv_color_hex(0x000000), 0);
            lv_obj_set_style_bg_opa(active_dialog, LV_OPA_60, 0);
            
            lv_obj_t* confirm_box = lv_obj_create(active_dialog);
            lv_obj_set_size(confirm_box, 600, 300);
            lv_obj_center(confirm_box);
            lv_obj_set_style_bg_color(confirm_box, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_width(confirm_box, 4, 0);
            lv_obj_set_style_border_color(confirm_box, lv_color_hex(0xE74C3C), 0);
            lv_obj_set_style_radius(confirm_box, 20, 0);
            lv_obj_clear_flag(confirm_box, LV_OBJ_FLAG_SCROLLABLE);
            
            lv_obj_t* warn = lv_label_create(confirm_box);
            lv_label_set_text(warn, LV_SYMBOL_WARNING " Clear History?");
            lv_obj_set_style_text_font(warn, &lv_font_montserrat_28, 0);
            lv_obj_set_style_text_color(warn, lv_color_hex(0xE74C3C), 0);
            lv_obj_align(warn, LV_ALIGN_TOP_MID, 0, 25);
            
            lv_obj_t* msg = lv_label_create(confirm_box);
            lv_label_set_text(msg, "Delete all medication history?\nThis cannot be undone.");
            lv_obj_set_style_text_font(msg, &lv_font_montserrat_22, 0);
            lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_set_style_text_color(msg, lv_color_hex(0x2C3E50), 0);
            lv_obj_align(msg, LV_ALIGN_CENTER, 0, -10);
            lv_obj_set_width(msg, 550);
            
            lv_obj_t* del_btn = lv_btn_create(confirm_box);
            lv_obj_set_size(del_btn, 200, 70);
            lv_obj_align(del_btn, LV_ALIGN_BOTTOM_LEFT, 50, -20);
            lv_obj_set_style_bg_color(del_btn, lv_color_hex(0xE74C3C), 0);
            lv_obj_set_style_radius(del_btn, 15, 0);
            
            lv_obj_add_event_cb(del_btn, [](lv_event_t* e) {
                if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                    for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
                        medication_history[i].is_valid = false;
                    }
                    history_count = 0;
                    
                    save_medication_history();
                    
                    if(active_dialog != NULL) {
                        lv_obj_del(active_dialog);
                        active_dialog = NULL;
                    }
                    
                    create_history_screen();
                    lv_scr_load(history_screen);
                    
                    show_toast("History cleared", TOAST_SUCCESS);
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t* del_lbl = lv_label_create(del_btn);
            lv_label_set_text(del_lbl, "Clear");
            lv_obj_set_style_text_font(del_lbl, &lv_font_montserrat_24, 0);
            lv_obj_set_style_text_color(del_lbl, lv_color_hex(0xFFFFFF), 0);
            lv_obj_center(del_lbl);
            
            lv_obj_t* cancel_btn = lv_btn_create(confirm_box);
            lv_obj_set_size(cancel_btn, 200, 70);
            lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_RIGHT, -50, -20);
            lv_obj_set_style_bg_color(cancel_btn, lv_color_hex(0x95A5A6), 0);
            lv_obj_set_style_radius(cancel_btn, 15, 0);
            
            lv_obj_add_event_cb(cancel_btn, [](lv_event_t* e) {
                if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                    if(active_dialog != NULL) {
                        lv_obj_del(active_dialog);
                        active_dialog = NULL;
                    }
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t* cancel_lbl = lv_label_create(cancel_btn);
            lv_label_set_text(cancel_lbl, "Cancel");
            lv_obj_set_style_text_font(cancel_lbl, &lv_font_montserrat_24, 0);
            lv_obj_set_style_text_color(cancel_lbl, lv_color_hex(0xFFFFFF), 0);
            lv_obj_center(cancel_lbl);
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, LV_SYMBOL_TRASH " Clear History");
    lv_obj_set_style_text_font(clear_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(clear_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(clear_label);
}

void load_history_screen() {
    create_history_screen();
    lv_scr_load(history_screen);
}



// ===== SMS NUMBER ENTRY SCREEN =====
void create_sms_number_screen() {
    if(sms_number_screen != NULL) {
        lv_obj_del(sms_number_screen);
        sms_number_screen = NULL;
    }
    
    sms_number_screen = lv_obj_create(NULL);
    lv_obj_set_size(sms_number_screen, 800, 480);
    lv_obj_set_style_bg_color(sms_number_screen, lv_color_hex(0xFFF8DC), 0);
    lv_obj_clear_flag(sms_number_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // ===== BACK BUTTON - TOP LEFT =====
    lv_obj_t* back_btn_sms = lv_btn_create(sms_number_screen);
    lv_obj_set_size(back_btn_sms, 120, 60);
    lv_obj_set_pos(back_btn_sms, 15, 15);
    lv_obj_set_style_bg_color(back_btn_sms, lv_color_hex(0xFF6B35), 0);
    lv_obj_set_style_radius(back_btn_sms, 12, 0);
    senior_simple_button_feedback(back_btn_sms);
    
    lv_obj_add_event_cb(back_btn_sms, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("SMS number entry back button pressed");
            show_back_confirmation(objects.sms_page);
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* back_label = lv_label_create(back_btn_sms);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT " Back");
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);
    
    // ===== TITLE - TOP CENTER =====
    lv_obj_t* title = lv_label_create(sms_number_screen);
    lv_label_set_text(title, LV_SYMBOL_CALL " SMS Reminder Setup");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);  // ✅ Just use align - simpler!
    
    // ===== INSTRUCTION TEXT =====
    lv_obj_t* instruction = lv_label_create(sms_number_screen);
    lv_label_set_text(instruction, "Enter your phone number to receive\nmedication reminders via SMS");
    lv_obj_set_style_text_font(instruction, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(instruction, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(instruction, lv_color_hex(0x666666), 0);
    lv_obj_align(instruction, LV_ALIGN_TOP_MID, 0, 75);
    lv_obj_set_width(instruction, 700);
    
    // ===== PHONE INPUT CONTAINER =====
    lv_obj_t* input_container = lv_obj_create(sms_number_screen);
    lv_obj_set_size(input_container, 600, 130);
    lv_obj_align(input_container, LV_ALIGN_TOP_MID, 0, 140);
    lv_obj_set_style_bg_color(input_container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(input_container, 3, 0);
    lv_obj_set_style_border_color(input_container, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(input_container, 12, 0);
    lv_obj_clear_flag(input_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(input_container, 15, 0);
    
    // Label for phone input
    lv_obj_t* phone_label = lv_label_create(input_container);
    lv_label_set_text(phone_label, "Phone Number:");
    lv_obj_set_style_text_font(phone_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(phone_label, lv_color_hex(0x2C3E50), 0);
    lv_obj_set_pos(phone_label, 15, 10);
    
    // Phone number input
    phone_input = lv_textarea_create(input_container);
    lv_obj_set_size(phone_input, 560, 60);
    lv_obj_set_pos(phone_input, 15, 50);
    lv_textarea_set_one_line(phone_input, true);
    lv_textarea_set_placeholder_text(phone_input, "09171234567");
    lv_obj_set_style_text_font(phone_input, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_align(phone_input, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_border_width(phone_input, 2, 0);
    lv_obj_set_style_border_color(phone_input, lv_color_hex(0xBDC3C7), 0);
    lv_obj_set_style_radius(phone_input, 8, 0);
    lv_obj_set_style_pad_all(phone_input, 10, 0);
    lv_textarea_set_accepted_chars(phone_input, "0123456789");
    lv_textarea_set_max_length(phone_input, 11);
    
    // ===== EVENT HANDLER - SIMPLIFIED (NO AUTO-FORMATTING) =====
    lv_obj_add_event_cb(phone_input, [](lv_event_t* e) {
        lv_event_code_t code = lv_event_get_code(e);
        
        if(code == LV_EVENT_FOCUSED) {
            if(phone_keyboard == NULL) {
                phone_keyboard = lv_keyboard_create(sms_number_screen);
                lv_obj_set_size(phone_keyboard, 800, 200);
                lv_obj_align(phone_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
                lv_keyboard_set_textarea(phone_keyboard, phone_input);
                lv_keyboard_set_mode(phone_keyboard, LV_KEYBOARD_MODE_NUMBER);
            }
            lv_obj_clear_flag(phone_keyboard, LV_OBJ_FLAG_HIDDEN);
            
            lv_obj_set_style_border_color(phone_input, lv_color_hex(0x3498DB), 0);
            lv_obj_set_style_border_width(phone_input, 3, 0);
            
        } else if(code == LV_EVENT_DEFOCUSED) {
            if(phone_keyboard != NULL) {
                lv_obj_add_flag(phone_keyboard, LV_OBJ_FLAG_HIDDEN);
            }
            
            lv_obj_set_style_border_color(phone_input, lv_color_hex(0xBDC3C7), 0);
            lv_obj_set_style_border_width(phone_input, 2, 0);
            
        } else if(code == LV_EVENT_VALUE_CHANGED) {
            const char* text = lv_textarea_get_text(phone_input);
            
            // Count digits only
            int digit_count = 0;
            for(int i = 0; text[i] != '\0'; i++) {
                if(isdigit(text[i])) {
                    digit_count++;
                }
            }
            
            // Check if starts with 09
            bool starts_with_09 = false;
            int first_digit = -1, second_digit = -1;
            for(int i = 0; text[i] != '\0'; i++) {
                if(isdigit(text[i])) {
                    if(first_digit == -1) {
                        first_digit = text[i] - '0';
                    } else if(second_digit == -1) {
                        second_digit = text[i] - '0';
                        break;
                    }
                }
            }
            starts_with_09 = (first_digit == 0 && second_digit == 9);
            
            bool is_valid = (digit_count == 11 && starts_with_09);
            
            if(is_valid) {
                lv_obj_clear_state(save_phone_btn, LV_STATE_DISABLED);
                lv_obj_set_style_bg_color(save_phone_btn, lv_color_hex(0x27AE60), 0);
            } else {
                lv_obj_add_state(save_phone_btn, LV_STATE_DISABLED);
                lv_obj_set_style_bg_color(save_phone_btn, lv_color_hex(0xBDC3C7), 0);
            }
        }
    }, LV_EVENT_ALL, NULL);
    
    // ===== FORMAT HINT - BELOW INPUT CONTAINER =====
    lv_obj_t* format_hint_container = lv_obj_create(sms_number_screen);
    lv_obj_set_size(format_hint_container, 600, 45);
    lv_obj_align(format_hint_container, LV_ALIGN_TOP_MID, 0, 285);
    lv_obj_set_style_bg_color(format_hint_container, lv_color_hex(0xE3F2FD), 0);
    lv_obj_set_style_border_width(format_hint_container, 2, 0);
    lv_obj_set_style_border_color(format_hint_container, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(format_hint_container, 8, 0);
    lv_obj_clear_flag(format_hint_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(format_hint_container, 5, 0);

    lv_obj_t* format_hint = lv_label_create(format_hint_container);
    lv_label_set_text(format_hint, "💡 Type 11 digits (e.g., 09171234567)");
    lv_obj_set_style_text_font(format_hint, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(format_hint, lv_color_hex(0x1976D2), 0);
    lv_obj_set_style_text_align(format_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(format_hint);
    
    // ===== SAVE BUTTON - POSITIONED BELOW FORMAT HINT =====
    save_phone_btn = lv_btn_create(sms_number_screen);
    lv_obj_set_size(save_phone_btn, 280, 65);
    lv_obj_align(save_phone_btn, LV_ALIGN_TOP_MID, 0, 350); // ✅ Changed from fixed Y=215 to Y=350
    lv_obj_set_style_bg_color(save_phone_btn, lv_color_hex(0xBDC3C7), 0);
    lv_obj_set_style_radius(save_phone_btn, 12, 0);
    lv_obj_add_state(save_phone_btn, LV_STATE_DISABLED);
    senior_simple_button_feedback(save_phone_btn);

    lv_obj_add_event_cb(save_phone_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            const char* text = lv_textarea_get_text(phone_input);
            
            // Extract digits only
            static char digits_only[12];
            int digit_count = 0;
            for(int i = 0; text[i] != '\0'; i++) {
                if(isdigit(text[i])) {
                    digits_only[digit_count++] = text[i];
                }
            }
            digits_only[digit_count] = '\0';
            
            // Validate
            if(digit_count != 11) {
                show_toast("Please enter exactly 11 digits", TOAST_ERROR);
                shake_animation(phone_input);
                return;
            }
            
            if(digits_only[0] != '0' || digits_only[1] != '9') {
                show_toast("Number must start with 09", TOAST_ERROR);
                shake_animation(phone_input);
                return;
            }
            
            // Save phone number
            saved_phone_number = String(digits_only);
            
            prefs.begin("medreminder", false);
            prefs.putString("sms_phone", saved_phone_number);
            prefs.putBool("sms_enabled", true);
            prefs.end();
            
            Serial.printf("✓ SMS phone number saved: %s\n", saved_phone_number.c_str());
            
            show_toast("Phone number saved successfully!", TOAST_SUCCESS);
            
            // Clean up keyboard
            if(phone_keyboard != NULL) {
                lv_obj_del(phone_keyboard);
                phone_keyboard = NULL;
            }
            
            // Navigate to pill containers
            lv_timer_t* timer = lv_timer_create([](lv_timer_t* t) {
                senior_safe_load_screen(objects.pill_containers, "Loading containers...");
                lv_timer_del(t);
            }, 800, NULL);
            lv_timer_set_repeat_count(timer, 1);
        }
    }, LV_EVENT_CLICKED, NULL);

    lv_obj_t* save_label = lv_label_create(save_phone_btn);
    lv_label_set_text(save_label, LV_SYMBOL_OK " Save & Continue");
    lv_obj_set_style_text_font(save_label, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(save_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(save_label);

    // ===== AUTO-FILL IF PHONE NUMBER EXISTS =====
    prefs.begin("medreminder", true);
    String existing_phone = prefs.getString("sms_phone", "");
    prefs.end();
    
    if(existing_phone.length() == 11) {
        lv_textarea_set_text(phone_input, existing_phone.c_str());
        
        // Enable button if valid
        lv_obj_clear_state(save_phone_btn, LV_STATE_DISABLED);
        lv_obj_set_style_bg_color(save_phone_btn, lv_color_hex(0x27AE60), 0);
        
        Serial.printf("✓ Pre-filled SMS number: %s\n", existing_phone.c_str());
    }

}

void load_sms_number_screen() {
    create_sms_number_screen();
    lv_scr_load(sms_number_screen);
}

// Function to load saved phone number
void loadSMSConfiguration() {
    prefs.begin("medreminder", true);
    
    bool sms_enabled = prefs.getBool("sms_enabled", false);
    if(sms_enabled) {
        saved_phone_number = prefs.getString("sms_phone", "");
        Serial.printf("✓ Loaded SMS phone: %s\n", saved_phone_number.c_str());
    }
    
    prefs.end();
}

void update_countdown_timer(lv_timer_t* timer) {
    // Update system time (increment by 1 second for simulation)
    current_system_time += 1;
    
    // Reset schedules at midnight (simplified)
    if (current_system_time >= 86400) {
        current_system_time = 0;
        current_day_of_week = (current_day_of_week + 1) % 7;
        reset_daily_schedules();
    }

    // ===== CHECK FOR MISSED DOSES =====
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        if(container_configured[i] && !schedules[i].is_taken) {
            time_t time_past = current_system_time - schedules[i].next_dose_time;
            
            // If dose is more than 2 hours overdue, mark as missed
            if(time_past > 7200) { // 2 hours = 7200 seconds
                add_medication_history(i, DOSE_MISSED);
                schedules[i].is_taken = true; // Skip to next dose
                schedules[i].next_dose_time = calculate_next_dose_time(i);
                
                Serial.printf("⚠️ Dose missed for Container %d: %s\n", 
                             i + 1, schedules[i].medicine_name);
            }
        }
    }
    // ===================================
    
    // Update current time display
    update_current_time_display();
    
    // Update current time display
    update_current_time_display();
    
    // Recalculate next dose times
    calculate_next_dose_times();
    
    // Find the next upcoming medication
    time_t next_dose_time = 0;
    int next_container = -1;
    time_t min_time_remaining = 86400 * 7; // One week in seconds
    
    for (int i = 0; i < NUM_CONTAINERS; i++) {
        if (container_configured[i] && schedules[i].next_dose_time > 0) {
            time_t time_remaining = schedules[i].next_dose_time - current_system_time;
            if (time_remaining < min_time_remaining) {
                min_time_remaining = time_remaining;
                next_dose_time = schedules[i].next_dose_time;
                next_container = i;
            }
        }
    }
    
    // Update countdown display
    if (countdown_label != NULL) {
        char countdown_text[150];
        
        if (next_container == -1) {
            snprintf(countdown_text, sizeof(countdown_text), "No upcoming medications\nscheduled");
            lv_obj_set_style_text_color(countdown_label, lv_color_hex(0x666666), 0);
        } else {
            time_t time_remaining = next_dose_time - current_system_time;
            int dose_hour = (schedules[next_container].next_dose_time / 3600) % 24;
            int dose_minute = (schedules[next_container].next_dose_time % 3600) / 60;
            
            if (time_remaining <= 0) {
                snprintf(countdown_text, sizeof(countdown_text), 
                         "TAKE NOW! ⚠️\n%s\n%d pill%s • Scheduled: %d:%02d %s",
                         schedules[next_container].medicine_name,
                         schedules[next_container].quantity,
                         schedules[next_container].quantity > 1 ? "s" : "",
                         (dose_hour % 12 == 0) ? 12 : dose_hour % 12,
                         dose_minute,
                         (dose_hour < 12) ? "AM" : "PM");
                lv_obj_set_style_text_color(countdown_label, lv_color_hex(0xFF0000), 0);
            } else {
                snprintf(countdown_text, sizeof(countdown_text), 
                         "Next in: %s\n%s\n%d pill%s • At: %d:%02d %s",
                         format_time_remaining(time_remaining),
                         schedules[next_container].medicine_name,
                         schedules[next_container].quantity,
                         schedules[next_container].quantity > 1 ? "s" : "",
                         (dose_hour % 12 == 0) ? 12 : dose_hour % 12,
                         dose_minute,
                         (dose_hour < 12) ? "AM" : "PM");
                
                // Change color based on urgency
                if (time_remaining <= 900) { // 15 minutes or less
                    lv_obj_set_style_text_color(countdown_label, lv_color_hex(0xFF0000), 0);
                } else if (time_remaining <= 3600) { // 1 hour or less
                    lv_obj_set_style_text_color(countdown_label, lv_color_hex(0xFF9800), 0);
                } else {
                    lv_obj_set_style_text_color(countdown_label, lv_color_hex(0x2E7D32), 0);
                }
            }
        }
        
        lv_label_set_text(countdown_label, countdown_text);
    }
    
    // Update upcoming list
    if (upcoming_list != NULL) {
        lv_obj_clean(upcoming_list);
        
        // Create array of upcoming doses for sorting
        struct UpcomingDose {
            int container_idx;
            time_t dose_time;
            time_t time_remaining;
        };
        
        UpcomingDose upcoming[NUM_CONTAINERS];
        int upcoming_count = 0;
        
        for (int i = 0; i < NUM_CONTAINERS; i++) {
            if (container_configured[i] && schedules[i].next_dose_time > current_system_time) {
                upcoming[upcoming_count].container_idx = i;
                upcoming[upcoming_count].dose_time = schedules[i].next_dose_time;
                upcoming[upcoming_count].time_remaining = schedules[i].next_dose_time - current_system_time;
                upcoming_count++;
            }
        }
        
        // Simple bubble sort by time
        for (int i = 0; i < upcoming_count - 1; i++) {
            for (int j = 0; j < upcoming_count - i - 1; j++) {
                if (upcoming[j].dose_time > upcoming[j + 1].dose_time) {
                    UpcomingDose temp = upcoming[j];
                    upcoming[j] = upcoming[j + 1];
                    upcoming[j + 1] = temp;
                }
            }
        }
        
        // Display sorted list - FIXED: Removed duplicate variable declarations
        for (int i = 0; i < upcoming_count && i < 6; i++) {
            int idx = upcoming[i].container_idx;
            time_t time_remaining = upcoming[i].time_remaining;
            
            lv_obj_t* container = lv_obj_create(upcoming_list);
            lv_obj_set_size(container, lv_pct(98), 90); // Increased height for larger text
            lv_obj_set_style_bg_color(container, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_width(container, 2, 0);
            lv_obj_set_style_border_color(container, lv_color_hex(0xE0E0E0), 0);
            lv_obj_set_style_radius(container, 10, 0);
            lv_obj_clear_flag(container, LV_OBJ_FLAG_SCROLLABLE);

            // Set background color based on urgency
            if (time_remaining <= 3600) { // 1 hour or less
                lv_obj_set_style_bg_color(container, lv_color_hex(0xFFEBEE), 0);
            } else if (time_remaining <= 7200) { // 2 hours or less
                lv_obj_set_style_bg_color(container, lv_color_hex(0xFFF9C4), 0);
            }

            // Medicine name and quantity - Larger font
            lv_obj_t* med_label = lv_label_create(container);
            char med_text[80];
            snprintf(med_text, sizeof(med_text), "%s - %d pill%s",
                    schedules[idx].medicine_name,
                    schedules[idx].quantity,
                    schedules[idx].quantity > 1 ? "s" : "");
            lv_label_set_text(med_label, med_text);
            lv_obj_set_style_text_font(med_label, &lv_font_montserrat_20, 0); // Increased from 16
            lv_obj_set_style_text_color(med_label, lv_color_hex(0x2C3E50), 0);
            lv_obj_set_pos(med_label, 15, 10); // Adjusted position

            // Time information - Larger font
            lv_obj_t* time_info_label = lv_label_create(container);
            char time_display_text[100];
            int display_hour = (schedules[idx].next_dose_time / 3600) % 24;
            int display_minute = (schedules[idx].next_dose_time % 3600) / 60;

            snprintf(time_display_text, sizeof(time_display_text), "⏰ %d:%02d %s  •  In: %s",
                    (display_hour % 12 == 0) ? 12 : display_hour % 12,
                    display_minute,
                    (display_hour < 12) ? "AM" : "PM",
                    format_time_remaining(time_remaining));
            lv_label_set_text(time_info_label, time_display_text);
            lv_obj_set_style_text_font(time_info_label, &lv_font_montserrat_18, 0); // Increased from 14
            lv_obj_set_style_text_color(time_info_label, lv_color_hex(0x666666), 0);
            lv_obj_set_pos(time_info_label, 15, 45); // Adjusted position
            
            // Taken button for overdue medications
            if (time_remaining <= 0) {
                lv_obj_t* taken_btn = lv_btn_create(container);
                lv_obj_set_size(taken_btn, 80, 30);
                lv_obj_set_pos(taken_btn, 580, 20);
                lv_obj_set_style_bg_color(taken_btn, lv_color_hex(0x4CAF50), 0);
                lv_obj_set_style_radius(taken_btn, 6, 0);
                lv_obj_set_user_data(taken_btn, (void*)(intptr_t)idx);
                
                lv_obj_add_event_cb(taken_btn, [](lv_event_t* e) {
                    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                        lv_obj_t* btn = lv_event_get_target_obj(e);
                        int container_idx = (int)(intptr_t)lv_obj_get_user_data(btn);
                        mark_medication_taken(container_idx);
                    }
                }, LV_EVENT_CLICKED, NULL);
                
                lv_obj_t* taken_label = lv_label_create(taken_btn);
                lv_label_set_text(taken_label, "Taken");
                lv_obj_set_style_text_font(taken_label, &lv_font_montserrat_14, 0);
                lv_obj_set_style_text_color(taken_label, lv_color_hex(0xFFFFFF), 0);
                lv_obj_center(taken_label);
            }
        }
        
        if (upcoming_count == 0) {
            lv_obj_t* no_meds_label = lv_label_create(upcoming_list);
            lv_label_set_text(no_meds_label, "No upcoming medications scheduled");
            lv_obj_set_style_text_font(no_meds_label, &lv_font_montserrat_18, 0);
            lv_obj_set_style_text_color(no_meds_label, lv_color_hex(0x999999), 0);
            lv_obj_center(no_meds_label);
        }
    }
}

void create_schedule_screen() {
    if (schedule_screen != NULL) {
        lv_obj_del(schedule_screen);
        schedule_screen = NULL;
    }
    
    schedule_screen = lv_obj_create(NULL);
    lv_obj_set_size(schedule_screen, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(schedule_screen, lv_color_hex(0xFFF8DC), 0);
    lv_obj_set_style_pad_all(schedule_screen, 10, 0);
    
    // Back button - Larger and more visible
    lv_obj_t* back_btn = lv_btn_create(schedule_screen);
    lv_obj_set_size(back_btn, 140, 70);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0xFF6B35), 0);
    lv_obj_set_style_radius(back_btn, 15, 0);
    lv_obj_set_style_border_width(back_btn, 3, 0);
    lv_obj_set_style_border_color(back_btn, lv_color_hex(0xE55A2B), 0);
    senior_simple_button_feedback(back_btn);

    // Add after the back button in create_schedule_screen()
lv_obj_t* schedule_settings_btn = lv_btn_create(schedule_screen);
lv_obj_set_size(schedule_settings_btn, 80, 80);
lv_obj_align(schedule_settings_btn, LV_ALIGN_TOP_RIGHT, -20, 20);
lv_obj_set_style_bg_color(schedule_settings_btn, lv_color_hex(0xFF6B35), 0);
lv_obj_set_style_radius(schedule_settings_btn, 15, 0);
senior_simple_button_feedback(schedule_settings_btn);

lv_obj_add_event_cb(schedule_settings_btn, [](lv_event_t* e) {
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        show_settings_dialog();
    }
}, LV_EVENT_CLICKED, NULL);

lv_obj_t* icon = lv_label_create(schedule_settings_btn);
lv_label_set_text(icon, LV_SYMBOL_SETTINGS);
lv_obj_set_style_text_font(icon, &lv_font_montserrat_32, 0);
lv_obj_set_style_text_color(icon, lv_color_hex(0xFFFFFF), 0);
lv_obj_center(icon);

    lv_obj_add_event_cb(back_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            if(schedule_timer != NULL) {
                lv_timer_del(schedule_timer);
                schedule_timer = NULL;
            }
            senior_safe_load_screen(objects.main, "Returning to main...");
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT " Back");
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);
    
    // Title - Larger and centered
    schedule_title = lv_label_create(schedule_screen);
    lv_label_set_text(schedule_title, LV_SYMBOL_LIST " MEDICATION SCHEDULE");
    lv_obj_set_style_text_font(schedule_title, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(schedule_title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(schedule_title, LV_ALIGN_TOP_MID, 0, 30);
    
    // Current time display - Larger and more prominent
    current_time_label = lv_label_create(schedule_screen);
    update_current_time_display();
    lv_obj_set_style_text_font(current_time_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(current_time_label, lv_color_hex(0xE74C3C), 0);
    lv_obj_set_style_bg_color(current_time_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_pad_all(current_time_label, 10, 0);
    lv_obj_set_style_radius(current_time_label, 10, 0);
    lv_obj_set_style_border_width(current_time_label, 2, 0);
    lv_obj_set_style_border_color(current_time_label, lv_color_hex(0xBDC3C7), 0);
    lv_obj_set_size(current_time_label, 400, 50);
    lv_obj_align(current_time_label, LV_ALIGN_TOP_MID, 0, 85);
    
    // Next medication container - Much larger and more prominent
    next_medication_container = lv_obj_create(schedule_screen);
    lv_obj_set_size(next_medication_container, 750, 180);
    lv_obj_align(next_medication_container, LV_ALIGN_TOP_MID, 0, 160);
    lv_obj_set_style_bg_color(next_medication_container, lv_color_hex(0xE8F5E9), 0);
    lv_obj_set_style_border_width(next_medication_container, 4, 0);
    lv_obj_set_style_border_color(next_medication_container, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(next_medication_container, 20, 0);
    lv_obj_set_style_shadow_width(next_medication_container, 20, 0);
    lv_obj_set_style_shadow_opa(next_medication_container, LV_OPA_30, 0);
    lv_obj_clear_flag(next_medication_container, LV_OBJ_FLAG_SCROLLABLE);
    
    // Next medication title - Larger
    next_med_label = lv_label_create(next_medication_container);
    lv_label_set_text(next_med_label, LV_SYMBOL_BELL "  NEXT MEDICATION");
    lv_obj_set_style_text_font(next_med_label, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(next_med_label, lv_color_hex(0x2E7D32), 0);
    lv_obj_set_pos(next_med_label, 25, 15);
    
    // Countdown display - Much larger and centered
    countdown_label = lv_label_create(next_medication_container);
    lv_label_set_text(countdown_label, "Calculating schedule...");
    lv_obj_set_style_text_font(countdown_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(countdown_label, lv_color_hex(0x2E7D32), 0);
    lv_obj_set_pos(countdown_label, 25, 60);
    lv_obj_set_width(countdown_label, 700);
    lv_label_set_long_mode(countdown_label, LV_LABEL_LONG_WRAP);
    
    // Upcoming medications section - Better spacing
    upcoming_title = lv_label_create(schedule_screen);
    lv_label_set_text(upcoming_title, LV_SYMBOL_LIST "  UPCOMING MEDICATIONS");
    lv_obj_set_style_text_font(upcoming_title, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(upcoming_title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(upcoming_title, LV_ALIGN_TOP_MID, 0, 360);
    
    // Upcoming list - Larger and uses more space
    upcoming_list = lv_obj_create(schedule_screen);
    lv_obj_set_size(upcoming_list, 750, 300);
    lv_obj_align(upcoming_list, LV_ALIGN_TOP_MID, 0, 400);
    lv_obj_set_style_bg_color(upcoming_list, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(upcoming_list, 3, 0);
    lv_obj_set_style_border_color(upcoming_list, lv_color_hex(0xBDC3C7), 0);
    lv_obj_set_style_radius(upcoming_list, 15, 0);
    lv_obj_set_flex_flow(upcoming_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(upcoming_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(upcoming_list, 15, 0);
    lv_obj_set_style_pad_row(upcoming_list, 10, 0);
    
    // Refresh button - Larger and more prominent
    refresh_btn = lv_btn_create(schedule_screen);
    lv_obj_set_size(refresh_btn, 200, 65);
    lv_obj_align(refresh_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(refresh_btn, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(refresh_btn, 15, 0);
    lv_obj_set_style_border_width(refresh_btn, 3, 0);
    lv_obj_set_style_border_color(refresh_btn, lv_color_hex(0x2980B9), 0);
    lv_obj_set_style_shadow_width(refresh_btn, 15, 0);
    lv_obj_set_style_shadow_opa(refresh_btn, LV_OPA_30, 0);
    senior_simple_button_feedback(refresh_btn);
    
    lv_obj_add_event_cb(refresh_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            calculate_next_dose_times();
            update_countdown_timer(NULL);
            show_toast("Schedule refreshed", TOAST_INFO);
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* refresh_label = lv_label_create(refresh_btn);
    lv_label_set_text(refresh_label, LV_SYMBOL_REFRESH "  Refresh");
    lv_obj_set_style_text_font(refresh_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(refresh_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(refresh_label);
    
    // Initialize schedules if not already done
    if (!schedules_initialized) {
        initialize_medication_schedules();
    }
    
    // Create timer for countdown updates
    if (schedule_timer == NULL) {
        schedule_timer = lv_timer_create(update_countdown_timer, 1000, NULL);
    }
    
    // Initial update
    update_countdown_timer(NULL);
}

void load_schedule_screen() {
    create_schedule_screen();
    lv_scr_load(schedule_screen);
    show_toast("Medication schedule loaded", TOAST_SUCCESS);
}

// ===== DISPLAY SETUP AND LVGL CONFIGURATION =====

#define TFT_HOR_RES SCREEN_WIDTH
#define TFT_VER_RES SCREEN_HEIGHT
#define DRAW_BUF_SIZE (TFT_HOR_RES * TFT_VER_RES / 10 * (LV_COLOR_DEPTH / 8))

uint32_t draw_buf[DRAW_BUF_SIZE / 4];
LGFX tft;

extern lv_event_t g_eez_event;
extern bool g_eez_event_is_available;

#if LV_USE_LOG != 0
void my_print(lv_log_level_t level, const char *buf) {
  LV_UNUSED(level);
  Serial.println(buf);
  Serial.flush();
}
#endif

void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.writePixels((lgfx::rgb565_t *)px_map, w * h);
  tft.endWrite();
  lv_disp_flush_ready(disp);
}

void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
  uint16_t touchX, touchY;
  bool touched = tft.getTouch(&touchX, &touchY);

  if (!touched) {
    data->state = LV_INDEV_STATE_RELEASED;
  } else {
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = touchX;
    data->point.y = touchY;
  }
}

// ===== MEDICINE SEARCH AND FILTERING FUNCTIONS =====

void to_lowercase(char* str) {
    for(int i = 0; str[i]; i++) {
        str[i] = tolower(str[i]);
    }
}

void filter_medicines(const char* search_text) {
    if(medicine_list == NULL) {
        Serial.println("ERROR: medicine_list is NULL!");
        return;
    }
    
    lv_obj_clean(medicine_list);
    
    char search_lower[50];
    strncpy(search_lower, search_text, sizeof(search_lower) - 1);
    search_lower[49] = '\0';
    to_lowercase(search_lower);
    
    int found_count = 0;
    bool exact_match = false;
    const int MAX_DISPLAY_ITEMS = 15; // Reduced from 20
    
    char med_name[50]; // Buffer for reading from PROGMEM
    
    if(strlen(search_text) == 0) {
        int display_count = min(MEDICINE_COUNT, MAX_DISPLAY_ITEMS);
        for(int i = 0; i < display_count; i++) {
            get_medicine_name(i, med_name, sizeof(med_name));
            
            lv_obj_t* btn = lv_list_add_btn(medicine_list, NULL, med_name);
            lv_obj_set_height(btn, 60);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_text_color(btn, lv_color_hex(0x000000), 0);
            lv_obj_set_style_text_font(btn, &lv_font_montserrat_20, 0);
            lv_obj_set_style_border_width(btn, 1, 0);
            lv_obj_set_style_border_color(btn, lv_color_hex(0xD0D0D0), 0);
            lv_obj_add_event_cb(btn, list_event_handler, LV_EVENT_CLICKED, NULL);
            found_count++;
        }
        
        if(MEDICINE_COUNT > MAX_DISPLAY_ITEMS) {
            lv_obj_t* msg_btn = lv_list_add_btn(medicine_list, NULL, "Type to search more medicines...");
            lv_obj_set_height(msg_btn, 50);
            lv_obj_set_style_bg_color(msg_btn, lv_color_hex(0xE3F2FD), 0);
            lv_obj_set_style_text_color(msg_btn, lv_color_hex(0x1976D2), 0);
            lv_obj_set_style_text_font(msg_btn, &lv_font_montserrat_18, 0);
            lv_obj_clear_flag(msg_btn, LV_OBJ_FLAG_CLICKABLE);
        }
        
        // Custom medicines (limited)
        int custom_display_count = min(custom_medicine_count, 5);
        for(int i = 0; i < custom_display_count; i++) {
            lv_obj_t* btn = lv_list_add_btn(medicine_list, LV_SYMBOL_EDIT, custom_medicines[i]);
            lv_obj_set_height(btn, 60);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0xFFF9C4), 0);
            lv_obj_set_style_text_color(btn, lv_color_hex(0x000000), 0);
            lv_obj_set_style_text_font(btn, &lv_font_montserrat_20, 0);
            lv_obj_set_style_border_width(btn, 1, 0);
            lv_obj_set_style_border_color(btn, lv_color_hex(0xFFA726), 0);
            lv_obj_add_event_cb(btn, list_event_handler, LV_EVENT_CLICKED, NULL);
            found_count++;
        }
    } else {
        // Search mode
        int display_count = 0;
        for(int i = 0; i < MEDICINE_COUNT && display_count < MAX_DISPLAY_ITEMS; i++) {
            get_medicine_name(i, med_name, sizeof(med_name));
            
            char med_lower[50];
            strncpy(med_lower, med_name, sizeof(med_lower) - 1);
            med_lower[49] = '\0';
            to_lowercase(med_lower);
            
            if(strcmp(med_lower, search_lower) == 0) {
                exact_match = true;
            }
            
            if(strstr(med_lower, search_lower) != NULL) {
                lv_obj_t* btn = lv_list_add_btn(medicine_list, NULL, med_name);
                lv_obj_set_height(btn, 60);
                lv_obj_set_style_bg_color(btn, lv_color_hex(0xFFFFFF), 0);
                lv_obj_set_style_text_color(btn, lv_color_hex(0x000000), 0);
                lv_obj_set_style_text_font(btn, &lv_font_montserrat_20, 0);
                lv_obj_set_style_border_width(btn, 1, 0);
                lv_obj_set_style_border_color(btn, lv_color_hex(0xD0D0D0), 0);
                lv_obj_add_event_cb(btn, list_event_handler, LV_EVENT_CLICKED, NULL);
                found_count++;
                display_count++;
            }
        }
        
        // Custom medicines in search
        for(int i = 0; i < custom_medicine_count && display_count < MAX_DISPLAY_ITEMS; i++) {
            char med_lower[50];
            strncpy(med_lower, custom_medicines[i], sizeof(med_lower) - 1);
            med_lower[49] = '\0';
            to_lowercase(med_lower);
            
            if(strcmp(med_lower, search_lower) == 0) {
                exact_match = true;
            }
            
            if(strstr(med_lower, search_lower) != NULL) {
                lv_obj_t* btn = lv_list_add_btn(medicine_list, LV_SYMBOL_EDIT, custom_medicines[i]);
                lv_obj_set_height(btn, 60);
                lv_obj_set_style_bg_color(btn, lv_color_hex(0xFFF9C4), 0);
                lv_obj_set_style_text_color(btn, lv_color_hex(0x000000), 0);
                lv_obj_set_style_text_font(btn, &lv_font_montserrat_20, 0);
                lv_obj_set_style_border_width(btn, 1, 0);
                lv_obj_set_style_border_color(btn, lv_color_hex(0xFFA726), 0);
                lv_obj_add_event_cb(btn, list_event_handler, LV_EVENT_CLICKED, NULL);
                found_count++;
                display_count++;
            }
        }
        
        if(!exact_match && strlen(search_text) > 0 && display_count < MAX_DISPLAY_ITEMS) {
            lv_obj_t* add_btn = lv_list_add_btn(medicine_list, LV_SYMBOL_PLUS, "");
            lv_obj_set_height(add_btn, 60);
            lv_obj_set_style_bg_color(add_btn, lv_color_hex(0xFF9800), 0);
            lv_obj_set_style_text_color(add_btn, lv_color_hex(0x000000), 0);
            lv_obj_set_style_text_font(add_btn, &lv_font_montserrat_18, 0);
            lv_obj_set_style_border_width(add_btn, 1, 0);
            lv_obj_set_style_border_color(add_btn, lv_color_hex(0xE65100), 0);
            
            char add_text[80];
            snprintf(add_text, sizeof(add_text), "Add \"%s\"", search_text);
            lv_list_set_btn_text(medicine_list, add_btn, add_text);
            
            lv_obj_add_event_cb(add_btn, add_custom_medicine_handler, LV_EVENT_CLICKED, NULL);
            found_count++;
        }
    }
    
    if(found_count == 0) {
        lv_obj_t* btn = lv_list_add_btn(medicine_list, LV_SYMBOL_WARNING, "No medicines found");
        lv_obj_set_height(btn, 50);
        lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_text_color(btn, lv_color_hex(0x666666), 0);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_18, 0);
    }
}

void search_box_event_handler(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_VALUE_CHANGED) {
        const char* text = lv_textarea_get_text(search_box);
        filter_medicines(text);
    } else if(code == LV_EVENT_FOCUSED) {
        // Create keyboard only when needed
        if(keyboard == NULL) {
            keyboard = lv_keyboard_create(medicine_screen);
            lv_obj_set_size(keyboard, LV_HOR_RES, 280);
            lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
            lv_keyboard_set_textarea(keyboard, search_box);
            lv_keyboard_set_mode(keyboard, LV_KEYBOARD_MODE_TEXT_LOWER);
        }
        lv_obj_clear_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    } else if(code == LV_EVENT_DEFOCUSED) {
        if(keyboard != NULL) {
            lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

void list_event_handler(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* btn = lv_event_get_target_obj(e);
    
    Serial.println("List item clicked!");
    
    // Check memory before processing
    if(ESP.getFreeHeap() < 30000) {
        Serial.println("Low memory! Performing cleanup...");
        emergency_memory_cleanup();
    }
    
    if(code == LV_EVENT_CLICKED) {
        const char* text = lv_list_get_btn_text(medicine_list, btn);
        Serial.printf("Button text: %s\n", text);
        
        if(text && strcmp(text, "No medicines found") != 0 && 
           strcmp(text, "Type to search more medicines...") != 0) {
            
            // Use strncpy for safer copying
            strncpy(selected_medicines[current_container], text, 
                    sizeof(selected_medicines[current_container]) - 1);
            selected_medicines[current_container][sizeof(selected_medicines[current_container]) - 1] = '\0';
            
            char placeholder_text[70];
            snprintf(placeholder_text, sizeof(placeholder_text), "Selected: %s", selected_medicines[current_container]);
            lv_textarea_set_placeholder_text(search_box, placeholder_text);
            
            // Clear search box - this will trigger filter with empty string
            lv_textarea_set_text(search_box, "");
            
            lv_obj_set_style_border_color(search_box, lv_color_hex(0x27AE60), 0);
            lv_obj_set_style_border_width(search_box, 4, 0);
            
            lv_obj_clear_state(next_btn, LV_STATE_DISABLED);
            lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x27AE60), 0);
            
            // Don't call filter_medicines here - let the search box event handle it
            show_toast("Medicine selected!", TOAST_SUCCESS);
            
            Serial.printf("Container %d - Selected medicine: %s\n", current_container + 1, selected_medicines[current_container]);
            
            // Force immediate memory check
            lv_mem_monitor_t mon;
            lv_mem_monitor(&mon);
            Serial.printf("After selection - Free: %d, Total: %d\n", mon.free_size, mon.total_size);
        }
    }
}

void add_custom_medicine_handler(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_CLICKED) {
        const char* search_text = lv_textarea_get_text(search_box);
        
        if(strlen(search_text) < 2) {
            show_toast("Medicine name too short (min 2 characters)", TOAST_ERROR);
            shake_animation(search_box);
            return;
        }
        
        if(strlen(search_text) > 0 && custom_medicine_count < MAX_CUSTOM_MEDICINES) {
            strncpy(custom_medicines[custom_medicine_count], search_text, sizeof(custom_medicines[custom_medicine_count]) - 1);
            custom_medicines[custom_medicine_count][49] = '\0';
            custom_medicine_count++;
            
            strncpy(selected_medicines[current_container], search_text, sizeof(selected_medicines[current_container]) - 1);
            selected_medicines[current_container][49] = '\0';
            
            char placeholder_text[70];
            snprintf(placeholder_text, sizeof(placeholder_text), "Selected: %s", selected_medicines[current_container]);
            lv_textarea_set_placeholder_text(search_box, placeholder_text);
            
            lv_textarea_set_text(search_box, "");
            
            lv_obj_set_style_border_color(search_box, lv_color_hex(0x27AE60), 0);
            lv_obj_set_style_border_width(search_box, 4, 0);
            
            lv_obj_clear_state(next_btn, LV_STATE_DISABLED);
            lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x27AE60), 0);
            
            filter_medicines("");
            
            show_toast("Custom medicine added!", TOAST_SUCCESS);
            
            Serial.printf("Container %d - Added custom medicine: %s\n", current_container + 1, selected_medicines[current_container]);
        } else if(custom_medicine_count >= MAX_CUSTOM_MEDICINES) {
            show_toast("Maximum custom medicines reached", TOAST_ERROR);
        }
    }
}

void next_btn_event_handler(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
        if(!validate_medicine_selection()) {
            return;
        }
        
        Serial.printf("Next pressed - Container %d, Medicine: %s\n", 
                      current_container + 1, selected_medicines[current_container]);
        
        current_quantity_container = current_container;
        
        senior_safe_load_screen(objects.quantity_container, "Loading quantity selector...");
    }
}

void back_medicine_event_handler(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
        show_back_confirmation(objects.pill_containers);
    }
}

void create_medicine_selector(int container_num) {
    current_container = container_num;
    current_quantity_container = container_num;
    
    Serial.printf("Creating medicine screen for container %d\n", container_num + 1);
    Serial.printf("Current heap: %d\n", ESP.getFreeHeap());
    
    // Enhanced cleanup before creating new screen
    emergency_memory_cleanup();
    
    // Clean up existing screen first
    if(medicine_screen != NULL) {
        lv_obj_del(medicine_screen);
        medicine_screen = NULL;
    }
    
    // Check memory threshold
    if(ESP.getFreeHeap() < 40000) {
        Serial.println("CRITICAL: Very low memory! Performing emergency cleanup...");
        emergency_memory_cleanup();
        
        if(ESP.getFreeHeap() < 30000) {
            Serial.println("FATAL: Not enough memory to create medicine screen!");
            show_toast("Low memory! Restarting...", TOAST_ERROR);
            delay(1000);
            ESP.restart();
            return;
        }
    }
    
    // Create screen with minimal styling
    medicine_screen = lv_obj_create(NULL);
    if(medicine_screen == NULL) {
        Serial.println("CRITICAL: Failed to create medicine screen!");
        return;
    }
    
    lv_obj_set_style_bg_color(medicine_screen, lv_color_hex(0xFFF8DC), 0);
    lv_obj_clear_flag(medicine_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create back button
    back_btn_medicine = lv_btn_create(medicine_screen);
    lv_obj_set_size(back_btn_medicine, 120, 65);
    lv_obj_set_pos(back_btn_medicine, 30, 25);
    lv_obj_set_style_bg_color(back_btn_medicine, lv_color_hex(0xFF6B35), 0);
    lv_obj_set_style_radius(back_btn_medicine, 15, 0);
    lv_obj_add_event_cb(back_btn_medicine, back_medicine_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* back_label = lv_label_create(back_btn_medicine);
    lv_label_set_text(back_label, "Back");
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);
    
    // Simple title
    lv_obj_t* title = lv_label_create(medicine_screen);
    lv_label_set_text(title, "Select Medicine");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 35);
    
    // Create search box
    search_box = lv_textarea_create(medicine_screen);
    lv_obj_set_size(search_box, 600, 80);
    lv_obj_align(search_box, LV_ALIGN_TOP_MID, 0, 120);
    lv_textarea_set_one_line(search_box, true);
    lv_textarea_set_placeholder_text(search_box, "Search medicine...");
    lv_obj_set_style_text_font(search_box, &lv_font_montserrat_28, 0);
    lv_obj_add_event_cb(search_box, search_box_event_handler, LV_EVENT_ALL, NULL);
    
    // Create next button
    next_btn = lv_btn_create(medicine_screen);
    lv_obj_set_size(next_btn, 120, 65);
    lv_obj_set_pos(next_btn, 650, 25);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0xBDC3C7), 0);
    lv_obj_set_style_radius(next_btn, 15, 0);
    lv_obj_add_state(next_btn, LV_STATE_DISABLED);
    lv_obj_add_event_cb(next_btn, next_btn_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "Next");
    lv_obj_set_style_text_font(next_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(next_label, lv_color_hex(0x000000), 0);
    lv_obj_center(next_label);
    
    // Create medicine list
    medicine_list = lv_list_create(medicine_screen);
    lv_obj_set_size(medicine_list, 600, 300);
    lv_obj_align(medicine_list, LV_ALIGN_TOP_MID, 0, 220);
    lv_obj_set_style_pad_row(medicine_list, 2, 0);
    
    // Don't create keyboard until needed - set to NULL
    keyboard = NULL;
    
    // Initial filter with limited items
    filter_medicines("");
    
    Serial.printf("Medicine screen created. Free heap: %d\n", ESP.getFreeHeap());
}

void load_medicine_screen(int container_num) {
    Serial.printf("=== Loading medicine screen for container %d ===\n", container_num + 1);
    
    // Simple direct approach - no complex transitions
    create_medicine_selector(container_num);
    
    if(medicine_screen != NULL) {
        lv_scr_load(medicine_screen);
        Serial.println("Screen loaded successfully");
        
        // Force immediate processing
        lv_task_handler();
    } else {
        Serial.println("ERROR: Failed to create medicine screen");
        // Fallback to pill containers screen
        lv_scr_load(objects.pill_containers);
    }
}

// ===== START TIME SCREEN =====

void create_start_time_screen(int container_num) {
    if(start_time_screen == NULL) {
        start_time_screen = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(start_time_screen, lv_color_hex(0xFFF8DC), 0);
        
        lv_obj_t* back_btn_start = lv_btn_create(start_time_screen);
        lv_obj_set_size(back_btn_start, 120, 65);
        lv_obj_set_pos(back_btn_start, 30, 25);
        lv_obj_set_style_bg_color(back_btn_start, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_style_radius(back_btn_start, 15, 0);
        lv_obj_add_event_cb(back_btn_start, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                Serial.println("Start time back button pressed");
                show_back_confirmation(objects.days_selector);
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* back_label = lv_label_create(back_btn_start);
        lv_label_set_text(back_label, "back");
        lv_obj_set_style_text_font(back_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(back_label);
        
        lv_obj_t* title_container = lv_obj_create(start_time_screen);
        lv_obj_set_size(title_container, 450, 65);
        lv_obj_set_pos(title_container, 175, 25);
        lv_obj_set_style_bg_color(title_container, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(title_container, 3, 0);
        lv_obj_set_style_border_color(title_container, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_style_radius(title_container, 10, 0);
        lv_obj_clear_flag(title_container, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t* title = lv_label_create(title_container);
        lv_label_set_text(title, "Start Time");
        lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
        lv_obj_center(title);
        
        start_time_next_btn = lv_btn_create(start_time_screen);
        lv_obj_set_size(start_time_next_btn, 120, 65);
        lv_obj_set_pos(start_time_next_btn, 650, 25);
        lv_obj_set_style_bg_color(start_time_next_btn, lv_color_hex(0xBDC3C7), 0);
        lv_obj_set_style_radius(start_time_next_btn, 15, 0);
        lv_obj_add_state(start_time_next_btn, LV_STATE_DISABLED);
        lv_obj_add_event_cb(start_time_next_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                if(!validate_start_time()) {
                    return;
                }
                
                start_hours_12[current_container] = lv_roller_get_selected(start_hour_roller);
                start_minutes[current_container] = lv_roller_get_selected(start_minute_roller) * 5;
                start_ampm[current_container] = lv_roller_get_selected(start_ampm_roller);
                
                Serial.printf("Start time confirmed: %02d:%02d %s for Container %d (%s)\n",
                            start_hours_12[current_container],
                            start_minutes[current_container],
                            start_ampm[current_container] == 0 ? "AM" : "PM",
                            current_container + 1,
                            selected_medicines[current_container]);
                
                show_toast("Start time confirmed!", TOAST_SUCCESS);
                
                create_time_picker_screen(current_container);
                senior_safe_load_screen(time_picker_screen, "Loading repeat time selector...");
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* next_label = lv_label_create(start_time_next_btn);
        lv_label_set_text(next_label, "Next");
        lv_obj_set_style_text_font(next_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(next_label, lv_color_hex(0x000000), 0);
        lv_obj_center(next_label);
        
        lv_obj_t* heading_label = lv_label_create(start_time_screen);
        lv_label_set_text(heading_label, "When is the first dose?");
        lv_obj_set_style_text_font(heading_label, &lv_font_montserrat_26, 0);
        lv_obj_set_style_text_align(heading_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(heading_label, lv_color_hex(0x2C3E50), 0);
        lv_obj_align(heading_label, LV_ALIGN_TOP_MID, 0, 130);
        lv_obj_set_width(heading_label, 700);
        
        lv_obj_t* picker_container = lv_obj_create(start_time_screen);
        lv_obj_set_size(picker_container, 600, 320);
        lv_obj_align(picker_container, LV_ALIGN_CENTER, 0, 30);
        lv_obj_set_style_bg_color(picker_container, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(picker_container, 3, 0);
        lv_obj_set_style_border_color(picker_container, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_style_radius(picker_container, 15, 0);
        lv_obj_clear_flag(picker_container, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t* hours_header = lv_label_create(picker_container);
        lv_label_set_text(hours_header, "HOURS");
        lv_obj_set_style_text_font(hours_header, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(hours_header, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_pos(hours_header, 85, 15);
        
        start_hour_roller = lv_roller_create(picker_container);
        lv_roller_set_options(start_hour_roller,
            "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12",
            LV_ROLLER_MODE_INFINITE);
        lv_obj_set_size(start_hour_roller, 120, 200);
        lv_obj_set_pos(start_hour_roller, 60, 55);
        lv_obj_set_style_text_font(start_hour_roller, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_line_space(start_hour_roller, 20, 0);
        lv_roller_set_visible_row_count(start_hour_roller, 3);
        
        lv_obj_add_event_cb(start_hour_roller, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
                check_start_time_button_state();
            }
        }, LV_EVENT_VALUE_CHANGED, NULL);
        
        start_time_colon_label = lv_label_create(picker_container);
        lv_label_set_text(start_time_colon_label, ":");
        lv_obj_set_style_text_font(start_time_colon_label, &lv_font_montserrat_48, 0);
        lv_obj_set_style_text_color(start_time_colon_label, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_pos(start_time_colon_label, 205, 125);
        
        lv_obj_t* minutes_header = lv_label_create(picker_container);
        lv_label_set_text(minutes_header, "MINUTES");
        lv_obj_set_style_text_font(minutes_header, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(minutes_header, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_pos(minutes_header, 260, 15);
        
        start_minute_roller = lv_roller_create(picker_container);
        lv_roller_set_options(start_minute_roller,
            "00\n05\n10\n15\n20\n25\n30\n35\n40\n45\n50\n55",
            LV_ROLLER_MODE_INFINITE);
        lv_obj_set_size(start_minute_roller, 120, 200);
        lv_obj_set_pos(start_minute_roller, 235, 55);
        lv_obj_set_style_text_font(start_minute_roller, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_line_space(start_minute_roller, 20, 0);
        lv_roller_set_visible_row_count(start_minute_roller, 3);
        
        lv_obj_add_event_cb(start_minute_roller, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
                check_start_time_button_state();
            }
        }, LV_EVENT_VALUE_CHANGED, NULL);
        
        lv_obj_t* ampm_header = lv_label_create(picker_container);
        lv_label_set_text(ampm_header, "");
        lv_obj_set_style_text_font(ampm_header, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(ampm_header, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_pos(ampm_header, 445, 15);
        
        start_ampm_roller = lv_roller_create(picker_container);
        lv_roller_set_options(start_ampm_roller, "AM\nPM", LV_ROLLER_MODE_NORMAL);
        lv_obj_set_size(start_ampm_roller, 100, 200);
        lv_obj_set_pos(start_ampm_roller, 420, 55);
        lv_obj_set_style_text_font(start_ampm_roller, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_line_space(start_ampm_roller, 20, 0);
        lv_roller_set_visible_row_count(start_ampm_roller, 3);
        
        lv_obj_t* hours_desc = lv_label_create(picker_container);
        lv_label_set_text(hours_desc, "(1-12)");
        lv_obj_set_style_text_font(hours_desc, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(hours_desc, lv_color_hex(0x666666), 0);
        lv_obj_set_pos(hours_desc, 85, 270);
        
        lv_obj_t* minutes_desc = lv_label_create(picker_container);
        lv_label_set_text(minutes_desc, "(0-59)");
        lv_obj_set_style_text_font(minutes_desc, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(minutes_desc, lv_color_hex(0x666666), 0);
        lv_obj_set_pos(minutes_desc, 265, 270);
    }
    
    lv_roller_set_selected(start_hour_roller, start_hours_12[container_num], LV_ANIM_OFF);
    lv_roller_set_selected(start_minute_roller, start_minutes[container_num] / 5, LV_ANIM_OFF);
    lv_roller_set_selected(start_ampm_roller, start_ampm[container_num], LV_ANIM_OFF);
}

void load_start_time_screen(int container_num) {
    create_start_time_screen(container_num);
    lv_scr_load(start_time_screen);
}

// ===== TIME PICKER SCREEN =====

void create_time_picker_screen(int container_num) {
    if(time_picker_screen == NULL) {
        time_picker_screen = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(time_picker_screen, lv_color_hex(0xFFF8DC), 0);
        
        lv_obj_t* back_btn_time = lv_btn_create(time_picker_screen);
        lv_obj_set_size(back_btn_time, 120, 65);
        lv_obj_set_pos(back_btn_time, 30, 25);
        lv_obj_set_style_bg_color(back_btn_time, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_style_radius(back_btn_time, 15, 0);
        lv_obj_add_event_cb(back_btn_time, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                Serial.println("Repeat time back button pressed");
                show_back_confirmation(objects.days_selector);
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* back_label = lv_label_create(back_btn_time);
        lv_label_set_text(back_label, "back");
        lv_obj_set_style_text_font(back_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(back_label);
        
        lv_obj_t* title_container = lv_obj_create(time_picker_screen);
        lv_obj_set_size(title_container, 450, 65);
        lv_obj_set_pos(title_container, 175, 25);
        lv_obj_set_style_bg_color(title_container, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(title_container, 3, 0);
        lv_obj_set_style_border_color(title_container, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_style_radius(title_container, 10, 0);
        lv_obj_clear_flag(title_container, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t* title = lv_label_create(title_container);
        lv_label_set_text(title, "Repeat Every");
        lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
        lv_obj_center(title);
        
        repeat_time_next_btn = lv_btn_create(time_picker_screen);
        lv_obj_set_size(repeat_time_next_btn, 120, 65);
        lv_obj_set_pos(repeat_time_next_btn, 650, 25);
        lv_obj_set_style_bg_color(repeat_time_next_btn, lv_color_hex(0xBDC3C7), 0);
        lv_obj_set_style_radius(repeat_time_next_btn, 15, 0);
        lv_obj_add_state(repeat_time_next_btn, LV_STATE_DISABLED);
        lv_obj_add_event_cb(repeat_time_next_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                if(!validate_repeat_time()) {
                    return;
                }
                
                selected_hours[current_container] = lv_roller_get_selected(hour_roller);
                selected_minutes[current_container] = lv_roller_get_selected(minute_roller);
                container_configured[current_container] = true;
                
                Serial.printf("✓ Container %d configured!\n", current_container + 1);
                Serial.printf("  Medicine: %s\n", selected_medicines[current_container]);
                Serial.printf("  Quantity: %d pills\n", pill_quantities[current_container]);
                Serial.printf("  Start: %02d:%02d %s\n", 
                              start_hours_12[current_container],
                              start_minutes[current_container],
                              start_ampm[current_container] == 0 ? "AM" : "PM");
                Serial.printf("  Repeat: Every %02d:%02d\n", 
                              selected_hours[current_container],
                              selected_minutes[current_container]);
                
                show_toast("Container configured successfully!", TOAST_SUCCESS);
                
                create_another_container_screen();
                senior_safe_load_screen(another_container_screen, "Saving configuration...");
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* next_label = lv_label_create(repeat_time_next_btn);
        lv_label_set_text(next_label, "Next");
        lv_obj_set_style_text_font(next_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(next_label, lv_color_hex(0x000000), 0);
        lv_obj_center(next_label);
        
        lv_obj_t* time_label = lv_label_create(time_picker_screen);
        lv_label_set_text(time_label, "What time do you take this medicine?");
        lv_obj_set_style_text_font(time_label, &lv_font_montserrat_26, 0);
        lv_obj_set_style_text_align(time_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(time_label, lv_color_hex(0x2C3E50), 0);
        lv_obj_align(time_label, LV_ALIGN_TOP_MID, 0, 130);
        lv_obj_set_width(time_label, 700);
        
        lv_obj_t* picker_container = lv_obj_create(time_picker_screen);
        lv_obj_set_size(picker_container, 500, 320);
        lv_obj_align(picker_container, LV_ALIGN_CENTER, 0, 30);
        lv_obj_set_style_bg_color(picker_container, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(picker_container, 3, 0);
        lv_obj_set_style_border_color(picker_container, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_style_radius(picker_container, 15, 0);
        lv_obj_clear_flag(picker_container, LV_OBJ_FLAG_SCROLLABLE);
        
        lv_obj_t* hours_header = lv_label_create(picker_container);
        lv_label_set_text(hours_header, "HOURS");
        lv_obj_set_style_text_font(hours_header, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(hours_header, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_pos(hours_header, 105, 15);
        
        hour_roller = lv_roller_create(picker_container);
        lv_roller_set_options(hour_roller,
            "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n"
            "12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23",
            LV_ROLLER_MODE_INFINITE);
        lv_obj_set_size(hour_roller, 120, 200);
        lv_obj_set_pos(hour_roller, 80, 55);
        lv_obj_set_style_text_font(hour_roller, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_line_space(hour_roller, 20, 0);
        lv_roller_set_visible_row_count(hour_roller, 3);
        
        lv_obj_add_event_cb(hour_roller, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
                check_repeat_time_button_state();
            }
        }, LV_EVENT_VALUE_CHANGED, NULL);
        
        time_colon_label = lv_label_create(picker_container);
        lv_label_set_text(time_colon_label, ":");
        lv_obj_set_style_text_font(time_colon_label, &lv_font_montserrat_48, 0);
        lv_obj_set_style_text_color(time_colon_label, lv_color_hex(0x2C3E50), 0);
        lv_obj_set_pos(time_colon_label, 235, 125);
        
        lv_obj_t* minutes_header = lv_label_create(picker_container);
        lv_label_set_text(minutes_header, "MINUTES");
        lv_obj_set_style_text_font(minutes_header, &lv_font_montserrat_22, 0);
        lv_obj_set_style_text_color(minutes_header, lv_color_hex(0xFF6B35), 0);
        lv_obj_set_pos(minutes_header, 305, 15);
        
        minute_roller = lv_roller_create(picker_container);
        lv_roller_set_options(minute_roller,
            "00\n05\n10\n15\n20\n25\n30\n35\n40\n45\n50\n55",
            LV_ROLLER_MODE_INFINITE);
        lv_obj_set_size(minute_roller, 120, 200);
        lv_obj_set_pos(minute_roller, 300, 55);
        lv_obj_set_style_text_font(minute_roller, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_line_space(minute_roller, 20, 0);
        lv_roller_set_visible_row_count(minute_roller, 3);
        
        lv_obj_add_event_cb(minute_roller, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
                check_repeat_time_button_state();
            }
        }, LV_EVENT_VALUE_CHANGED, NULL);
        
        lv_obj_t* hours_desc = lv_label_create(picker_container);
        lv_label_set_text(hours_desc, "(24-hour)");
        lv_obj_set_style_text_font(hours_desc, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(hours_desc, lv_color_hex(0x666666), 0);
        lv_obj_set_pos(hours_desc, 105, 270);
        
        lv_obj_t* minutes_desc = lv_label_create(picker_container);
        lv_label_set_text(minutes_desc, "(0-59)");
        lv_obj_set_style_text_font(minutes_desc, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(minutes_desc, lv_color_hex(0x666666), 0);
        lv_obj_set_pos(minutes_desc, 325, 270);
    }
    
    lv_roller_set_selected(hour_roller, selected_hours[container_num], LV_ANIM_OFF);
    lv_roller_set_selected(minute_roller, selected_minutes[container_num], LV_ANIM_OFF);
}

void load_time_picker_screen(int container_num) {
    create_time_picker_screen(container_num);
    lv_scr_load(time_picker_screen);
}

// ===== ANOTHER CONTAINER SCREEN =====

void create_another_container_screen() {
    if(another_container_screen == NULL) {
        another_container_screen = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(another_container_screen, lv_color_hex(0xFFF8DC), 0);
        
        lv_obj_t* heading = lv_label_create(another_container_screen);
        lv_label_set_text(heading, "Would you like to use another pill container?");
        lv_obj_set_style_text_font(heading, &lv_font_montserrat_28, 0);
        lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(heading, lv_color_hex(0x2C3E50), 0);
        lv_obj_align(heading, LV_ALIGN_TOP_MID, 0, 150);
        lv_obj_set_width(heading, 700);
        
        lv_obj_t* yes_btn = lv_btn_create(another_container_screen);
        lv_obj_set_size(yes_btn, 180, 90);
        lv_obj_align(yes_btn, LV_ALIGN_CENTER, -120, 0);
        lv_obj_set_style_bg_color(yes_btn, lv_color_hex(0x27AE60), 0);
        lv_obj_set_style_radius(yes_btn, 15, 0);
        lv_obj_add_event_cb(yes_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                Serial.println("Yes - going back to pill containers");
                update_pill_container_buttons();
                
                senior_safe_load_screen(objects.pill_containers, "Loading containers...");
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* yes_label = lv_label_create(yes_btn);
        lv_label_set_text(yes_label, "Yes");
        lv_obj_set_style_text_font(yes_label, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_color(yes_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(yes_label);
        
        lv_obj_t* no_btn = lv_btn_create(another_container_screen);
        lv_obj_set_size(no_btn, 180, 90);
        lv_obj_align(no_btn, LV_ALIGN_CENTER, 120, 0);
        lv_obj_set_style_bg_color(no_btn, lv_color_hex(0xE74C3C), 0);
        lv_obj_set_style_radius(no_btn, 15, 0);
        lv_obj_add_event_cb(no_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                Serial.println("No - going to summary");
                
                create_summary_screen();
                senior_safe_load_screen(summary_screen, "Generating summary...");
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* no_label = lv_label_create(no_btn);
        lv_label_set_text(no_label, "No");
        lv_obj_set_style_text_font(no_label, &lv_font_montserrat_32, 0);
        lv_obj_set_style_text_color(no_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(no_label);
    }
}

void load_another_container_screen() {
    create_another_container_screen();
    lv_scr_load(another_container_screen);
}

// ===== HELPER FUNCTION FOR DAYS =====

void get_selected_days_string(int container_idx, char* buffer, size_t buffer_size) {
    const char* day_names[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    buffer[0] = '\0';
    
    bool first = true;
    for(int i = 0; i < 7; i++) {
        if(selected_days[container_idx][i]) {
            if(!first) {
                strncat(buffer, ", ", buffer_size - strlen(buffer) - 1);
            }
            strncat(buffer, day_names[i], buffer_size - strlen(buffer) - 1);
            first = false;
        }
    }
    
    if(strlen(buffer) == 0) {
        strncpy(buffer, "None", buffer_size - 1);
    }
}

// ===== SUMMARY SCREEN =====

void create_summary_screen() {
    if(summary_screen != NULL) {
        lv_obj_del(summary_screen);
        summary_screen = NULL;
    }
    
    summary_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(summary_screen, lv_color_hex(0xFFF8DC), 0);
    
    lv_obj_t* title = lv_label_create(summary_screen);
    lv_label_set_text(title, "Configuration Summary");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);
    
    summary_list = lv_obj_create(summary_screen);
    lv_obj_set_size(summary_list, 750, 350);
    lv_obj_align(summary_list, LV_ALIGN_TOP_MID, 0, 90);
    lv_obj_set_style_bg_color(summary_list, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(summary_list, 3, 0);
    lv_obj_set_style_border_color(summary_list, lv_color_hex(0x2C3E50), 0);
    lv_obj_set_style_radius(summary_list, 15, 0);
    lv_obj_set_flex_flow(summary_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(summary_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(summary_list, 15, 0);
    lv_obj_set_style_pad_row(summary_list, 10, 0);
    
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        if(container_configured[i]) {
            lv_obj_t* card = lv_obj_create(summary_list);
            lv_obj_set_size(card, 700, 145);
            lv_obj_set_style_bg_color(card, lv_color_hex(0xFFFBF0), 0);
            lv_obj_set_style_border_width(card, 3, 0);
            lv_obj_set_style_border_color(card, lv_color_hex(0x34495E), 0);
            lv_obj_set_style_radius(card, 10, 0);
            lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
            
            lv_obj_t* container_label = lv_label_create(card);
            char title_text[50];
            snprintf(title_text, sizeof(title_text), "Container %d", i + 1);
            lv_label_set_text(container_label, title_text);
            lv_obj_set_style_text_font(container_label, &lv_font_montserrat_26, 0);
            lv_obj_set_style_text_color(container_label, lv_color_hex(0xFF6B35), 0);
            lv_obj_set_pos(container_label, 15, 8);
            
            lv_obj_t* medicine_label = lv_label_create(card);
            lv_label_set_text(medicine_label, selected_medicines[i]);
            lv_obj_set_style_text_font(medicine_label, &lv_font_montserrat_22, 0);
            lv_obj_set_style_text_color(medicine_label, lv_color_hex(0x000000), 0);
            lv_obj_set_pos(medicine_label, 15, 38);
            lv_obj_set_width(medicine_label, 520);
            
            lv_obj_t* details1_label = lv_label_create(card);
            char details1_text[150];
            char days_text[100];
            get_selected_days_string(i, days_text, sizeof(days_text));
            
            snprintf(details1_text, sizeof(details1_text), 
                     "Qty: %d pills  •  Days: %s",
                     pill_quantities[i],
                     days_text);
            
            lv_label_set_text(details1_label, details1_text);
            lv_obj_set_style_text_font(details1_label, &lv_font_montserrat_18, 0);
            lv_obj_set_style_text_color(details1_label, lv_color_hex(0x444444), 0);
            lv_obj_set_pos(details1_label, 15, 68);
            lv_obj_set_width(details1_label, 520);
            
            lv_obj_t* details2_label = lv_label_create(card);
            char details2_text[150];
            const char* am_pm = start_ampm[i] == 0 ? "AM" : "PM";
            
            snprintf(details2_text, sizeof(details2_text), 
                     "Start: %02d:%02d %s  •  Repeat: Every %02d:%02d",
                     start_hours_12[i],
                     start_minutes[i],
                     am_pm,
                     selected_hours[i],
                     selected_minutes[i]);
            
            lv_label_set_text(details2_label, details2_text);
            lv_obj_set_style_text_font(details2_label, &lv_font_montserrat_18, 0);
            lv_obj_set_style_text_color(details2_label, lv_color_hex(0x444444), 0);
            lv_obj_set_pos(details2_label, 15, 95);
            lv_obj_set_width(details2_label, 520);
            
            lv_obj_t* edit_btn = lv_btn_create(card);
            lv_obj_set_size(edit_btn, 110, 60);
            lv_obj_set_pos(edit_btn, 570, 40);
            lv_obj_set_style_bg_color(edit_btn, lv_color_hex(0xFFA726), 0);
            lv_obj_set_style_radius(edit_btn, 10, 0);
            lv_obj_set_user_data(edit_btn, (void*)(intptr_t)i);
            
            lv_obj_add_event_cb(edit_btn, [](lv_event_t* e) {
                if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                    lv_obj_t* btn = lv_event_get_target_obj(e);
                    int container_idx = (int)(intptr_t)lv_obj_get_user_data(btn);
                    Serial.printf("Editing container %d\n", container_idx + 1);
                    
                    show_toast("Loading editor...", TOAST_INFO);
                    
                    load_medicine_screen(container_idx);
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t* edit_label = lv_label_create(edit_btn);
            lv_label_set_text(edit_label, "Edit");
            lv_obj_set_style_text_font(edit_label, &lv_font_montserrat_20, 0);
            lv_obj_set_style_text_color(edit_label, lv_color_hex(0x000000), 0);
            lv_obj_center(edit_label);
        }
    }
    
    lv_obj_t* done_btn = lv_btn_create(summary_screen);
    lv_obj_set_size(done_btn, 220, 75);
    lv_obj_align(done_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(done_btn, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(done_btn, 15, 0);
    lv_obj_add_event_cb(done_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            show_confirmation_dialog();
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* done_label = lv_label_create(done_btn);
    lv_label_set_text(done_label, "DONE");
    lv_obj_set_style_text_font(done_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(done_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(done_label);

    // Add validation check button (before the DONE button)
    lv_obj_t* validate_btn = lv_btn_create(summary_screen);
    lv_obj_set_size(validate_btn, 220, 75);
    lv_obj_align(validate_btn, LV_ALIGN_BOTTOM_LEFT, 40, -20);
    lv_obj_set_style_bg_color(validate_btn, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(validate_btn, 15, 0);
    senior_simple_button_feedback(validate_btn);
    
    lv_obj_add_event_cb(validate_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            if(validate_all_configurations()) {
                if(validation_error_count == 0) {
                    show_toast("✓ Configuration valid! No issues found.", TOAST_SUCCESS);
                } else {
                    show_validation_errors_dialog();
                }
            } else {
                show_validation_errors_dialog();
            }
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* validate_label = lv_label_create(validate_btn);
    lv_label_set_text(validate_label, LV_SYMBOL_LIST " Validate");
    lv_obj_set_style_text_font(validate_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(validate_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(validate_label);
    
    // Adjust DONE button position
    lv_obj_align(done_btn, LV_ALIGN_BOTTOM_RIGHT, -40, -20);
}

void load_summary_screen() {
    create_summary_screen();
    lv_scr_load(summary_screen);
}

// ===== CONFIGURATION VALIDATION FUNCTIONS =====

void clear_validation_errors() {
    validation_error_count = 0;
    for(int i = 0; i < MAX_VALIDATION_ERRORS; i++) {
        validation_errors[i].message[0] = '\0';
        validation_errors[i].container_idx = -1;
        validation_errors[i].is_warning = false;
    }
}

void add_validation_error(const char* message, int container_idx, bool is_warning) {
    if(validation_error_count < MAX_VALIDATION_ERRORS) {
        strncpy(validation_errors[validation_error_count].message, message, 149);
        validation_errors[validation_error_count].message[149] = '\0';
        validation_errors[validation_error_count].container_idx = container_idx;
        validation_errors[validation_error_count].is_warning = is_warning;
        validation_error_count++;
    }
}

bool check_time_overlap(int container1, int container2) {
    // Convert start times to minutes since midnight for easier comparison
    int start1_minutes = (start_hours_12[container1] % 12) * 60 + start_minutes[container1];
    if(start_ampm[container1] == 1) start1_minutes += 12 * 60; // Add 12 hours for PM
    
    int start2_minutes = (start_hours_12[container2] % 12) * 60 + start_minutes[container2];
    if(start_ampm[container2] == 1) start2_minutes += 12 * 60;
    
    // Check if they share any days
    bool shared_days = false;
    for(int d = 0; d < 7; d++) {
        if(selected_days[container1][d] && selected_days[container2][d]) {
            shared_days = true;
            break;
        }
    }
    
    if(!shared_days) return false; // No overlap if no shared days
    
    // Calculate repeat intervals in minutes
    int repeat1_minutes = selected_hours[container1] * 60 + selected_minutes[container1];
    int repeat2_minutes = selected_hours[container2] * 60 + selected_minutes[container2];
    
    // Check for exact time collision (within 5 minute window)
    if(abs(start1_minutes - start2_minutes) <= 5) {
        return true;
    }
    
    // Check if doses will collide throughout the day
    for(int time1 = start1_minutes; time1 < 1440; time1 += repeat1_minutes) {
        for(int time2 = start2_minutes; time2 < 1440; time2 += repeat2_minutes) {
            if(abs(time1 - time2) <= 5) { // Within 5 minutes
                return true;
            }
        }
    }
    
    return false;
}

bool validate_repeat_interval(int container_idx) {
    int repeat_minutes = selected_hours[container_idx] * 60 + selected_minutes[container_idx];
    
    // Check if repeat interval is too short (less than 30 minutes)
    if(repeat_minutes < 30) {
        char msg[150];
        snprintf(msg, sizeof(msg), 
                 "Container %d: Repeat interval too short (%dh %02dm). Minimum is 30 minutes.",
                 container_idx + 1, selected_hours[container_idx], selected_minutes[container_idx]);
        add_validation_error(msg, container_idx, false);
        return false;
    }
    
    // Warn if repeat interval is very frequent (less than 2 hours)
    if(repeat_minutes < 120) {
        char msg[150];
        snprintf(msg, sizeof(msg), 
                 "Container %d: Very frequent dosing (%dh %02dm). Please verify this is correct.",
                 container_idx + 1, selected_hours[container_idx], selected_minutes[container_idx]);
        add_validation_error(msg, container_idx, true);
    }
    
    // Warn if repeat interval is very long (more than 12 hours)
    if(repeat_minutes > 720) {
        char msg[150];
        snprintf(msg, sizeof(msg), 
                 "Container %d: Long interval between doses (%dh %02dm). Only 1-2 doses per day.",
                 container_idx + 1, selected_hours[container_idx], selected_minutes[container_idx]);
        add_validation_error(msg, container_idx, true);
    }
    
    return true;
}

bool validate_daily_dose_count(int container_idx) {
    int repeat_minutes = selected_hours[container_idx] * 60 + selected_minutes[container_idx];
    int doses_per_day = 1440 / repeat_minutes; // 1440 minutes in a day
    
    // Warn if more than 6 doses per day
    if(doses_per_day > 6) {
        char msg[150];
        snprintf(msg, sizeof(msg), 
                 "Container %d: Approximately %d doses per day. This is very frequent!",
                 container_idx + 1, doses_per_day);
        add_validation_error(msg, container_idx, true);
    }
    
    // Warn if only 1 dose per day
    if(doses_per_day == 1) {
        char msg[150];
        snprintf(msg, sizeof(msg), 
                 "Container %d: Only 1 dose per day scheduled.",
                 container_idx + 1);
        add_validation_error(msg, container_idx, true);
    }
    
    return true;
}

bool validate_high_quantity(int container_idx) {
    if(pill_quantities[container_idx] >= 5) {
        char msg[150];
        snprintf(msg, sizeof(msg), 
                 "Container %d: High pill quantity (%d pills). Please verify this is correct.",
                 container_idx + 1, pill_quantities[container_idx]);
        add_validation_error(msg, container_idx, true);
        return false; // This is a warning, not a critical error
    }
    return true;
}

bool validate_same_medicine_multiple_containers() {
    for(int i = 0; i < NUM_CONTAINERS - 1; i++) {
        if(!container_configured[i]) continue;
        
        for(int j = i + 1; j < NUM_CONTAINERS; j++) {
            if(!container_configured[j]) continue;
            
            // Case-insensitive comparison
            char med1[50], med2[50];
            strncpy(med1, selected_medicines[i], 49);
            strncpy(med2, selected_medicines[j], 49);
            med1[49] = '\0';
            med2[49] = '\0';
            to_lowercase(med1);
            to_lowercase(med2);
            
            if(strcmp(med1, med2) == 0) {
                char msg[150];
                snprintf(msg, sizeof(msg), 
                         "Containers %d & %d: Same medicine '%s' in multiple containers. Is this intentional?",
                         i + 1, j + 1, selected_medicines[i]);
                add_validation_error(msg, i, true);
            }
        }
    }
    return true;
}

bool validate_scheduling_conflicts() {
    bool has_conflicts = false;
    
    for(int i = 0; i < NUM_CONTAINERS - 1; i++) {
        if(!container_configured[i]) continue;
        
        for(int j = i + 1; j < NUM_CONTAINERS; j++) {
            if(!container_configured[j]) continue;
            
            if(check_time_overlap(i, j)) {
                char msg[150];
                snprintf(msg, sizeof(msg), 
                         "Containers %d & %d: Dosing schedules may overlap on shared days!",
                         i + 1, j + 1);
                add_validation_error(msg, i, true);
                has_conflicts = true;
            }
        }
    }
    
    return !has_conflicts; // Return false if conflicts found
}

bool validate_all_configurations() {
    // Check available memory first
    if(ESP.getFreeHeap() < 25000) {
        Serial.println("WARNING: Low memory for validation!");
        emergency_memory_cleanup();
    }
    
    clear_validation_errors();
    
    bool all_valid = true;
    int configured_count = 0;
    
    Serial.println("=== VALIDATING CONFIGURATION ===");
    
    // Check if at least one container is configured
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        if(container_configured[i]) {
            configured_count++;
        }
    }
    
    if(configured_count == 0) {
        add_validation_error("No containers configured! Please configure at least one.", -1, false);
        return false;
    }
    
    // Validate each configured container
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        if(!container_configured[i]) continue;
        
        // Validate medicine name
        if(strlen(selected_medicines[i]) == 0) {
            char msg[150];
            snprintf(msg, sizeof(msg), "Container %d: No medicine selected!", i + 1);
            add_validation_error(msg, i, false);
            all_valid = false;
        }
        
        // Validate quantity
        if(pill_quantities[i] < 1) {
            char msg[150];
            snprintf(msg, sizeof(msg), "Container %d: Invalid quantity (%d pills)!", i + 1, pill_quantities[i]);
            add_validation_error(msg, i, false);
            all_valid = false;
        }
        
        // Validate days selection
        bool has_day = false;
        for(int d = 0; d < 7; d++) {
            if(selected_days[i][d]) {
                has_day = true;
                break;
            }
        }
        if(!has_day) {
            char msg[150];
            snprintf(msg, sizeof(msg), "Container %d: No days selected!", i + 1);
            add_validation_error(msg, i, false);
            all_valid = false;
        }
        
        // Validate repeat interval
        if(!validate_repeat_interval(i)) {
            all_valid = false;
        }
        
        // Check daily dose count (warnings only)
        validate_daily_dose_count(i);
        
        // Check high quantity (warning only)
        validate_high_quantity(i);
    }
    
    // Cross-container validations (warnings only)
    validate_same_medicine_multiple_containers();
    validate_scheduling_conflicts();
    
    Serial.printf("Validation complete: %d errors/warnings found\n", validation_error_count);
    for(int i = 0; i < validation_error_count; i++) {
        Serial.printf("%s: %s\n", 
                      validation_errors[i].is_warning ? "WARNING" : "ERROR",
                      validation_errors[i].message);
    }
    Serial.println("================================");
    
    return all_valid;
}

void show_validation_errors_dialog() {
    // Emergency memory cleanup before creating dialog
    emergency_memory_cleanup();
    
    lv_obj_t* validation_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(validation_dialog, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_pos(validation_dialog, 0, 0);
    lv_obj_set_style_bg_color(validation_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(validation_dialog, LV_OPA_60, 0);
    lv_obj_clear_flag(validation_dialog, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* dialog_box = lv_obj_create(validation_dialog);
    lv_obj_set_size(dialog_box, 700, 480);
    lv_obj_center(dialog_box);
    lv_obj_set_style_bg_color(dialog_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(dialog_box, 4, 0);
    lv_obj_set_style_border_color(dialog_box, lv_color_hex(0xFF9800), 0);
    lv_obj_set_style_radius(dialog_box, 20, 0);
    lv_obj_clear_flag(dialog_box, LV_OBJ_FLAG_SCROLLABLE);
    
    // Title
    lv_obj_t* title = lv_label_create(dialog_box);
    lv_label_set_text(title, LV_SYMBOL_WARNING " Issues Found");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFF9800), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // Create single scrollable text area instead of multiple cards
    lv_obj_t* text_area = lv_textarea_create(dialog_box);
    lv_obj_set_size(text_area, 660, 300);
    lv_obj_align(text_area, LV_ALIGN_TOP_MID, 0, 75);
    lv_textarea_set_cursor_click_pos(text_area, false);
    lv_obj_set_style_text_font(text_area, &lv_font_montserrat_18, 0);
    lv_obj_set_style_bg_color(text_area, lv_color_hex(0xFFFBF0), 0);
    lv_obj_set_style_border_width(text_area, 2, 0);
    lv_obj_set_style_border_color(text_area, lv_color_hex(0xDDDDDD), 0);
    lv_obj_add_state(text_area, LV_STATE_DISABLED); // Make read-only
    
    // Build error message string
    char error_text[500] = "";
    char temp[120];
    
    for(int i = 0; i < validation_error_count && i < 4; i++) { // Limit to 4 messages
        if(validation_errors[i].is_warning) {
            snprintf(temp, sizeof(temp), "⚠️ %s\n\n", validation_errors[i].message);
        } else {
            snprintf(temp, sizeof(temp), "❌ %s\n\n", validation_errors[i].message);
        }
        strncat(error_text, temp, sizeof(error_text) - strlen(error_text) - 1);
    }
    
    if(validation_error_count > 4) {
        snprintf(temp, sizeof(temp), "\n...and %d more issue(s)", validation_error_count - 4);
        strncat(error_text, temp, sizeof(error_text) - strlen(error_text) - 1);
    }
    
    lv_textarea_set_text(text_area, error_text);
    
    // Single OK button
    lv_obj_t* ok_btn = lv_btn_create(dialog_box);
    lv_obj_set_size(ok_btn, 250, 65);
    lv_obj_align(ok_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(ok_btn, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(ok_btn, 15, 0);
    senior_simple_button_feedback(ok_btn);
    lv_obj_set_user_data(ok_btn, validation_dialog);
    
    lv_obj_add_event_cb(ok_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            lv_obj_t* dialog = (lv_obj_t*)lv_obj_get_user_data(lv_event_get_target_obj(e));
            if(dialog != NULL) {
                lv_obj_del(dialog);
            }
            emergency_memory_cleanup();
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* ok_label = lv_label_create(ok_btn);
    lv_label_set_text(ok_label, "OK, I'll Fix This");
    lv_obj_set_style_text_font(ok_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(ok_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(ok_label);
    
    Serial.printf("Validation dialog created. Free heap: %d\n", ESP.getFreeHeap());
}
// ===== CONFIRMATION DIALOG =====
void show_confirmation_dialog() {
    // ===== RUN VALIDATION FIRST (unless bypassed) =====
    if(!skip_validation) {
        if(!validate_all_configurations()) {
            Serial.println("Validation failed - showing errors");
            show_validation_errors_dialog();
            skip_validation = false; // Reset flag
            return;
        }
        
        // ===== SHOW WARNINGS IF ANY (BUT ALLOW TO PROCEED) =====
        if(validation_error_count > 0) {
            Serial.printf("Found %d warnings - showing to user\n", validation_error_count);
            
            // Emergency cleanup
            emergency_memory_cleanup();
            
            // Create simpler warning dialog
            lv_obj_t* warning_dialog = lv_obj_create(lv_scr_act());
            lv_obj_set_size(warning_dialog, LV_HOR_RES, LV_VER_RES);
            lv_obj_set_pos(warning_dialog, 0, 0);
            lv_obj_set_style_bg_color(warning_dialog, lv_color_hex(0x000000), 0);
            lv_obj_set_style_bg_opa(warning_dialog, LV_OPA_60, 0);
            lv_obj_clear_flag(warning_dialog, LV_OBJ_FLAG_SCROLLABLE);
            
            lv_obj_t* dialog_box = lv_obj_create(warning_dialog);
            lv_obj_set_size(dialog_box, 650, 500);
            lv_obj_center(dialog_box);
            lv_obj_set_style_bg_color(dialog_box, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_width(dialog_box, 4, 0);
            lv_obj_set_style_border_color(dialog_box, lv_color_hex(0xFF9800), 0);
            lv_obj_set_style_radius(dialog_box, 20, 0);
            lv_obj_clear_flag(dialog_box, LV_OBJ_FLAG_SCROLLABLE);
            
            lv_obj_t* title = lv_label_create(dialog_box);
            lv_label_set_text(title, LV_SYMBOL_WARNING " Warnings");
            lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
            lv_obj_set_style_text_color(title, lv_color_hex(0xFF9800), 0);
            lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
            
            // Simple text area for warnings
            lv_obj_t* warning_text = lv_textarea_create(dialog_box);
            lv_obj_set_size(warning_text, 610, 220);
            lv_obj_align(warning_text, LV_ALIGN_TOP_MID, 0, 70);
            lv_obj_add_state(warning_text, LV_STATE_DISABLED);
            lv_obj_set_style_text_font(warning_text, &lv_font_montserrat_16, 0);
            lv_obj_set_style_bg_color(warning_text, lv_color_hex(0xFFFBF0), 0);
            
            // Build warning text
            char warn_text[400] = "Please review:\n\n";
            char temp[100];
            
            for(int i = 0; i < validation_error_count && i < 3; i++) {
                snprintf(temp, sizeof(temp), "• %s\n", validation_errors[i].message);
                if(strlen(warn_text) + strlen(temp) < sizeof(warn_text) - 1) {
                    strcat(warn_text, temp);
                }
            }
            
            if(validation_error_count > 3) {
                snprintf(temp, sizeof(temp), "\n...+%d more", validation_error_count - 3);
                strcat(warn_text, temp);
            }
            
            lv_textarea_set_text(warning_text, warn_text);
            
            // Proceed button
            lv_obj_t* proceed_btn = lv_btn_create(dialog_box);
            lv_obj_set_size(proceed_btn, 270, 60);
            lv_obj_align(proceed_btn, LV_ALIGN_BOTTOM_LEFT, 25, -20);
            lv_obj_set_style_bg_color(proceed_btn, lv_color_hex(0x27AE60), 0);
            lv_obj_set_style_radius(proceed_btn, 12, 0);
            senior_simple_button_feedback(proceed_btn);
            lv_obj_set_user_data(proceed_btn, warning_dialog);
            
            lv_obj_add_event_cb(proceed_btn, [](lv_event_t* e) {
                if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                    lv_obj_t* dialog = (lv_obj_t*)lv_obj_get_user_data(lv_event_get_target_obj(e));
                    if(dialog != NULL) {
                        lv_obj_del(dialog);
                    }
                    emergency_memory_cleanup();
                    
                    // ===== THIS IS THE FIX =====
                    skip_validation = true;  // Set flag to bypass validation
                    show_confirmation_dialog();  // Now it will skip validation
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t* proceed_label = lv_label_create(proceed_btn);
            lv_label_set_text(proceed_label, "Proceed Anyway");
            lv_obj_set_style_text_font(proceed_label, &lv_font_montserrat_20, 0);
            lv_obj_set_style_text_color(proceed_label, lv_color_hex(0xFFFFFF), 0);
            lv_obj_center(proceed_label);
            
            // Back button
            lv_obj_t* back_btn = lv_btn_create(dialog_box);
            lv_obj_set_size(back_btn, 270, 60);
            lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -25, -20);
            lv_obj_set_style_bg_color(back_btn, lv_color_hex(0xE74C3C), 0);
            lv_obj_set_style_radius(back_btn, 12, 0);
            senior_simple_button_feedback(back_btn);
            lv_obj_set_user_data(back_btn, warning_dialog);
            
            lv_obj_add_event_cb(back_btn, [](lv_event_t* e) {
                if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                    lv_obj_t* dialog = (lv_obj_t*)lv_obj_get_user_data(lv_event_get_target_obj(e));
                    if(dialog != NULL) {
                        lv_obj_del(dialog);
                    }
                    emergency_memory_cleanup();
                    skip_validation = false; // Reset flag
                }
            }, LV_EVENT_CLICKED, NULL);
            
            lv_obj_t* back_label = lv_label_create(back_btn);
            lv_label_set_text(back_label, "Go Back & Fix");
            lv_obj_set_style_text_font(back_label, &lv_font_montserrat_20, 0);
            lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
            lv_obj_center(back_label);
            
            return;
        }
    }
    
    // Reset skip flag after use
    skip_validation = false;
    
    // ===== NO ERRORS OR WARNINGS - SHOW FINAL CONFIRMATION =====
    confirmation_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(confirmation_dialog, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_pos(confirmation_dialog, 0, 0);
    lv_obj_set_style_bg_color(confirmation_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(confirmation_dialog, LV_OPA_50, 0);
    lv_obj_clear_flag(confirmation_dialog, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* dialog_box = lv_obj_create(confirmation_dialog);
    lv_obj_set_size(dialog_box, 600, 320);
    lv_obj_center(dialog_box);
    lv_obj_set_style_bg_color(dialog_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(dialog_box, 4, 0);
    lv_obj_set_style_border_color(dialog_box, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(dialog_box, 20, 0);
    lv_obj_clear_flag(dialog_box, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* question_label = lv_label_create(dialog_box);
    lv_label_set_text(question_label, "✓ Ready to Save");
    lv_obj_set_style_text_font(question_label, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(question_label, lv_color_hex(0x27AE60), 0);
    lv_obj_align(question_label, LV_ALIGN_TOP_MID, 0, 25);
    
    lv_obj_t* message_label = lv_label_create(dialog_box);
    lv_label_set_text(message_label, "Configuration looks good!\n\nSave and start schedule?");
    lv_obj_set_style_text_font(message_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(message_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(message_label, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(message_label, LV_ALIGN_CENTER, 0, -15);
    lv_obj_set_width(message_label, 550);
    
    lv_obj_t* yes_btn = lv_btn_create(dialog_box);
    lv_obj_set_size(yes_btn, 220, 70);
    lv_obj_align(yes_btn, LV_ALIGN_BOTTOM_LEFT, 50, -25);
    lv_obj_set_style_bg_color(yes_btn, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(yes_btn, 15, 0);
    senior_simple_button_feedback(yes_btn);
    
    lv_obj_add_event_cb(yes_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("=== FINAL CONFIGURATION CONFIRMED ===");
            
            lv_obj_del(confirmation_dialog);
            confirmation_dialog = NULL;
            
            skip_validation = false; // Reset flag
            
            saveConfiguration();
            
            show_loading("Finalizing configuration...");
            
            lv_timer_create([](lv_timer_t* timer) {
                hide_loading(NULL);
                initialize_medication_schedules();
                load_schedule_screen();
                lv_timer_del(timer);
            }, 1000, NULL);
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* yes_label = lv_label_create(yes_btn);
    lv_label_set_text(yes_label, "YES, SAVE");
    lv_obj_set_style_text_font(yes_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(yes_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(yes_label);
    
    lv_obj_t* no_btn = lv_btn_create(dialog_box);
    lv_obj_set_size(no_btn, 220, 70);
    lv_obj_align(no_btn, LV_ALIGN_BOTTOM_RIGHT, -50, -25);
    lv_obj_set_style_bg_color(no_btn, lv_color_hex(0xE74C3C), 0);
    lv_obj_set_style_radius(no_btn, 15, 0);
    senior_simple_button_feedback(no_btn);
    
    lv_obj_add_event_cb(no_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("Save cancelled - returning to summary");
            lv_obj_del(confirmation_dialog);
            confirmation_dialog = NULL;
            skip_validation = false; // Reset flag
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* no_label = lv_label_create(no_btn);
    lv_label_set_text(no_label, "CANCEL");
    lv_obj_set_style_text_font(no_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(no_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(no_label);
}



// ===== BACK CONFIRMATION DIALOG =====

void show_back_confirmation(lv_obj_t* destination_screen) {
    back_confirmation_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(back_confirmation_dialog, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_pos(back_confirmation_dialog, 0, 0);
    lv_obj_set_style_bg_color(back_confirmation_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(back_confirmation_dialog, LV_OPA_50, 0);
    lv_obj_clear_flag(back_confirmation_dialog, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* dialog_box = lv_obj_create(back_confirmation_dialog);
    lv_obj_set_size(dialog_box, 600, 300);
    lv_obj_center(dialog_box);
    lv_obj_set_style_bg_color(dialog_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(dialog_box, 4, 0);
    lv_obj_set_style_border_color(dialog_box, lv_color_hex(0xFF9800), 0);
    lv_obj_set_style_radius(dialog_box, 20, 0);
    lv_obj_clear_flag(dialog_box, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* warning_label = lv_label_create(dialog_box);
    lv_label_set_text(warning_label, LV_SYMBOL_WARNING " Go Back?");
    lv_obj_set_style_text_font(warning_label, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(warning_label, lv_color_hex(0xFF9800), 0);
    lv_obj_align(warning_label, LV_ALIGN_TOP_MID, 0, 25);
    
    lv_obj_t* message_label = lv_label_create(dialog_box);
    lv_label_set_text(message_label, "Are you sure you want to go back?\nAny unsaved progress will be lost.");
    lv_obj_set_style_text_font(message_label, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_align(message_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(message_label, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(message_label, LV_ALIGN_CENTER, 0, -5);
    lv_obj_set_width(message_label, 550);
    
    lv_obj_t* yes_btn = lv_btn_create(dialog_box);
    lv_obj_set_size(yes_btn, 200, 75);
    lv_obj_align(yes_btn, LV_ALIGN_BOTTOM_LEFT, 50, -20);
    lv_obj_set_style_bg_color(yes_btn, lv_color_hex(0xE74C3C), 0);
    lv_obj_set_style_radius(yes_btn, 15, 0);
    lv_obj_set_user_data(yes_btn, destination_screen);
    
    lv_obj_add_event_cb(yes_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            lv_obj_t* btn = lv_event_get_target_obj(e);
            lv_obj_t* dest = (lv_obj_t*)lv_obj_get_user_data(btn);
            
            Serial.println("Back confirmed - navigating");
            
            lv_obj_del(back_confirmation_dialog);
            back_confirmation_dialog = NULL;
            
            senior_safe_load_screen(dest, "Going back...");
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* yes_label = lv_label_create(yes_btn);
    lv_label_set_text(yes_label, "YES");
    lv_obj_set_style_text_font(yes_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(yes_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(yes_label);
    
    lv_obj_t* no_btn = lv_btn_create(dialog_box);
    lv_obj_set_size(no_btn, 200, 75);
    lv_obj_align(no_btn, LV_ALIGN_BOTTOM_RIGHT, -50, -20);
    lv_obj_set_style_bg_color(no_btn, lv_color_hex(0x27AE60), 0);
    lv_obj_set_style_radius(no_btn, 15, 0);
    
    lv_obj_add_event_cb(no_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("Back cancelled - staying on current screen");
            lv_obj_del(back_confirmation_dialog);
            back_confirmation_dialog = NULL;
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* no_label = lv_label_create(no_btn);
    lv_label_set_text(no_label, "NO");
    lv_obj_set_style_text_font(no_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(no_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(no_label);
}

// ===== UPDATE PILL CONTAINER BUTTONS =====

void update_pill_container_buttons() {
    lv_obj_t* containers[] = {
        objects.pill_btn_1,
        objects.pill_btn_2,
        objects.pill_btn_3,
        objects.pill_btn_4,
        objects.pill_btn_5
    };
    
    const char* container_numbers[] = {"1", "2", "3", "4", "5"};
    
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        // First, ensure the number label exists and is correct
        bool number_label_exists = false;
        uint32_t child_count = lv_obj_get_child_count(containers[i]);
        
        // Look for existing number label
        for(uint32_t j = 0; j < child_count; j++) {
            lv_obj_t* child = lv_obj_get_child(containers[i], j);
            if(lv_obj_check_type(child, &lv_label_class)) {
                number_label_exists = true;
                // Update the text to just the number
                lv_label_set_text(child, container_numbers[i]);
                break;
            }
        }
        
        // If no number label found, create one
        if (!number_label_exists) {
            lv_obj_t* number_label = lv_label_create(containers[i]);
            lv_label_set_text(number_label, container_numbers[i]);
            lv_obj_set_style_text_font(number_label, &lv_font_montserrat_32, 0);
            lv_obj_set_style_text_align(number_label, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_center(number_label);
        }
        
        if(container_configured[i]) {
            // Gray out configured containers
            lv_obj_set_style_bg_color(containers[i], lv_color_hex(0xCCCCCC), 0);
            lv_obj_set_style_border_color(containers[i], lv_color_hex(0x999999), 0);
            lv_obj_set_style_border_width(containers[i], 3, 0);
            
            // Set number label color to dark gray
            for(uint32_t j = 0; j < child_count; j++) {
                lv_obj_t* child = lv_obj_get_child(containers[i], j);
                if(lv_obj_check_type(child, &lv_label_class)) {
                    lv_obj_set_style_text_color(child, lv_color_hex(0x444444), 0);
                    break;
                }
            }
            
        } else {
            // Reset to original style for unconfigured containers
            lv_obj_set_style_bg_color(containers[i], lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_style_border_color(containers[i], lv_color_hex(0x2C3E50), 0);
            lv_obj_set_style_border_width(containers[i], 3, 0);
            
            // Set number label color to black
            for(uint32_t j = 0; j < child_count; j++) {
                lv_obj_t* child = lv_obj_get_child(containers[i], j);
                if(lv_obj_check_type(child, &lv_label_class)) {
                    lv_obj_set_style_text_color(child, lv_color_hex(0x000000), 0);
                    break;
                }
            }
        }
    }
}

// Helper functions
void disable_button(lv_obj_t* btn) {
    lv_obj_add_state(btn, LV_STATE_DISABLED);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xBDC3C7), 0);
}

void enable_button(lv_obj_t* btn) {
    lv_obj_clear_state(btn, LV_STATE_DISABLED);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x27AE60), 0);
}

void check_start_time_button_state() {
    if (start_time_next_btn == NULL) return;
    
    int selected_hour = lv_roller_get_selected(start_hour_roller);
    int selected_minute = lv_roller_get_selected(start_minute_roller);
    
    if (selected_hour == 0 && selected_minute == 0) {
        disable_button(start_time_next_btn);
    } else {
        enable_button(start_time_next_btn);
    }
}

void check_repeat_time_button_state() {
    if (repeat_time_next_btn == NULL) return;
    
    int selected_hour = lv_roller_get_selected(hour_roller);
    int selected_minute = lv_roller_get_selected(minute_roller);
    
    if (selected_hour == 0 && selected_minute == 0) {
        disable_button(repeat_time_next_btn);
    } else {
        enable_button(repeat_time_next_btn);
    }
}

// Add this function for configured container feedback
void configured_container_feedback(lv_obj_t* container, int container_num) {
    Serial.printf("Showing feedback for configured container %d\n", container_num + 1);
    
    // Visual feedback: quick flash
    lv_obj_set_style_bg_color(container, lv_color_hex(0x999999), 0);
    lv_obj_set_style_border_color(container, lv_color_hex(0x666666), 0);
    
    // Add subtle shake animation for more prominent feedback
    if(senior_settings.enable_animations) {
        shake_animation(container);
    }
    
    // Create a timer to reset the color after a short delay
    lv_timer_t* feedback_timer = lv_timer_create([](lv_timer_t* timer) {
        if(timer && timer->user_data) {
            lv_obj_t* cont = (lv_obj_t*)timer->user_data;
            lv_obj_set_style_bg_color(cont, lv_color_hex(0xCCCCCC), 0);
            lv_obj_set_style_border_color(cont, lv_color_hex(0x999999), 0);
        }
        if(timer) {
            lv_timer_del(timer);
        }
    }, 300, container);
    
    if(feedback_timer) {
        lv_timer_set_repeat_count(feedback_timer, 1);
    }
    
    // Show toast message
    char message[100];
    snprintf(message, sizeof(message), "Container %d is already configured\nEdit from Summary screen", container_num + 1);
    show_toast(message, TOAST_INFO);
    
    Serial.printf("Feedback provided for container %d\n", container_num + 1);
}

void emergency_memory_cleanup() {
    Serial.println("=== EMERGENCY MEMORY CLEANUP ===");
    
    // Clean up temporary screens
    if(keyboard != NULL) {
        lv_obj_del(keyboard);
        keyboard = NULL;
    }
    
    // Force LVGL garbage collection
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(NULL);
    
    Serial.printf("Emergency cleanup done. Heap: %d\n", ESP.getFreeHeap());
}

void enhanced_memory_cleanup() {
    Serial.println("=== ENHANCED MEMORY CLEANUP ===");
    
    // Clean up temporary screens and objects
    if(keyboard != NULL) {
        lv_obj_del(keyboard);
        keyboard = NULL;
    }
    
    if(toast_container != NULL) {
        lv_obj_del(toast_container);
        toast_container = NULL;
    }
    
    if(loading_overlay != NULL) {
        lv_obj_del(loading_overlay);
        loading_overlay = NULL;
    }
    
    // Force LVGL garbage collection
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(NULL);
    
    // Call LVGL memory defragmentation if available
    #if LV_USE_MEM_MONITOR
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    Serial.printf("Memory after cleanup - Free: %d, Used: %d, Frag: %d%%\n", 
                  mon.free_size, mon.used_size, mon.frag_pct);
    #endif
    
    Serial.printf("Enhanced cleanup done. Heap: %d\n", ESP.getFreeHeap());
}

// ===== PERSISTENT STORAGE FUNCTIONS =====

void saveConfiguration() {
    Serial.println("=== SAVING CONFIGURATION ===");
    
    prefs.begin("medreminder", false);  // "medreminder" = namespace, false = read/write mode
    
    // Save number of configured containers
    int configured_count = 0;
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        if(container_configured[i]) configured_count++;
    }
    prefs.putInt("config_count", configured_count);
    Serial.printf("Configured containers: %d\n", configured_count);
    
    // Save each container's configuration
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        String prefix = "c" + String(i) + "_";  // "c0_", "c1_", etc.
        
        // Save configuration status
        prefs.putBool((prefix + "cfg").c_str(), container_configured[i]);
        
        if(container_configured[i]) {
            // Save medicine name
            prefs.putString((prefix + "med").c_str(), selected_medicines[i]);
            
            // Save quantity
            prefs.putInt((prefix + "qty").c_str(), pill_quantities[i]);
            
            // Save start time (12-hour format)
            prefs.putInt((prefix + "hour12").c_str(), start_hours_12[i]);
            prefs.putInt((prefix + "min").c_str(), start_minutes[i]);
            prefs.putInt((prefix + "ampm").c_str(), start_ampm[i]);
            
            // Save repeat time
            prefs.putInt((prefix + "rh").c_str(), selected_hours[i]);
            prefs.putInt((prefix + "rm").c_str(), selected_minutes[i]);
            
            // Save days selection (pack into single int for efficiency)
            int days_packed = 0;
            for(int d = 0; d < 7; d++) {
                if(selected_days[i][d]) {
                    days_packed |= (1 << d);  // Set bit d if day is selected
                }
            }
            prefs.putInt((prefix + "days").c_str(), days_packed);
            
            Serial.printf("✓ Saved Container %d: %s, %d pills, Start: %02d:%02d %s, Repeat: %02d:%02d, Days: 0x%02X\n",
                         i + 1, 
                         selected_medicines[i], 
                         pill_quantities[i],
                         start_hours_12[i], 
                         start_minutes[i],
                         start_ampm[i] == 0 ? "AM" : "PM",
                         selected_hours[i], 
                         selected_minutes[i],
                         days_packed);
        }
    }
    
    // Save custom medicines
    prefs.putInt("custom_count", custom_medicine_count);
    for(int i = 0; i < custom_medicine_count; i++) {
        String key = "custom" + String(i);
        prefs.putString(key.c_str(), custom_medicines[i]);
    }
    
    prefs.end();
    
    Serial.println("=== CONFIGURATION SAVED SUCCESSFULLY ===");
    show_toast("Settings saved to memory", TOAST_SUCCESS);
}

void loadConfiguration() {
    Serial.println("=== LOADING SAVED CONFIGURATION ===");
    
    prefs.begin("medreminder", true);  // true = read-only mode
    
    // Check if any saved config exists
    int config_count = prefs.getInt("config_count", 0);
    
    if(config_count == 0) {
        Serial.println("No saved configuration found - starting fresh");
        prefs.end();
        return;
    }
    
    Serial.printf("Found %d configured containers\n", config_count);
    
    // Load each container's configuration
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        String prefix = "c" + String(i) + "_";
        
        // Check if this container was configured
        container_configured[i] = prefs.getBool((prefix + "cfg").c_str(), false);
        
        if(container_configured[i]) {
            // Load medicine name
            String med = prefs.getString((prefix + "med").c_str(), "");
            strncpy(selected_medicines[i], med.c_str(), sizeof(selected_medicines[i]) - 1);
            selected_medicines[i][49] = '\0';
            
            // Load quantity
            pill_quantities[i] = prefs.getInt((prefix + "qty").c_str(), 0);
            
            // Load start time (12-hour format)
            start_hours_12[i] = prefs.getInt((prefix + "hour12").c_str(), 0);
            start_minutes[i] = prefs.getInt((prefix + "min").c_str(), 0);
            start_ampm[i] = prefs.getInt((prefix + "ampm").c_str(), 0);
            
            // Load repeat time
            selected_hours[i] = prefs.getInt((prefix + "rh").c_str(), 0);
            selected_minutes[i] = prefs.getInt((prefix + "rm").c_str(), 0);
            
            // Load days selection (unpack from single int)
            int days_packed = prefs.getInt((prefix + "days").c_str(), 0);
            for(int d = 0; d < 7; d++) {
                selected_days[i][d] = (days_packed & (1 << d)) != 0;
            }
            
            Serial.printf("✓ Loaded Container %d: %s, %d pills, Start: %02d:%02d %s, Repeat: %02d:%02d\n",
                         i + 1,
                         selected_medicines[i],
                         pill_quantities[i],
                         start_hours_12[i],
                         start_minutes[i],
                         start_ampm[i] == 0 ? "AM" : "PM",
                         selected_hours[i],
                         selected_minutes[i]);
        }
    }
    
    // Load custom medicines
    custom_medicine_count = prefs.getInt("custom_count", 0);
    for(int i = 0; i < custom_medicine_count; i++) {
        String key = "custom" + String(i);
        String med = prefs.getString(key.c_str(), "");
        strncpy(custom_medicines[i], med.c_str(), sizeof(custom_medicines[i]) - 1);
        custom_medicines[i][49] = '\0';
        Serial.printf("✓ Loaded custom medicine: %s\n", custom_medicines[i]);
    }
    
    prefs.end();
    
    settings_loaded = true;
    Serial.println("=== CONFIGURATION LOADED SUCCESSFULLY ===");
    
    // Load SMS settings
    loadSMSConfiguration();
}

void clearAllSettings() {
    Serial.println("=== CLEARING ALL SETTINGS ===");
    
    prefs.begin("medreminder", false);
    prefs.clear();  // Wipe everything in this namespace
    prefs.end();
    
    // Reset all variables to defaults
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        container_configured[i] = false;
        selected_medicines[i][0] = '\0';
        pill_quantities[i] = 0;
        start_hours_12[i] = 0;
        start_minutes[i] = 0;
        start_ampm[i] = 0;
        selected_hours[i] = 0;
        selected_minutes[i] = 0;
        
        for(int d = 0; d < 7; d++) {
            selected_days[i][d] = false;
        }
    }
    
    custom_medicine_count = 0;
    settings_loaded = false;
    schedules_initialized = false;
    
    Serial.println("All settings cleared!");
    show_toast("Factory reset complete", TOAST_SUCCESS);

    custom_medicine_count = 0;
    settings_loaded = false;
    schedules_initialized = false;
    
    // ===== ADD THIS: Clear history =====
    for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
        medication_history[i].is_valid = false;
    }
    history_count = 0;
    // ===================================
    
    Serial.println("All settings cleared!");
    show_toast("Factory reset complete", TOAST_SUCCESS);
}

void show_settings_dialog() {
    settings_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(settings_dialog, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_pos(settings_dialog, 0, 0);
    lv_obj_set_style_bg_color(settings_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(settings_dialog, LV_OPA_50, 0);
    lv_obj_clear_flag(settings_dialog, LV_OBJ_FLAG_SCROLLABLE);
    
    // Main dialog box - NOT scrollable
    lv_obj_t* dialog_box = lv_obj_create(settings_dialog);
    lv_obj_set_size(dialog_box, 700, 500);
    lv_obj_center(dialog_box);
    lv_obj_set_style_bg_color(dialog_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(dialog_box, 4, 0);
    lv_obj_set_style_border_color(dialog_box, lv_color_hex(0xFF6B35), 0);
    lv_obj_set_style_radius(dialog_box, 20, 0);
    lv_obj_clear_flag(dialog_box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(dialog_box, 0, 0);
    
    // ===== FIXED HEADER SECTION =====
    lv_obj_t* header = lv_obj_create(dialog_box);
    lv_obj_set_size(header, 700, 100);
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 20, LV_PART_MAIN);
    lv_obj_set_style_radius(header, 0, LV_STATE_DEFAULT);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(header, 15, 0);
    lv_obj_move_to_index(header, -1);
    lv_obj_move_foreground(header);
    lv_obj_add_flag(header, LV_OBJ_FLAG_FLOATING);
        
    // Title
    lv_obj_t* title = lv_label_create(header);
    lv_label_set_text(title, LV_SYMBOL_SETTINGS " Settings");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFF6B35), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    
    // Info text
    lv_obj_t* info = lv_label_create(header);
    lv_label_set_text(info, "Manage your medication settings");
    lv_obj_set_style_text_font(info, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(info, lv_color_hex(0x666666), 0);
    lv_obj_align(info, LV_ALIGN_TOP_MID, 0, 55);
    lv_obj_set_width(info, 650);

    // ===== SCROLLABLE CONTENT AREA =====
    lv_obj_t* scroll_area = lv_obj_create(dialog_box);
    lv_obj_set_size(scroll_area, 700, 310);
    lv_obj_set_pos(scroll_area, 0, 100);
    lv_obj_set_style_bg_color(scroll_area, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(scroll_area, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(scroll_area, 0, 0);
    lv_obj_set_style_pad_all(scroll_area, 20, 0);
    lv_obj_set_style_pad_row(scroll_area, 12, 0);
    lv_obj_set_flex_flow(scroll_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(scroll_area, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // Check if any containers are configured
    int config_count = 0;
    for(int i = 0; i < NUM_CONTAINERS; i++) {
        if(container_configured[i]) config_count++;
    }
    bool has_configured_containers = (config_count > 0);

    // ===== NEW: EDIT SMS NUMBER BUTTON =====
    lv_obj_t* sms_btn = lv_btn_create(scroll_area);
    lv_obj_set_size(sms_btn, 620, 70);
    lv_obj_set_style_radius(sms_btn, 15, 0);
    lv_obj_set_style_shadow_width(sms_btn, 8, 0);
    lv_obj_set_style_shadow_opa(sms_btn, LV_OPA_20, 0);
    lv_obj_set_style_bg_color(sms_btn, lv_color_hex(0x9B59B6), 0); // Purple color
    senior_simple_button_feedback(sms_btn);
    
    lv_obj_add_event_cb(sms_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            if(settings_dialog != NULL) {
                lv_obj_del(settings_dialog);
                settings_dialog = NULL;
            }
            
            // Load the SMS number screen (it will auto-fill if number exists)
            load_sms_number_screen();
        }
    }, LV_EVENT_CLICKED, NULL);

    lv_obj_t* sms_label = lv_label_create(sms_btn);
    
    // Check if SMS number exists
    prefs.begin("medreminder", true);
    String existing_phone = prefs.getString("sms_phone", "");
    prefs.end();
    
    if(existing_phone.length() > 0) {
        // Format the number for display: 0917-123-4567
        char formatted[20];
        if(existing_phone.length() == 11) {
            snprintf(formatted, sizeof(formatted), "%.4s-%.3s-%.4s",
                     existing_phone.c_str(), 
                     existing_phone.c_str() + 4, 
                     existing_phone.c_str() + 7);
            
            char button_text[60];
            snprintf(button_text, sizeof(button_text), LV_SYMBOL_CALL " Edit: %s", formatted);
            lv_label_set_text(sms_label, button_text);
        } else {
            lv_label_set_text(sms_label, LV_SYMBOL_CALL " Edit SMS Number");
        }
    } else {
        lv_label_set_text(sms_label, LV_SYMBOL_CALL " Add SMS Number");
    }
    
    lv_obj_set_style_text_font(sms_label, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(sms_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(sms_label);

    // ===== VIEW MEDICATION HISTORY BUTTON =====
    lv_obj_t* history_btn = lv_btn_create(scroll_area);
    lv_obj_set_size(history_btn, 620, 70);
    lv_obj_set_style_radius(history_btn, 15, 0);
    lv_obj_set_style_shadow_width(history_btn, 8, 0);
    lv_obj_set_style_shadow_opa(history_btn, LV_OPA_20, 0);

    if(has_configured_containers) {
        lv_obj_set_style_bg_color(history_btn, lv_color_hex(0x3498DB), 0);
        senior_simple_button_feedback(history_btn);
        
        lv_obj_add_event_cb(history_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                if(settings_dialog != NULL) {
                    lv_obj_add_flag(settings_dialog, LV_OBJ_FLAG_HIDDEN);
                }
                load_history_screen();
            }
        }, LV_EVENT_CLICKED, NULL);
    } else {
        lv_obj_set_style_bg_color(history_btn, lv_color_hex(0xBDC3C7), 0);
        lv_obj_add_state(history_btn, LV_STATE_DISABLED);
    }

    lv_obj_t* history_label = lv_label_create(history_btn);
    lv_label_set_text(history_label, LV_SYMBOL_LIST " View History");
    lv_obj_set_style_text_font(history_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(history_label, lv_color_hex(has_configured_containers ? 0xFFFFFF : 0x7F8C8D), 0);
    lv_obj_center(history_label);

    // ===== CONFIGURE CONTAINERS BUTTON =====
    lv_obj_t* configure_btn = lv_btn_create(scroll_area);
    lv_obj_set_size(configure_btn, 620, 70);
    lv_obj_set_style_radius(configure_btn, 15, 0);
    lv_obj_set_style_shadow_width(configure_btn, 8, 0);
    lv_obj_set_style_shadow_opa(configure_btn, LV_OPA_20, 0);

    if(has_configured_containers) {
        lv_obj_set_style_bg_color(configure_btn, lv_color_hex(0x27AE60), 0);
        senior_simple_button_feedback(configure_btn);
        
        lv_obj_add_event_cb(configure_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                if(settings_dialog != NULL) {
                    lv_obj_del(settings_dialog);
                    settings_dialog = NULL;
                }
                
                update_pill_container_buttons();
                senior_safe_load_screen(objects.pill_containers, "Loading containers...");
            }
        }, LV_EVENT_CLICKED, NULL);
    } else {
        lv_obj_set_style_bg_color(configure_btn, lv_color_hex(0xBDC3C7), 0);
        lv_obj_add_state(configure_btn, LV_STATE_DISABLED);
    }

    lv_obj_t* configure_label = lv_label_create(configure_btn);
    lv_label_set_text(configure_label, LV_SYMBOL_EDIT " Configure Containers");
    lv_obj_set_style_text_font(configure_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(configure_label, lv_color_hex(has_configured_containers ? 0xFFFFFF : 0x7F8C8D), 0);
    lv_obj_center(configure_label);

    // ===== CLEAR ALL SETTINGS BUTTON =====
    lv_obj_t* clear_btn = lv_btn_create(scroll_area);
    lv_obj_set_size(clear_btn, 620, 70);
    lv_obj_set_style_radius(clear_btn, 15, 0);
    lv_obj_set_style_shadow_width(clear_btn, 8, 0);
    lv_obj_set_style_shadow_opa(clear_btn, LV_OPA_20, 0);

    if(has_configured_containers) {
        lv_obj_set_style_bg_color(clear_btn, lv_color_hex(0xE74C3C), 0);
        senior_simple_button_feedback(clear_btn);
        
        lv_obj_add_event_cb(clear_btn, [](lv_event_t* e) {
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        // Create confirmation dialog overlay
        active_dialog = lv_obj_create(lv_scr_act());
        lv_obj_set_size(active_dialog, LV_HOR_RES, LV_VER_RES);
        lv_obj_set_pos(active_dialog, 0, 0);
        lv_obj_set_style_bg_color(active_dialog, lv_color_hex(0x000000), 0);
        lv_obj_set_style_bg_opa(active_dialog, LV_OPA_60, 0);
        lv_obj_clear_flag(active_dialog, LV_OBJ_FLAG_SCROLLABLE);
        
        // Centered dialog box
        lv_obj_t* confirm_box = lv_obj_create(active_dialog);
        lv_obj_set_size(confirm_box, 600, 350);
        lv_obj_center(confirm_box);  // ← THIS CENTERS IT!
        lv_obj_set_style_bg_color(confirm_box, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(confirm_box, 4, 0);
        lv_obj_set_style_border_color(confirm_box, lv_color_hex(0xE74C3C), 0);
        lv_obj_set_style_radius(confirm_box, 20, 0);
        lv_obj_clear_flag(confirm_box, LV_OBJ_FLAG_SCROLLABLE);
        
        // Warning title
        lv_obj_t* warning_label = lv_label_create(confirm_box);
        lv_label_set_text(warning_label, LV_SYMBOL_WARNING " Clear All Settings?");
        lv_obj_set_style_text_font(warning_label, &lv_font_montserrat_28, 0);
        lv_obj_set_style_text_color(warning_label, lv_color_hex(0xE74C3C), 0);
        lv_obj_align(warning_label, LV_ALIGN_TOP_MID, 0, 25);
        
        // Warning message
        lv_obj_t* message_label = lv_label_create(confirm_box);
        lv_label_set_text(message_label, 
            "This will permanently delete:\n\n"
            "• All configurations\n"
            "• Medication history\n"
            "• Custom medicines\n\n"
            "This cannot be undone!");
        lv_obj_set_style_text_font(message_label, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_align(message_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(message_label, lv_color_hex(0x2C3E50), 0);
        lv_obj_align(message_label, LV_ALIGN_CENTER, 0, -10);
        lv_obj_set_width(message_label, 550);
        
        // YES button (Clear)
        lv_obj_t* yes_btn = lv_btn_create(confirm_box);
        lv_obj_set_size(yes_btn, 220, 70);
        lv_obj_align(yes_btn, LV_ALIGN_BOTTOM_LEFT, 50, -20);
        lv_obj_set_style_bg_color(yes_btn, lv_color_hex(0xE74C3C), 0);
        lv_obj_set_style_radius(yes_btn, 15, 0);
        senior_simple_button_feedback(yes_btn);
        
        lv_obj_add_event_cb(yes_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                clearAllSettings();
                
                if(active_dialog != NULL) {
                    lv_obj_del(active_dialog);
                    active_dialog = NULL;
                }
                
                if(settings_dialog != NULL) {
                    lv_obj_del(settings_dialog);
                    settings_dialog = NULL;
                }
                
                senior_safe_load_screen(objects.main, "Settings cleared...");
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* yes_label = lv_label_create(yes_btn);
        lv_label_set_text(yes_label, "YES, CLEAR");
        lv_obj_set_style_text_font(yes_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(yes_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(yes_label);
        
        // NO button (Cancel)
        lv_obj_t* no_btn = lv_btn_create(confirm_box);
        lv_obj_set_size(no_btn, 220, 70);
        lv_obj_align(no_btn, LV_ALIGN_BOTTOM_RIGHT, -50, -20);
        lv_obj_set_style_bg_color(no_btn, lv_color_hex(0x95A5A6), 0);
        lv_obj_set_style_radius(no_btn, 15, 0);
        senior_simple_button_feedback(no_btn);
        
        lv_obj_add_event_cb(no_btn, [](lv_event_t* e) {
            if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
                if(active_dialog != NULL) {
                    lv_obj_del(active_dialog);
                    active_dialog = NULL;
                }
            }
        }, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t* no_label = lv_label_create(no_btn);
        lv_label_set_text(no_label, "CANCEL");
        lv_obj_set_style_text_font(no_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(no_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(no_label);
    }
}, LV_EVENT_CLICKED, NULL);
    }else {
        // No containers configured - disable button
        lv_obj_set_style_bg_color(clear_btn, lv_color_hex(0xBDC3C7), 0);
        lv_obj_add_state(clear_btn, LV_STATE_DISABLED);
    }

    // Add label to clear button
    lv_obj_t* clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, LV_SYMBOL_TRASH " Clear Settings");
    lv_obj_set_style_text_font(clear_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(clear_label, lv_color_hex(has_configured_containers ? 0xFFFFFF : 0x7F8C8D), 0);
    lv_obj_center(clear_label);

    // ===== CLOSE BUTTON ===== (CREATE THE BUTTON FIRST!)
    lv_obj_t* close_btn = lv_btn_create(dialog_box);
    lv_obj_set_size(close_btn, 620, 65);
    lv_obj_align(close_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_color(close_btn, lv_color_hex(0x95A5A6), 0);
    lv_obj_set_style_radius(close_btn, 15, 0);
    senior_simple_button_feedback(close_btn);

    lv_obj_add_event_cb(close_btn, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            if(settings_dialog != NULL) {
                lv_obj_del(settings_dialog);
                settings_dialog = NULL;
            }
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* close_label = lv_label_create(close_btn);
    lv_label_set_text(close_label, "Close");
    lv_obj_set_style_text_font(close_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(close_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(close_label);
}

void verify_psram_allocations() {
  if(medication_history == nullptr) {
    Serial.println("ERROR: medication_history not allocated!");
    ESP.restart();
  }
  if(validation_errors == nullptr) {
    Serial.println("ERROR: validation_errors not allocated!");
    ESP.restart();
  }
  if(custom_medicines == nullptr) {
    Serial.println("ERROR: custom_medicines not allocated!");
    ESP.restart();
  }
}

// ===== QR CODE SCREEN WITH LIBRARY =====

void draw_qr_code_on_canvas(const char* url) {
    if(qr_canvas == NULL) return;
    
    // Create QR Code
    QRCode qrcode;
    uint8_t qrcodeData[qrcode_getBufferSize(3)]; // Version 3 QR code
    qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, url);
    
    Serial.printf("QR Code generated: %dx%d modules\n", qrcode.size, qrcode.size);
    
    // Clear canvas to white
    lv_canvas_fill_bg(qr_canvas, lv_color_hex(0xFFFFFF), LV_OPA_COVER);
    
    // Calculate scale to fit QR code in canvas (300x300)
    int canvas_size = 300;
    int scale = canvas_size / qrcode.size;
    
    // Draw QR code modules using set_px (pixel by pixel)
    lv_color_t black_color = lv_color_hex(0x000000);
    
    for (uint8_t y = 0; y < qrcode.size; y++) {
        for (uint8_t x = 0; x < qrcode.size; x++) {
            if (qrcode_getModule(&qrcode, x, y)) {
                // Draw black module (scaled) - fill each pixel in the scaled area
                for(int py = 0; py < scale; py++) {
                    for(int px = 0; px < scale; px++) {
                        lv_canvas_set_px(qr_canvas, 
                                        x * scale + px, 
                                        y * scale + py, 
                                        black_color, 
                                        LV_OPA_COVER);
                    }
                }
            }
        }
    }
    
    Serial.println("QR Code drawn successfully!");
}

void create_qr_screen() {
    if(qr_screen != NULL) {
        lv_obj_del(qr_screen);
        qr_screen = NULL;
    }
    
    qr_screen = lv_obj_create(NULL);
    lv_obj_set_size(qr_screen, 800, 480);
    lv_obj_set_style_bg_color(qr_screen, lv_color_hex(0xFFF8DC), 0);
    lv_obj_clear_flag(qr_screen, LV_OBJ_FLAG_SCROLLABLE);
    
    // Back button
    lv_obj_t* back_btn_qr = lv_btn_create(qr_screen);
    lv_obj_set_size(back_btn_qr, 120, 60);
    lv_obj_set_pos(back_btn_qr, 15, 15);
    lv_obj_set_style_bg_color(back_btn_qr, lv_color_hex(0xFF6B35), 0);
    lv_obj_set_style_radius(back_btn_qr, 12, 0);
    senior_simple_button_feedback(back_btn_qr);
    
    lv_obj_add_event_cb(back_btn_qr, [](lv_event_t* e) {
        if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
            Serial.println("QR code back button pressed");
            senior_safe_load_screen(objects.usage_option, "Going back...");
        }
    }, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t* back_label = lv_label_create(back_btn_qr);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT " Back");
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);
    
    // Title
    lv_obj_t* title = lv_label_create(qr_screen);
    lv_label_set_text(title, "📱 Web App Access");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x2C3E50), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);
    
    // Instruction text
    lv_obj_t* instruction = lv_label_create(qr_screen);
    lv_label_set_text(instruction, "Scan this QR code with your phone\nto access the web application");
    lv_obj_set_style_text_font(instruction, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(instruction, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(instruction, lv_color_hex(0x666666), 0);
    lv_obj_align(instruction, LV_ALIGN_TOP_MID, 0, 75);
    lv_obj_set_width(instruction, 700);
    
    // QR Code container
    lv_obj_t* qr_container = lv_obj_create(qr_screen);
    lv_obj_set_size(qr_container, 340, 340);
    lv_obj_align(qr_container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(qr_container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(qr_container, 3, 0);
    lv_obj_set_style_border_color(qr_container, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(qr_container, 15, 0);
    lv_obj_clear_flag(qr_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(qr_container, 20, 0);
    
    // Create canvas for QR code (300x300)
    qr_canvas = lv_canvas_create(qr_container);
    
    // Allocate buffer for canvas in PSRAM
    static lv_color_t* canvas_buf = NULL;
    if(canvas_buf == NULL) {
        canvas_buf = (lv_color_t*)ps_malloc(300 * 300 * sizeof(lv_color_t));
        if(canvas_buf == NULL) {
            Serial.println("ERROR: Failed to allocate canvas buffer!");
            show_toast("Memory error - QR code failed", TOAST_ERROR);
            return;
        }
        Serial.println("✓ Canvas buffer allocated in PSRAM");
    }
    
    lv_canvas_set_buffer(qr_canvas, canvas_buf, 300, 300, LV_COLOR_FORMAT_RGB565);
    lv_obj_center(qr_canvas);
    
    // URL display at bottom
    lv_obj_t* url_container = lv_obj_create(qr_screen);
    lv_obj_set_size(url_container, 600, 60);
    lv_obj_align(url_container, LV_ALIGN_BOTTOM_MID, 0, -15);
    lv_obj_set_style_bg_color(url_container, lv_color_hex(0xE3F2FD), 0);
    lv_obj_set_style_border_width(url_container, 2, 0);
    lv_obj_set_style_border_color(url_container, lv_color_hex(0x3498DB), 0);
    lv_obj_set_style_radius(url_container, 10, 0);
    lv_obj_clear_flag(url_container, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t* url_label = lv_label_create(url_container);
    lv_label_set_text(url_label, "http://172.17.0.15");
    lv_obj_set_style_text_font(url_label, &lv_font_montserrat_22, 0);
    lv_obj_set_style_text_color(url_label, lv_color_hex(0x1976D2), 0);
    lv_obj_center(url_label);
    
    // Generate QR code after a short delay to allow UI to render
    lv_timer_create([](lv_timer_t* timer) {
        draw_qr_code_on_canvas("http://172.17.0.15");
        show_toast("QR code generated!", TOAST_SUCCESS);
        lv_timer_del(timer);
    }, 300, NULL);
}

void load_qr_screen() {
    show_loading("Generating QR code...");
    
    lv_timer_create([](lv_timer_t* timer) {
        hide_loading(NULL);
        create_qr_screen();
        lv_scr_load(qr_screen);
        lv_timer_del(timer);
    }, 500, NULL);
}

  void setup()
{
  String LVGL_Arduino = "Hello Arduino ";
  LVGL_Arduino += String('V') + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();

  Serial.begin(115200);
  Serial.println(LVGL_Arduino);

  // ===== ADD THIS PSRAM ALLOCATION CODE HERE =====
  Serial.println("\n=== INITIALIZING MEMORY ===");
  
  if(psramFound()) {
    Serial.printf("✓ PSRAM Available: %d bytes\n", ESP.getPsramSize());
    
    // Allocate medication history in PSRAM
    medication_history = (MedicationHistoryEntry*)ps_malloc(sizeof(MedicationHistoryEntry) * MAX_HISTORY_ENTRIES);
    if(medication_history != nullptr) {
      memset(medication_history, 0, sizeof(MedicationHistoryEntry) * MAX_HISTORY_ENTRIES);
      for(int i = 0; i < MAX_HISTORY_ENTRIES; i++) {
        medication_history[i].is_valid = false;
      }
      Serial.printf("✓ History allocated: %d entries (%d bytes)\n", 
                    MAX_HISTORY_ENTRIES, 
                    sizeof(MedicationHistoryEntry) * MAX_HISTORY_ENTRIES);
    } else {
      Serial.println("✗ CRITICAL: Failed to allocate history!");
      ESP.restart();
    }
    
    // Allocate validation errors in PSRAM
    validation_errors = (ValidationError*)ps_malloc(sizeof(ValidationError) * MAX_VALIDATION_ERRORS);
    if(validation_errors != nullptr) {
      memset(validation_errors, 0, sizeof(ValidationError) * MAX_VALIDATION_ERRORS);
      Serial.printf("✓ Validation errors allocated: %d entries\n", MAX_VALIDATION_ERRORS);
    } else {
      Serial.println("✗ CRITICAL: Failed to allocate validation errors!");
      ESP.restart();
    }
    
    // Allocate custom medicines in PSRAM
    custom_medicines = (char(*)[50])ps_malloc(sizeof(char[50]) * MAX_CUSTOM_MEDICINES);
    if(custom_medicines != nullptr) {
      memset(custom_medicines, 0, sizeof(char[50]) * MAX_CUSTOM_MEDICINES);
      Serial.printf("✓ Custom medicines allocated: %d entries\n", MAX_CUSTOM_MEDICINES);
    } else {
      Serial.println("✗ CRITICAL: Failed to allocate custom medicines!");
      ESP.restart();
    }
    
    Serial.printf("✓ Total PSRAM used: ~%d bytes\n", 
                  (sizeof(MedicationHistoryEntry) * MAX_HISTORY_ENTRIES) +
                  (sizeof(ValidationError) * MAX_VALIDATION_ERRORS) +
                  (sizeof(char[50]) * MAX_CUSTOM_MEDICINES));
    Serial.printf("✓ PSRAM remaining: %d bytes\n", ESP.getFreePsram());
    Serial.printf("✓ Internal RAM free: %d bytes\n", ESP.getFreeHeap());
    
  } else {
    Serial.println("✗ CRITICAL: No PSRAM found!");
    Serial.println("✗ Device cannot run without PSRAM");
    while(1) { delay(1000); }  // Halt
  }
  
  Serial.println("=== MEMORY INITIALIZED ===\n");
  // ===== END OF PSRAM ALLOCATION =====

  tft.begin();
  tft.setRotation(0);
  tft.setBrightness(255);

  lv_init();
  lv_tick_set_cb((lv_tick_get_cb_t)millis);

#if LV_USE_LOG != 0
  lv_log_register_print_cb(my_print);
#endif

  lv_display_t *disp = lv_display_create(TFT_HOR_RES, TFT_VER_RES);
  lv_display_set_flush_cb(disp, my_disp_flush);
  lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, my_touchpad_read);

  Serial.println("Setup done");

  ui_init();
  
  setup_senior_friendly_animations();
  
  // Load saved configuration
  loadConfiguration();
  
  load_medication_history();
  
  // If settings were loaded, check if we should go directly to schedule screen
  if(settings_loaded) {
      bool any_configured = false;
      for(int i = 0; i < NUM_CONTAINERS; i++) {
          if(container_configured[i]) {
              any_configured = true;
              break;
          }
      }
      
      if(any_configured) {
          Serial.println("✓ Found saved configuration - ready to initialize schedules");
          update_pill_container_buttons();  // Update visual state
      }
  }
  
  // ===== ADD SETTINGS BUTTON TO MAIN SCREEN =====
  settings_btn = lv_btn_create(objects.main);
  lv_obj_set_size(settings_btn, 80, 80);
  lv_obj_align(settings_btn, LV_ALIGN_TOP_RIGHT, -20, 20);
  lv_obj_set_style_bg_color(settings_btn, lv_color_hex(0xFF6B35), 0);
  lv_obj_set_style_radius(settings_btn, 15, 0);
  lv_obj_set_style_border_width(settings_btn, 3, 0);
  lv_obj_set_style_border_color(settings_btn, lv_color_hex(0xE55A2B), 0);
  senior_simple_button_feedback(settings_btn);
  
  lv_obj_add_event_cb(settings_btn, [](lv_event_t* e) {
      if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
          show_settings_dialog();
      }
  }, LV_EVENT_CLICKED, NULL);
  
  lv_obj_t* settings_icon = lv_label_create(settings_btn);
  lv_label_set_text(settings_icon, LV_SYMBOL_SETTINGS);
  lv_obj_set_style_text_font(settings_icon, &lv_font_montserrat_32, 0);
  lv_obj_set_style_text_color(settings_icon, lv_color_hex(0xFFFFFF), 0);
  lv_obj_center(settings_icon);
  // ===== END SETTINGS BUTTON =====

    verify_psram_allocations();

}

void loop()
{
    static uint32_t last_mem_check = 0;
    static uint32_t last_cleanup = 0;
    
    // Check memory every 2 seconds
    if(millis() - last_mem_check > 2000) {
        Serial.printf("Heap: %d bytes free\n", ESP.getFreeHeap());
        last_mem_check = millis();
        
        // Auto-cleanup if memory gets low
        if(ESP.getFreeHeap() < 35000 && millis() - last_cleanup > 10000) {
            Serial.println("Auto-triggering memory cleanup...");
            enhanced_memory_cleanup();
            last_cleanup = millis();
        }
    }
    
    lv_task_handler();
    ui_tick();
    
  lv_obj_t* current_screen = lv_scr_act();
  
  if (current_screen == objects.quantity_container) {
      if (pill_quantities[current_container] == 0) {
          disable_button(objects.next_btn);
      }
  }
  
  if (current_screen == objects.days_selector) {
      bool has_day = false;
      for(int i = 0; i < 7; i++) {
          if(selected_days[current_container][i]) {
              has_day = true;
              break;
          }
      }
      if (!has_day) {
          disable_button(objects.next_btn_1);
      }
  }

  if (current_screen == start_time_screen) {
      check_start_time_button_state();
  }

  if (current_screen == time_picker_screen) {
      check_repeat_time_button_state();
  }

  if (g_eez_event_is_available == true)
  {
    lv_obj_t *obj = lv_event_get_target_obj(&g_eez_event);
    Serial.printf("Received event from obj: %p\n", obj);
    g_eez_event_is_available = false;

    // ===== MAIN SCREEN NAVIGATION =====
    
    if (obj == objects.start_up_btn) {
      senior_safe_load_screen(objects.usage_option, "Loading options...");
    } 
    else if (obj == objects.back_btn) {
      Serial.println("Usage option back button pressed");
      show_back_confirmation(objects.main);
    }
    else if (obj == objects.device_btn) {
      senior_safe_load_screen(objects.sms_page, "Loading SMS setup...");
    } // ===== PHONE BUTTON (QR CODE) =====
    else if (obj == objects.phone_btn) {
        Serial.println("Phone button pressed - loading QR code");
        load_qr_screen();
    }
    else if (obj == objects.no_btn) {
      senior_safe_load_screen(objects.pill_containers, "Loading containers...");
    } 
    else if (obj == objects.back_btn_2) {
      Serial.println("Pill containers back button pressed");
      show_back_confirmation(objects.usage_option);
    }
    
    // ===== SMS PAGE =====
    else if (obj == objects.back_btn_1) {
      Serial.println("SMS page back button pressed");
      show_back_confirmation(objects.usage_option);
    }
    // SMS YES BUTTON - Navigate to phone number entry
    else if (obj == objects.yes_btn) {
      Serial.println("SMS Yes button pressed - loading phone entry");
      load_sms_number_screen();
    }
    
    // ===== PILL CONTAINER SELECTION =====
else if (obj == objects.pill_btn_1) {
    Serial.println("Pill container 1 touched");
    if(!container_configured[0]) {
        Serial.println("Loading medicine screen for container 1");
        load_medicine_screen(0);
    } else {
        configured_container_feedback(objects.pill_btn_1, 0);
    }
}
else if (obj == objects.pill_btn_2) {
    Serial.println("Pill container 2 touched");
    if(!container_configured[1]) {  // ✅ FIXED - check container 1
        Serial.println("Loading medicine screen for container 2");
        load_medicine_screen(1);  // ✅ FIXED - load container 1
    } else {
        configured_container_feedback(objects.pill_btn_2, 1);  // ✅ FIXED
    }
}
else if (obj == objects.pill_btn_3) {
    Serial.println("Pill container 3 touched");
    if(!container_configured[2]) {  // ✅ FIXED - check container 2
        Serial.println("Loading medicine screen for container 3");
        load_medicine_screen(2);  // ✅ FIXED - load container 2
    } else {
        configured_container_feedback(objects.pill_btn_3, 2);  // ✅ FIXED
    }
}
else if (obj == objects.pill_btn_4) {
    Serial.println("Pill container 4 touched");
    if(!container_configured[3]) {  // ✅ FIXED - check container 3
        Serial.println("Loading medicine screen for container 4");
        load_medicine_screen(3);  // ✅ FIXED - load container 3
    } else {
        configured_container_feedback(objects.pill_btn_4, 3);  // ✅ FIXED
    }
}
else if (obj == objects.pill_btn_5) {
    Serial.println("Pill container 5 touched");
    if(!container_configured[4]) {  // ✅ FIXED - check container 4
        Serial.println("Loading medicine screen for container 5");
        load_medicine_screen(4);  // ✅ FIXED - load container 4
    } else {
        configured_container_feedback(objects.pill_btn_5, 4);  // ✅ FIXED
    }
}
    
    
    else if (obj == objects.back_btn_13) {
      Serial.println("Quantity back button pressed");
      show_back_confirmation(medicine_screen);
    }
    
    else if (obj == objects.quantity_container) {
        if (pill_quantities[current_container] == 0) {
            disable_button(objects.next_btn);
        } else {
            enable_button(objects.next_btn);
        }
    }

    else if (obj == objects.plus_button) {
      Serial.println("Plus button pressed");
      if (pill_quantities[current_quantity_container] < 10) {
          pill_quantities[current_quantity_container]++;
          
          char qty_str[16];
          snprintf(qty_str, sizeof(qty_str), "%d", pill_quantities[current_quantity_container]);
          lv_label_set_text(objects.label_number, qty_str);
          
          if (pill_quantities[current_quantity_container] >= 1) {
              enable_button(objects.next_btn);
          }
          
          Serial.printf("Quantity increased to: %d\n", pill_quantities[current_quantity_container]);
      } else {
          show_toast("Maximum quantity reached (10 pills)", TOAST_WARNING);
          shake_animation(objects.label_number);
      }
    }
    
    else if (obj == objects.minus_button) {
      Serial.println("Minus button pressed");
      if (pill_quantities[current_quantity_container] > 0) {
          pill_quantities[current_quantity_container]--;
          
          char qty_str[16];
          snprintf(qty_str, sizeof(qty_str), "%d", pill_quantities[current_quantity_container]);
          lv_label_set_text(objects.label_number, qty_str);
          
          if (pill_quantities[current_quantity_container] == 0) {
              disable_button(objects.next_btn);
          }
          
          Serial.printf("Quantity decreased to: %d\n", pill_quantities[current_quantity_container]);
      } else {
          show_toast("Quantity cannot be less than 0", TOAST_ERROR);
          shake_animation(objects.label_number);
      }
    }
    
    else if (obj == objects.next_btn) {
      if (!validate_quantity()) {
          return;
      }
      
      Serial.printf("Quantity confirmed: %d pills for Container %d (%s)\n", 
                    pill_quantities[current_container], 
                    current_container + 1,
                    selected_medicines[current_container]);
      
      show_toast("Quantity confirmed!", TOAST_SUCCESS);
      senior_safe_load_screen(objects.days_selector, "Loading day selector...");
    }
    
    // ===== DAYS SELECTOR SCREEN =====
    else if (obj == objects.back_btn_14) {
      Serial.println("Days selector back button pressed");
      show_back_confirmation(objects.quantity_container);
    }

    // Day checkbox handlers with validation feedback
    else if (obj == objects.monday_btn) {
        selected_days[current_container][0] = lv_obj_has_state(objects.monday_btn, LV_STATE_CHECKED);
        Serial.printf("Monday %s for Container %d\n", 
                      selected_days[current_container][0] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.tuesday_btn) {
        selected_days[current_container][1] = lv_obj_has_state(objects.tuesday_btn, LV_STATE_CHECKED);
        Serial.printf("Tuesday %s for Container %d\n", 
                      selected_days[current_container][1] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.wednesday_btn) {
        selected_days[current_container][2] = lv_obj_has_state(objects.wednesday_btn, LV_STATE_CHECKED);
        Serial.printf("Wednesday %s for Container %d\n", 
                      selected_days[current_container][2] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.thursday_btn) {
        selected_days[current_container][3] = lv_obj_has_state(objects.thursday_btn, LV_STATE_CHECKED);
        Serial.printf("Thursday %s for Container %d\n", 
                      selected_days[current_container][3] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.friday_btn) {
        selected_days[current_container][4] = lv_obj_has_state(objects.friday_btn, LV_STATE_CHECKED);
        Serial.printf("Friday %s for Container %d\n", 
                      selected_days[current_container][4] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.saturday_btn) {
        selected_days[current_container][5] = lv_obj_has_state(objects.saturday_btn, LV_STATE_CHECKED);
        Serial.printf("Saturday %s for Container %d\n", 
                      selected_days[current_container][5] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.sunday_btn) {
        selected_days[current_container][6] = lv_obj_has_state(objects.sunday_btn, LV_STATE_CHECKED);
        Serial.printf("Sunday %s for Container %d\n", 
                      selected_days[current_container][6] ? "selected" : "deselected", 
                      current_container + 1);
        
        bool has_day = false;
        for(int i = 0; i < 7; i++) {
            if(selected_days[current_container][i]) {
                has_day = true;
                break;
            }
        }
        
        if(has_day) {
            enable_button(objects.next_btn_1);
        } else {
            disable_button(objects.next_btn_1);
        }
    }

    else if (obj == objects.next_btn_1) {
        if(!validate_days_selection()) {
            return;
        }
        
        Serial.println("Days confirmed, loading START TIME picker");
        show_toast("Days selected!", TOAST_SUCCESS);
        
        create_start_time_screen(current_container);
        senior_safe_load_screen(start_time_screen, "Loading start time...");
    }
    
  }
}
