#ifndef __TEM_SETTING_UI_H
#define __TEM_SETTING_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"
#include "Com_IAP.h"
// #include "Tem_UI.h"

typedef struct
{
    int32_t    r_val;
    int32_t    g_val;
    int32_t    b_val;
}RGB_LED_SET_t;

extern RGB_LED_SET_t RGB_LED_SET;

//引入FREERTOS的包
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "queue.h"
#include "event_groups.h"


//蓝牙专用 开启
#define BIT_0 (1 << 0)  // 将0位 置为1
//蓝牙专用 关闭
#define BIT_1 (1 << 1)  // 将1位 置为1 

//wifi专用 开启WIFI
#define BIT_2 (1 << 2) // 将2位 置为1
//wifi专用 关闭WIFI
#define BIT_3 (1 << 3) // 将3位 置为1

extern QueueHandle_t RGBLED_SET_Queue;

extern EventGroupHandle_t BlueTooth_Switch_Event_Group;

extern EventGroupHandle_t Wifi_Switch_Event_Group;

extern QueueHandle_t Wifi_Data_Queue;

extern QueueHandle_t Sync_Time_Queue;

// extern QueueHandle_t HeartBeat_Semaphore;

extern QueueHandle_t HeartBeat_Data_Queue;
//-------------------------
// 函数名 : Tem_Setting_UI
// 描述   : 显示设置界面
//  参数   : 无
//  返回   : 无
//-------------------------
void Tem_Setting_UI(void);

void UI_INF_DIS(const char * msg);

#ifdef __cplusplus
}
#endif


#endif
