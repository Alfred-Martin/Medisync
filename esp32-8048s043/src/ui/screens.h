#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _objects_t {
    lv_obj_t *main;
    lv_obj_t *usage_option;
    lv_obj_t *sms_page;
    lv_obj_t *pill_containers;
    lv_obj_t *quantity_container;
    lv_obj_t *days_selector;
    lv_obj_t *obj0;
    lv_obj_t *obj1;
    lv_obj_t *obj2;
    lv_obj_t *start_up_btn;
    lv_obj_t *obj3;
    lv_obj_t *back_btn;
    lv_obj_t *obj4;
    lv_obj_t *obj5;
    lv_obj_t *obj6;
    lv_obj_t *obj7;
    lv_obj_t *obj8;
    lv_obj_t *obj9;
    lv_obj_t *device_btn;
    lv_obj_t *phone_btn;
    lv_obj_t *back_btn_1;
    lv_obj_t *obj10;
    lv_obj_t *obj11;
    lv_obj_t *no_btn;
    lv_obj_t *obj12;
    lv_obj_t *yes_btn;
    lv_obj_t *obj13;
    lv_obj_t *back_btn_2;
    lv_obj_t *obj14;
    lv_obj_t *obj15;
    lv_obj_t *pill_btn_1;
    lv_obj_t *pill_btn_2;
    lv_obj_t *pill_btn_3;
    lv_obj_t *pill_btn_4;
    lv_obj_t *pill_btn_5;
    lv_obj_t *obj16;
    lv_obj_t *back_btn_13;
    lv_obj_t *obj17;
    lv_obj_t *container_number;
    lv_obj_t *label_number;
    lv_obj_t *obj18;
    lv_obj_t *next_btn;
    lv_obj_t *next_btn_5;
    lv_obj_t *plus_button;
    lv_obj_t *minus_button;
    lv_obj_t *back_btn_14;
    lv_obj_t *obj19;
    lv_obj_t *obj20;
    lv_obj_t *next_btn_1;
    lv_obj_t *next_btn_6;
    lv_obj_t *monday_btn;
    lv_obj_t *thursday_btn;
    lv_obj_t *tuesday_btn;
    lv_obj_t *friday_btn;
    lv_obj_t *wednesday_btn;
    lv_obj_t *saturday_btn;
    lv_obj_t *sunday_btn;
} objects_t;

extern objects_t objects;

enum ScreensEnum {
    SCREEN_ID_MAIN = 1,
    SCREEN_ID_USAGE_OPTION = 2,
    SCREEN_ID_SMS_PAGE = 3,
    SCREEN_ID_PILL_CONTAINERS = 4,
    SCREEN_ID_QUANTITY_CONTAINER = 5,
    SCREEN_ID_DAYS_SELECTOR = 6,
};

void create_screen_main();
void tick_screen_main();

void create_screen_usage_option();
void tick_screen_usage_option();

void create_screen_sms_page();
void tick_screen_sms_page();

void create_screen_pill_containers();
void tick_screen_pill_containers();

void create_screen_quantity_container();
void tick_screen_quantity_container();

void create_screen_days_selector();
void tick_screen_days_selector();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();


#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/