#ifndef __APP_TASK_START_H__
#define __APP_TASK_START_H__

#include "stm32f4xx_hal.h"


#include "Com_Debug.h"

#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include "APP_GUI_1.h"

#include "APP_GUI_2.h"

#include "BSP_DHT11.h"
#include "BSP_KY_018.h"
#include "BSP_RGB_LED.h"

#include "BSP_BLE.h"

#include "BSP_ESP8266_HTTP_GET_API.h"

#include "BSP_ESP8266.h"

#include "rtc.h"
#include "onenet.h"
#include "iwdg.h"

#include "BSP_BUZZLE.h"
#include "BSP_KY026.h"
#include "BSP_KY039.h"

#include <stdbool.h>

#include "Com_Store.h"


//先用全局变量来传递消息  后面优化使用队列  
extern int8_t Temperature_Value;
extern int8_t Humidity_Value;
extern uint16_t KY_018_Value;
extern uint8_t weather_statue[100];
extern uint8_t WIFI_STATE;
extern RTC_AlarmTypeDef sAlarm;
 
extern TaskHandle_t App_Task_Temperature_Handle;
extern TaskHandle_t App_Task_Shadow_Handle;
extern TaskHandle_t App_Task_WIFI_Handle;
extern TaskHandle_t App_Task_WIFI_SEND_DATA_Handle;
extern TaskHandle_t App_Task_BLE_Handle;
extern TaskHandle_t App_Task_RGB_LED_Handle;
extern TaskHandle_t App_Task_InitRTC_Handle;
extern TaskHandle_t App_Task_HeartBeat_Handle;
extern TaskHandle_t App_Task_OTACHECKVERSION_Handle;
extern RTC_DateTypeDef RTC_Date;
extern RTC_TimeTypeDef RTC_Time;


extern QueueHandle_t OTA_check_Queue;

void App_TASK_Start(void);

#endif

