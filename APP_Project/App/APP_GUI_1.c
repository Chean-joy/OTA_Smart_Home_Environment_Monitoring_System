#include "APP_GUI_1.h"
#include <stdio.h>

/* ── 页面导航状态 ── */
typedef enum { PAGE_MAIN, PAGE_SETTINGS } page_state_t;
static page_state_t g_page = PAGE_MAIN;


/* 周期性刷新主界面数据（运行在 LVGL 任务上下文里，线程安全） */
static void main_ui_refresh_cb(lv_timer_t * timer);

/* 重建主界面 */
static void show_main_ui(void)
{
    IOT_UI_MAIN_SHOW_Time();
    IOT_UI_MAIN_SHOW_Temp();
    IOT_UI_MAIN_SHOW_Humi();
    IOT_UI_MAIN_SHOW_Weather();
    IOT_UI_MAIN_SHOW_Dark();
}

/* 手势回调: 左滑→设置, 右滑→主页 */
static void screen_gesture_cb(lv_event_t * e)
{
    lv_indev_t * indev = lv_indev_get_act();
    lv_dir_t     dir   = lv_indev_get_gesture_dir(indev);

    // DEBUG_Print("Gesture dir: %d  page: %d", dir, g_page);

    if (dir == LV_DIR_LEFT && g_page == PAGE_MAIN) {
        DEBUG_Print("-> Settings");
        lv_obj_clean(LV_MAIN_SCREEN);
        g_page = PAGE_SETTINGS;

        //关闭温湿度任务和光照任务
        // DEBUG_Print("关闭任务");
        vTaskSuspend(App_Task_Temperature_Handle);
        vTaskSuspend(App_Task_Shadow_Handle);
        vTaskSuspend(App_Task_InitRTC_Handle);

        // //恢复任务
        // vTaskResume(App_Task_WIFI_Handle);
        // vTaskResume(App_Task_WIFI_SEND_DATA_Handle);
        // vTaskResume(App_Task_BLE_Handle);
        // vTaskResume(App_Task_RGB_LED_Handle);

        Tem_Setting_UI();
    }
    /* 设置页面用返回按钮，不用右滑（避免干扰列表按钮点击） */
}

/* 公开：从设置页面返回主界面 */
void IOT_UI_BackToMain(void)
{
    lv_obj_clean(LV_MAIN_SCREEN);
    g_page = PAGE_MAIN;

    //恢复温湿度任务和光照任务
    DEBUG_Print("START TASK");
    vTaskResume(App_Task_Temperature_Handle);
    vTaskResume(App_Task_Shadow_Handle);
    vTaskResume(App_Task_InitRTC_Handle);

    //关闭功能任务,包括什么蓝牙,wifi之类的
    //----------------------------
    //
    //extern TaskHandle_t App_Task_WIFI_Handle;
    //extern TaskHandle_t App_Task_WIFI_SEND_DATA_Handle;
    //extern TaskHandle_t App_Task_BLE_Handle;
    //extern TaskHandle_t App_Task_RGB_LED_Handle;
    //
    //------------------------------
    // vTaskSuspend(App_Task_WIFI_Handle);
    // vTaskSuspend(App_Task_WIFI_SEND_DATA_Handle);
    // vTaskSuspend(App_Task_BLE_Handle);
    // vTaskSuspend(App_Task_RGB_LED_Handle);

    show_main_ui();
}

