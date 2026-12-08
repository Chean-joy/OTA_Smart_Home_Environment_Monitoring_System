#ifndef __TEM_UI_H
#define __TEM_UI_H


#include "lvgl.h"

// 引入其他文件
#include "APP_GUI_2.h"

//传递值
#include "APP_TASK_START.h"

//Common层
#include "Com_Debug.h"

//主屏幕
#define LCD_WIDTH 240
#define LCD_HEIGHT 320
#define LV_MAIN_SCREEN lv_scr_act()

//-----------------------------
// 函数名 : IOT_UI_Init
// 说明 : 初始化UI界面
// 参数 : 无
// 返回值 : 无
//------------------------------
void IOT_UI_Init(void);

// 从设置页面返回主界面
void IOT_UI_BackToMain(void);

//------------------------------
// 函数名: IOT_UI_START_ANIMATION
// 功能: 启动开场动画
// 参数: 无
// 返回值: 无
//------------------------------
void IOT_UI_START_ANIMATION(void);


typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
}UI_Time_t;

extern UI_Time_t Current_Time;

//------------------------------
// 函数名 : IOT_UI_MAIN_SHOW_Time
// 功能 : 显示主界面的UI时间
//  参数 : 无
//  返回值 : 无
//------------------------------
void IOT_UI_MAIN_SHOW_Time(void);

//------------------------------
// 函数名 : IOT_UI_MAIN_SHOW_Temp
// 功能 : 显示主界面的温度
//  参数 : 无
//  返回值 : 无
//------------------------------
void IOT_UI_MAIN_SHOW_Temp(void);



//------------------------------
// 函数名 : IOT_UI_MAIN_SHOW_Weather
// 功能 : 显示主界面的天气
//  参数 : 无
//  返回值 : 无
//------------------------------
void IOT_UI_MAIN_SHOW_Weather(void);


//------------------------------
// 函数名 : IOT_UI_MAIN_SHOW_Humi
// 功能 : 显示主界面的湿度
//  参数 : 无
//  返回值 : 无
//------------------------------
void IOT_UI_MAIN_SHOW_Humi(void);


//------------------------------
// 函数名 : IOT_UI_MAIN_SHOW_Dark
// 功能 : 显示周围环境的暗度
//  参数 : 无
//  返回值 : 无
//------------------------------
void IOT_UI_MAIN_SHOW_Dark(void);


#endif