//------------------------------
// 函数名: IOT_UI_START_ANIMATION
// 功能: 启动开场动画
//------------------------------
void IOT_UI_START_ANIMATION(void)
{
    uint8_t Load_value = 0;
    uint32_t last_tick = lv_tick_get();

    lv_obj_t * bar1 = lv_bar_create(LV_MAIN_SCREEN);
    lv_obj_set_size(bar1, (LCD_WIDTH / 5 * 4), (LCD_HEIGHT / 10));
    lv_bar_set_range(bar1, 0, 100);
    lv_obj_align(bar1, LV_ALIGN_CENTER, 0, -20);
    lv_bar_set_value(bar1, 0, LV_ANIM_OFF);

    lv_obj_t * label1 = lv_label_create(LV_MAIN_SCREEN);
    lv_label_set_text(label1, "Welcome to Path_UI");
    lv_obj_set_style_text_font(label1, &lv_font_montserrat_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(label1, lv_color_hex(0X1B2E5A), LV_PART_MAIN);
    lv_obj_align(label1, LV_ALIGN_CENTER, 0, -80);

    lv_obj_t * label2 = lv_label_create(LV_MAIN_SCREEN);
    lv_label_set_text_fmt(label2, "UI Openning %d %%", 0);
    lv_obj_set_style_text_font(label2, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(label2, lv_color_hex(0x1B2E5A), LV_PART_MAIN);
    lv_obj_align(label2, LV_ALIGN_CENTER, 0, 30);

    while (Load_value < 100) {
        lv_timer_handler();
        uint32_t now = lv_tick_get();
        if (now - last_tick >= 80) {
            last_tick = now;
            Load_value++;
            lv_bar_set_value(bar1, Load_value, LV_ANIM_OFF);
            lv_label_set_text_fmt(label2, "UI Openning %d %%", Load_value);
        }
    }
    lv_obj_clean(LV_MAIN_SCREEN);
}

//-----------------------------
// 函数名 : IOT_UI_Init
//-----------------------------
void IOT_UI_Init(void)
{
    g_page = PAGE_MAIN;
    show_main_ui();

    /* 注册手势: 只注册 screen 即可, 事件会冒泡上来 */
    lv_obj_add_event_cb(LV_MAIN_SCREEN, screen_gesture_cb,
                        LV_EVENT_GESTURE, NULL);

    //创建一个lvgl的定时刷新任务
    lv_timer_create(main_ui_refresh_cb, 500, NULL);
}

//当前的时间
UI_Time_t Current_Time = {
    .day = 1, .hour = 3, .minute = 5, .month = 3, .year = 2025
};

//显示时间的模块
static lv_obj_t * time_Model;
static lv_obj_t * time_label;
static lv_obj_t * date_label;

void IOT_UI_MAIN_SHOW_Time(void)
{
    time_Model = lv_obj_create(LV_MAIN_SCREEN);
    lv_obj_set_size(time_Model, 240, 90);
    lv_obj_align(time_Model, LV_ALIGN_CENTER, 0, -110);
    lv_obj_set_scrollbar_mode(time_Model, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_border_width(time_Model, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(time_Model, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_radius(time_Model, 0, LV_PART_MAIN);
    lv_obj_set_scroll_dir(time_Model, LV_DIR_NONE);

    date_label = lv_label_create(time_Model);
    time_label = lv_label_create(time_Model);

    lv_label_set_text_fmt(date_label, " %d - %02d - %02d",
        Current_Time.year, Current_Time.month, Current_Time.day);
    lv_obj_set_style_text_font(date_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(date_label, lv_color_hex(0x1F2A3A), LV_PART_MAIN);
    lv_obj_align(date_label, LV_ALIGN_CENTER, 0, -20);

    lv_label_set_text_fmt(time_label, " %02d : %02d ",
        Current_Time.hour, Current_Time.minute);
    lv_obj_set_style_text_font(time_label, &lv_font_montserrat_36, LV_PART_MAIN);
    lv_obj_set_style_text_color(time_label, lv_color_hex(0x1F2A3A), LV_PART_MAIN);
    lv_obj_align(time_label, LV_ALIGN_BOTTOM_MID, 0, 0);
}

//显示温度的模块
static lv_obj_t * Temp_Model;
// static uint8_t Temp_Value = 0;
static lv_obj_t * Temp_label;

void IOT_UI_MAIN_SHOW_Temp(void)
{
    Temp_Model = lv_obj_create(LV_MAIN_SCREEN);
    lv_obj_set_size(Temp_Model, (LCD_WIDTH / 2) - 4, (LCD_HEIGHT / 5 * 2) - 10);
    lv_obj_align(Temp_Model, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_border_width(Temp_Model, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(Temp_Model, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(Temp_Model, LV_DIR_NONE);
    lv_obj_set_style_bg_color(Temp_Model, lv_color_hex(0xD9343A), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(Temp_Model, LV_OPA_70, LV_PART_MAIN);
    lv_obj_set_style_radius(Temp_Model, 10, LV_PART_MAIN);

    Temp_label = lv_label_create(Temp_Model);

    // Temperature_Value  由别的文件传来的温度值;
    lv_label_set_text_fmt(Temp_label, "Temp: %d C ", Temperature_Value);
    
    lv_obj_set_style_text_font(Temp_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(Temp_label, lv_color_hex(0x1E2224), LV_PART_MAIN);
    lv_obj_align(Temp_label, LV_ALIGN_BOTTOM_MID, 0, 5);
}

//显示天气的模块
static lv_obj_t * Weather_Model;
//static uint8_t Weather_Value = 0;
static lv_obj_t * Weather_label;

void IOT_UI_MAIN_SHOW_Weather(void)
{
    Weather_Model = lv_obj_create(LV_MAIN_SCREEN);
    lv_obj_set_size(Weather_Model, (LCD_WIDTH / 2) - 4, (LCD_HEIGHT / 5 * 2) - 10);
    lv_obj_align(Weather_Model, LV_ALIGN_BOTTOM_LEFT, 0, -((LCD_HEIGHT / 5 * 2) - 10));
    lv_obj_set_style_border_width(Weather_Model, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(Weather_Model, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(Weather_Model, LV_DIR_NONE);
    lv_obj_set_style_bg_color(Weather_Model, lv_color_hex(0x7ACB78), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(Weather_Model, LV_OPA_70, LV_PART_MAIN);
    lv_obj_set_style_radius(Weather_Model, 10, LV_PART_MAIN);

    Weather_label = lv_label_create(Weather_Model);
    lv_label_set_text_fmt(Weather_label, "%s",weather_statue);
    lv_obj_set_style_text_font(Weather_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(Weather_label, lv_color_hex(0x1E2224), LV_PART_MAIN);
    lv_obj_align(Weather_label, LV_ALIGN_BOTTOM_MID, 0, 5);
}

//显示湿度的模块
static lv_obj_t * Humi_Model;
// static uint8_t Humi_Value = 0;
static lv_obj_t * Humi_label;

void IOT_UI_MAIN_SHOW_Humi(void)
{
    Humi_Model = lv_obj_create(LV_MAIN_SCREEN);
    lv_obj_set_size(Humi_Model, (LCD_WIDTH / 2) - 4, (LCD_HEIGHT / 5 * 2) - 10);
    lv_obj_align(Humi_Model, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_border_width(Humi_Model, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(Humi_Model, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(Humi_Model, LV_DIR_NONE);
    lv_obj_set_style_bg_color(Humi_Model, lv_color_hex(0x4A6FD8), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(Humi_Model, LV_OPA_70, LV_PART_MAIN);
    lv_obj_set_style_radius(Humi_Model, 10, LV_PART_MAIN);

    Humi_label = lv_label_create(Humi_Model);
    // Humidity_Value  由别的文件传来的湿度值;
    lv_label_set_text_fmt(Humi_label, "Humi: %d %% ", Humidity_Value);
    lv_obj_set_style_text_font(Humi_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(Humi_label, lv_color_hex(0x1E2224), LV_PART_MAIN);
    lv_obj_align(Humi_label, LV_ALIGN_BOTTOM_MID, 0, 5);
}

//显示暗度的模块
static lv_obj_t * Dark_Model;
// static uint16_t Dark_Value = 0;
static lv_obj_t * Dark_label;

void IOT_UI_MAIN_SHOW_Dark(void)
{
    Dark_Model = lv_obj_create(LV_MAIN_SCREEN);
    lv_obj_set_size(Dark_Model, (LCD_WIDTH / 2) - 4, (LCD_HEIGHT / 5 * 2) - 10);
    lv_obj_align(Dark_Model, LV_ALIGN_BOTTOM_RIGHT, 0, -((LCD_HEIGHT / 5 * 2) - 10));
    lv_obj_set_style_border_width(Dark_Model, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(Dark_Model, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(Dark_Model, LV_DIR_NONE);
    lv_obj_set_style_bg_color(Dark_Model, lv_color_hex(0x6BA0A8), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(Dark_Model, LV_OPA_70, LV_PART_MAIN);
    lv_obj_set_style_radius(Dark_Model, 10, LV_PART_MAIN);

    Dark_label = lv_label_create(Dark_Model);
    // Dark_Value  由别的文件传来的光强值;
    lv_label_set_text_fmt(Dark_label, "Light: %d G ", KY_018_Value);
    lv_obj_set_style_text_font(Dark_label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(Dark_label, lv_color_hex(0x1E2224), LV_PART_MAIN);
    lv_obj_align(Dark_label, LV_ALIGN_BOTTOM_MID, 0, 5);
}


/* 周期性刷新主界面数据（运行在 LVGL 任务上下文里，线程安全） */
static void main_ui_refresh_cb(lv_timer_t * timer)
{
    (void)timer;

    /* 不在主页时跳过 —— 切到设置页后那些 label 已被 lv_obj_clean 删除，
       static 指针还指向已释放内存，不判断会 use-after-free */
    if (g_page != PAGE_MAIN) return;

    if (date_label) lv_label_set_text_fmt(date_label, " %d - %02d - %02d",
        Current_Time.year, Current_Time.month, Current_Time.day);
    if (time_label) lv_label_set_text_fmt(time_label, " %02d : %02d ",
        Current_Time.hour, Current_Time.minute);
    if (Temp_label) lv_label_set_text_fmt(Temp_label, "Temp: %d C ", Temperature_Value);
    if (Humi_label) lv_label_set_text_fmt(Humi_label, "Humi: %d %% ", Humidity_Value);
    if (Dark_label) lv_label_set_text_fmt(Dark_label, "Light: %d G ", KY_018_Value);
}


