#include "APP_TASK_START.h"


#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "Task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"


//设置LVGL的设置任务
static void App_Task_LVGL_TASK(void *pvParameters);
#define APP_TASK_LVGL_TEST_PRIORITY (3)
#define APP_TASK_LVGL_TEST_STACK_SIZE (5 * 1024)
TaskHandle_t App_Task_LVGL_Test_Handle;

//初始化所有的任务
static void App_Task_InitALL(void *pvParameters);
#define APP_TASK_INIT_ALL_PRIORITY (12) // 设置为最大的优先级
#define APP_TASK_INIT_ALL_STACK_SIZE (1 * 1024)
TaskHandle_t App_Task_InitALL_Handle;

//设置温度和湿度的任务
static void App_Task_Temperature_Task(void *pvParameters);
#define APP_TASK_TEMPERATURE_TEST_PRIORITY (4)
#define APP_TASK_TEMPERATURE_TEST_STACK_SIZE (128)
TaskHandle_t App_Task_Temperature_Handle;

//设置阴影度的任务
static void App_Task_Shadow_Task(void *pvParameters);
#define APP_TASK_SHADOW_TEST_PRIORITY (4)
#define APP_TASK_SHADOW_TEST_STACK_SIZE (128)
TaskHandle_t App_Task_Shadow_Handle;

//设置RGB的任务
static void App_Task_RGB_LED_Task(void *pvParameters);
#define APP_TASK_RGB_LED_TEST_PRIORITY (3)
#define APP_TASK_RGB_LED_TEST_STACK_SIZE (84)
TaskHandle_t App_Task_RGB_LED_Handle;

//识别WIFI开启关闭的任务
static void App_Task_GET_WIFI_STATE_Task(void *pvParameters);
#define APP_TASK_WIFI_STATE_TEST_PRIORITY (6)
#define APP_TASK_WIFI_STATE_TEST_STACK_SIZE (512)
TaskHandle_t App_Task_WIFI_Handle;

//WIFI发送的数据的任务
static void App_Task_WIFI_SEND_DATA_Task(void *pvParameters);
#define APP_TASK_WIFI_SEND_DATA_TEST_PRIORITY (5)
#define APP_TASK_WIFI_SEND_DATA_TEST_STACK_SIZE (256)
TaskHandle_t App_Task_WIFI_SEND_DATA_Handle;


//设置蓝牙的任务
static void App_Task_BLE_Task(void *pvParameters);
#define APP_TASK_BLE_TEST_PRIORITY (6)
#define APP_TASK_BLE_TEST_STACK_SIZE (128)
TaskHandle_t App_Task_BLE_Handle;

//创建独立看门狗的任务
static void App_Task_WatchDog_Task(void *pvParameters);
#define APP_TASK_WATCHDOG_TEST_PRIORITY (12)
#define APP_TASK_WATCHDOG_TEST_STACK_SIZE (64)
TaskHandle_t App_Task_WatchDog_Handle;

//初始化RTC的任务
static void App_Task_InitRTC_Task(void *pvParameters);
#define APP_TASK_INIT_RTC_TEST_PRIORITY (10)
#define APP_TASK_INIT_RTC_TEST_STACK_SIZE (1024)
TaskHandle_t App_Task_InitRTC_Handle;

//初始化请求HTTP数据
static void App_Task_Request_HTTP_Data_Task(void *pvParameters);
#define APP_TASK_REQUEST_HTTP_DATA_TEST_PRIORITY (6)
#define APP_TASK_REQUEST_HTTP_DATA_TEST_STACK_SIZE (1024)
TaskHandle_t App_Task_Request_HTTP_Data_Handle;

//创建闹钟的任务(火焰报警,闹钟)
static void App_Task_Alarm_Task(void *pvParameters);
#define APP_TASK_ALARM_TEST_PRIORITY (11)
#define APP_TASK_ALARM_TEST_STACK_SIZE (64)
TaskHandle_t App_Task_Alarm_Handle;

//测试心跳的任务
static void App_Task_HeartBeat_Task(void *pvParameters);
#define APP_TASK_HEARTBEAT_TEST_PRIORITY (4)
#define APP_TASK_HEARTBEAT_TEST_STACK_SIZE (64)
TaskHandle_t App_Task_HeartBeat_Handle;

//OTA版本测试任务
static void App_Task_OTACHECKVERSION_Task(void *pvParameters);
#define APP_TASK_OTACHECKVERSION_TEST_PRIORITY (6)
#define APP_TASK_OTACHECKVERSION_STACK_SIZE (1*1024)
TaskHandle_t App_Task_OTACHECKVERSION_Handle;

void App_TASK_Start(void)
{
	xTaskCreate(App_Task_InitALL,
		 "Task_InitALL", 
		 APP_TASK_INIT_ALL_STACK_SIZE,
		  NULL, 
		  APP_TASK_INIT_ALL_PRIORITY,
		   &App_Task_InitALL_Handle);

	xTaskCreate(App_Task_LVGL_TASK,
		 "Task_LVGL_Task", 
		 APP_TASK_LVGL_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_LVGL_TEST_PRIORITY,
		   &App_Task_LVGL_Test_Handle);
	
	xTaskCreate(App_Task_Temperature_Task,
		 "Task_Temperature_Task", 
		 APP_TASK_TEMPERATURE_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_TEMPERATURE_TEST_PRIORITY,
		   &App_Task_Temperature_Handle);

	xTaskCreate(App_Task_Shadow_Task,
		 "Task_Shadow_Task", 
		 APP_TASK_SHADOW_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_SHADOW_TEST_PRIORITY,
		   &App_Task_Shadow_Handle);

	xTaskCreate(App_Task_RGB_LED_Task,
		 "Task_RGB_LED_Task", 
		 APP_TASK_RGB_LED_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_RGB_LED_TEST_PRIORITY,
		   &App_Task_RGB_LED_Handle);
	xTaskCreate(App_Task_BLE_Task,
		 "Task_BLE_Task", 
		 APP_TASK_BLE_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_BLE_TEST_PRIORITY,
		   &App_Task_BLE_Handle);
	xTaskCreate(App_Task_GET_WIFI_STATE_Task,
		 "Task_GET_WIFI_STATE_Task", 
		 APP_TASK_WIFI_STATE_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_WIFI_STATE_TEST_PRIORITY,
		   &App_Task_WIFI_Handle);

	xTaskCreate(App_Task_WIFI_SEND_DATA_Task,
		 "Task_WIFI_SEND_DATA_Task", 
		 APP_TASK_WIFI_SEND_DATA_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_WIFI_SEND_DATA_TEST_PRIORITY,
		   &App_Task_WIFI_SEND_DATA_Handle);	
	
	xTaskCreate(App_Task_WatchDog_Task,
		 "Task_WatchDog_Task", 
		 APP_TASK_WATCHDOG_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_WATCHDOG_TEST_PRIORITY,
		   &App_Task_WatchDog_Handle);
	
	xTaskCreate(App_Task_InitRTC_Task,
		 "Task_InitRTC_Task", 
		 APP_TASK_INIT_RTC_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_INIT_RTC_TEST_PRIORITY,
		   &App_Task_InitRTC_Handle);

	xTaskCreate(App_Task_Request_HTTP_Data_Task,
		 "Task_Request_HTTP_Data_Task", 
		 APP_TASK_REQUEST_HTTP_DATA_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_REQUEST_HTTP_DATA_TEST_PRIORITY,
		   &App_Task_Request_HTTP_Data_Handle);

	xTaskCreate(App_Task_Alarm_Task,
		 "Task_Alarm_Task", 
		 APP_TASK_ALARM_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_ALARM_TEST_PRIORITY,
		   &App_Task_Alarm_Handle);
	
	xTaskCreate(App_Task_HeartBeat_Task,
		 "Task_HeartBeat_Task", 
		 APP_TASK_HEARTBEAT_TEST_STACK_SIZE,
		  NULL, 
		  APP_TASK_HEARTBEAT_TEST_PRIORITY,
		   &App_Task_HeartBeat_Handle);
			 
	xTaskCreate(App_Task_OTACHECKVERSION_Task,
			"Task_OTACHECKVERSION",
			APP_TASK_OTACHECKVERSION_STACK_SIZE,
				NULL,
				APP_TASK_OTACHECKVERSION_TEST_PRIORITY,
				&App_Task_OTACHECKVERSION_Handle);

	vTaskStartScheduler();
}

static void App_Task_InitALL(void *pvParameters)
{

		//---------------------LVGL------------------
		lv_init();  //LVGL初始化
		lv_port_disp_init();  //LVGL显示驱动初始化
		lv_port_indev_init(); //LVGL输入设备驱动初始化
		//------------------------------------------

		//------------------温度和湿度------------------
		DHT11_Init();
		//----------------------------------------------

		//------------------RGB_LED---------------------
		RGB_LED_Init();
		//----------------------------------------------

		//------------------KY_018初始化-----------------
		KY_018_Init();
		//------------------------------------------------

		//-----------------开场动画-----------------------
		IOT_UI_START_ANIMATION();
		//------------------------------------------------

		//------------------蓝牙初始化----------------------
		BSP_BLE_Init();
		//------------------------------------------------

		//------------------独立看门狗---------------------
		 MX_IWDG_Init();
		//-------------------------------------------------

		//-----------------删除任务------------------------
		vTaskDelete(NULL);
}



static void App_Task_LVGL_TASK(void *pvParameters)
{
	IOT_UI_Init();
	while(1)
	{
    	lv_timer_handler(); /* let the GUI do its work */
		vTaskDelay(5);
	}
}

//创建一个信号量 对于 DHT11 和KY_018 的 访问冲突问题
// SemaphoreHandle_t xSemaphore = NULL;


static DHT11_Data_t dht_data;
int8_t Temperature_Value = 0,Humidity_Value = 0;
void App_Task_Temperature_Task(void *pvParameters)
{
	//创建一个二值信号量
	// xSemaphore = xSemaphoreCreateBinary();
	//释放信号量
	// xSemaphoreGive(xSemaphore);
	while(1)
	{
		//获取信号量
		// xSemaphoreTake(xSemaphore, portMAX_DELAY);

		if (DHT11_Read(&dht_data) == 0) {
			Temperature_Value = dht_data.temperature_int;
			Humidity_Value = dht_data.humidity_int;
        }

		//释放信号量
		// xSemaphoreGive(xSemaphore);

		// DEBUG_Print("Temperature_Value = %d,Humidity_Value = %d",Temperature_Value,Humidity_Value);
		//每隔10秒刷新一次
		vTaskDelay(10000);
	}
}

uint16_t KY_018_Value = 0;
static void App_Task_Shadow_Task(void *pvParameters)
{
	while(1)
	{
		//等待获取信号量
		// xSemaphoreTake(xSemaphore, portMAX_DELAY);

		KY_018_Value =  KY_018_ADC_Filter_mdeian();
		//释放信号量
		// xSemaphoreGive(xSemaphore);

		// DEBUG_Print("KY_018_Value = %d",KY_018_Value);

		//每隔10秒刷新一次
		vTaskDelay(10000);
	}
}


static RGB_LED_SET_t RGB_LED_Value;
static void App_Task_RGB_LED_Task(void *pvParameters)
{
	//创建队列
	RGBLED_SET_Queue = xQueueCreate(5,sizeof(RGB_LED_SET_t));
	//暂停任务
	vTaskSuspend(NULL);
	while(1)
	{
		//接收队列值
		xQueueReceive(RGBLED_SET_Queue,&RGB_LED_Value,portMAX_DELAY);

		RGB_LED_Set(RGB_LED_Value.r_val,RGB_LED_Value.g_val,RGB_LED_Value.b_val);
		//每隔200ms刷新一次
		vTaskDelay(200);
	}
}


static void App_Task_BLE_Task(void *pvParameters)
{
	static uint8_t *BSP_BLE_RX_DATA_Point;
	//创建消息队列
	BSP_BLE_RX_QUEUE_HANDLE = xQueueCreate(1,sizeof(uint8_t*));
	//创建事件组
	BlueTooth_Switch_Event_Group= xEventGroupCreate();

	// static uint8_t is_BLE_OPEN = 0;
	while(1)
	{
		//还有就是要判断蓝牙是否打开 根据lvgl的显示状态
	    EventBits_t bits =	xEventGroupWaitBits(BlueTooth_Switch_Event_Group,(BIT_0 | BIT_1),pdFALSE,pdFALSE,portMAX_DELAY);
	
		if((bits & BIT_0) != 0) //开启了蓝牙
		{
			DEBUG_Print("OPEN BLE TASK ALEARDY");
		//等待接收完成

			xQueueReceive(BSP_BLE_RX_QUEUE_HANDLE,&BSP_BLE_RX_DATA_Point,5000);
			
			//开始分析是数据(根据自己的通信协议)
			if((BSP_BLE_RX_DATA_Point[0] == 'B')&&
				(BSP_BLE_RX_DATA_Point[1] == 'L')&&
				(BSP_BLE_RX_DATA_Point[2] == 'E')&&
				(BSP_BLE_RX_DATA_Point[3] == '_')&&
				(BSP_BLE_RX_DATA_Point[4] == 'C')&&
				(BSP_BLE_RX_DATA_Point[5] == 'H'))
			{
				while(*BSP_BLE_RX_DATA_Point != '\n')
				{
					// if(*BSP_BLE_RX_DATA_Point == 'N')
					// {
					// 	*BSP_BLE_RX_DATA_Point = 'C';
					// }
//					printf("%c",*BSP_BLE_RX_DATA_Point);
					HAL_UART_Transmit(BSP_BLE_UART_HANDLE,BSP_BLE_RX_DATA_Point,1,1000);
					BSP_BLE_RX_DATA_Point++;
					vTaskDelay(2);
				}
				printf("\r\n");
			}
		}		
		vTaskDelay(400);
	}
}

uint8_t WIFI_STATE = 0;

static void App_Task_GET_WIFI_STATE_Task(void *pvParameters)
{

	//创建事件组
	Wifi_Switch_Event_Group= xEventGroupCreate();
	while(1)
	{
		//清除 BIT2 或者 BIT3  识别关闭和开启wifi
		// DEBUG_Print("App_WIFI_Task\r\n");

     EventBits_t ret = xEventGroupWaitBits(Wifi_Switch_Event_Group,(BIT_2 | BIT_3),pdTRUE,pdFALSE,portMAX_DELAY);
		
		//判断是关闭wifi还是开启wifi
		if((ret & BIT_2) != 0)  //BIT_2 开启WiFi
		{
			if(!ESP8266_Init())
			{
				uint8_t res =  OneNet_DevLink();
				if(res == 0)
				{
					//WIFI获取成功
					UI_INF_DIS("OPEN SUCC");
				}
				else UI_INF_DIS("OPEN FAIL");
			}
			else UI_INF_DIS("OPEN FAIL");
			//开启Wifi
			
			WIFI_STATE = 1;
			//发送状态给wifi运行任务
			xEventGroupSetBits(Wifi_Switch_Event_Group,(1 << 4));
			//给请求htpps数据发送队列
			xEventGroupSetBits(Wifi_Switch_Event_Group,(1 << 5));
		}	
		else if((ret & BIT_3) != 0)  //BIT_3 关闭WiFi
		{
			//关闭wifi
			ESP8266_Close();

			WIFI_STATE = 0;

			UI_INF_DIS("CLOSE SUCC");

			//清除BIT_4 的状态
			xEventGroupClearBits(Wifi_Switch_Event_Group,(1 << 4));
			//清除BIT_5 的状态
			xEventGroupClearBits(Wifi_Switch_Event_Group,(1 << 5));
		}
		vTaskDelay(1000);
	}
}


uint8_t weather_statue[100] = {"Sunshine"};

static void App_Task_WIFI_SEND_DATA_Task(void *pvParameters)
{
	//创建队列
	Wifi_Data_Queue = xQueueCreate(3,sizeof(uint8_t));
	uint8_t WIFI_Send_Data = 0;
	// static EventBits_t ret = 0;
	Weather_Data_t Weather_Data;
	
	char text[100] = {0};
	while(1)
	{

		xEventGroupWaitBits(Wifi_Switch_Event_Group,(1 << 4),pdFALSE,pdTRUE,portMAX_DELAY);	

		// if((ret & (1 << 4)) != 0)
		// {
		if(pdPASS == (xQueueReceive(Wifi_Data_Queue,&WIFI_Send_Data,8000)))
		{
			memset(text,0,sizeof(text));
			if(WIFI_Send_Data == 0x18)
			{
				// DEBUG_Print("WiFi Send stack free: %u", uxTaskGetStackHighWaterMark(App_Task_WIFI_SEND_DATA_Handle));
				OneNet_SendData();
				
				sprintf(text,"send success\r\n");
				
				{
						lv_obj_t *mb = lv_msgbox_create(NULL, "Notice",
																						text,
																						NULL, true);
						lv_obj_center(mb);
					
					}
				//  DEBUG_Print("WiFi Send stack free: %u", uxTaskGetStackHighWaterMark(App_Task_WIFI_SEND_DATA_Handle));
			}

			if(WIFI_Send_Data == 0x19)   //获取南昌天气服务 
			{
				if (ESP8266_GetWeather_Nanchang(&Weather_Data) == 0) {
					
					memset(weather_statue,0,sizeof( weather_statue));
					
					strcpy((char *)weather_statue,Weather_Data.text);
					
					sprintf(text,"Weather : %s, Temp : %d, Humidity : %d\r\n",
								Weather_Data.text,
								Weather_Data.temp,
								Weather_Data.humidity);
					DEBUG_Print("%s",text);
					} else {
					DEBUG_Print("Get weather failed\r\n");
				}
				//UI显示
					{
						lv_obj_t *mb = lv_msgbox_create(NULL, "Notice",
																						text,
																						NULL, true);
						lv_obj_center(mb);
					
					}
			}
		vTaskDelay(1000);
		}
	}
}


static void App_Task_WatchDog_Task(void *pvParameters)
{
	while(1)
	{
		//开启看门狗
		HAL_IWDG_Refresh(&hiwdg);
		//3s喂一次狗
		vTaskDelay(3000);
	}
}


RTC_DateTypeDef RTC_Date = {0};
RTC_TimeTypeDef RTC_Time = {0};
QueueHandle_t RTC_Time_Queue;
static void App_Task_InitRTC_Task(void *pvParameters)
{
	RTC_Time_Queue = xQueueCreate(1,sizeof(uint8_t));
	static uint8_t sync_time_inf_RTC = 0;
	HAL_RTC_SetDate(&hrtc,&RTC_Date,RTC_FORMAT_BIN);
	HAL_RTC_SetTime(&hrtc,&RTC_Time,RTC_FORMAT_BIN);
	while(1)
	{
		xQueueReceive(RTC_Time_Queue,&sync_time_inf_RTC,1000);

		if(sync_time_inf_RTC == 0x14)
		{
			sync_time_inf_RTC = 0x00;

			HAL_RTC_SetDate(&hrtc,&RTC_Date,RTC_FORMAT_BIN);

			HAL_RTC_SetTime(&hrtc,&RTC_Time,RTC_FORMAT_BIN);
		}

		HAL_RTC_GetTime(&hrtc,&RTC_Time,RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc,&RTC_Date,RTC_FORMAT_BIN);
		Current_Time.year = RTC_Date.Year + 2000;
		Current_Time.month = RTC_Date.Month;
		Current_Time.day = RTC_Date.Date;
		Current_Time.hour = RTC_Time.Hours;
		Current_Time.minute = RTC_Time.Minutes;

		vTaskDelay(1 * 1000);
	}
}

static void App_Task_Request_HTTP_Data_Task(void *pvParameters)
{
	
	static Net_Time_t time;
	//创建队列
	Sync_Time_Queue = xQueueCreate(1,sizeof(uint8_t));
	uint8_t sync_time_inf = 0;
	while(1)
	{
//		xEventGroupWaitBits(Wifi_Switch_Event_Group,(1 << 5),pdFALSE,pdTRUE,portMAX_DELAY);	

		BaseType_t ret = xQueueReceive(Sync_Time_Queue,&sync_time_inf,0);

		if(ret == pdTRUE)
		{
			if(sync_time_inf == 0x10)
			{
				sync_time_inf = 0;
				ESP8266_Get_Network_Time(&time);
				DEBUG_Print("Time : %d-%d-%d %d:%d:%d",
					time.year,
					time.month,
					time.day,
					time.hour,
					time.minute,
					time.second);
				
					RTC_Date.Year = time.year - 2000;
					RTC_Date.Month = time.month;
					RTC_Date.Date = time.day;
					RTC_Time.Hours = time.hour;
					RTC_Time.Minutes = time.minute;
					RTC_Time.Seconds = time.second;
					
				sync_time_inf = 0x14;
				
				xQueueSend(RTC_Time_Queue,&sync_time_inf,0);
				
				sync_time_inf = 0x00;
				
			}
		}
		else vTaskDelay(1000);
	}
}
RTC_AlarmTypeDef sAlarm = {0};
static void App_Task_Alarm_Task(void *pvParameters)
{
	static uint8_t Alarm_FLAG = 0;

	while(1)
	{
		Alarm_FLAG = KY026_Read_fire_flag();

		if(Alarm_FLAG)
		{
			Alarm_FLAG = 0;
			BSP_BUZZLE_START;
			BSP_BUZZLE_WARNING_VOICE();
		}
		else
		{
			BSP_BUZZLE_Stop();
		}
//		// 2. 调用HAL库函数，一步到位完成闹钟时间设置和中断使能
//		if (HAL_RTC_SetAlarm_IT(&hrtc, &sAlarm, RTC_FORMAT_BIN) != HAL_OK) {
//			Error_Handler();
//		}

		vTaskDelay(380);
	}
}

static void App_Task_HeartBeat_Task(void *pvParameters)
{
	HeartBeat_Data_Queue = xQueueCreate(1,sizeof(uint16_t));
	//暂停任务
	vTaskSuspend(NULL);
	while(1)
	{

		uint16_t value =  KY039_Get_Vlaue();

		xQueueSend(HeartBeat_Data_Queue,&value,0);
		//处理数据

		vTaskDelay(20);
	}
}


//OTA升级消息队列
QueueHandle_t OTA_check_Queue;
static void App_Task_OTACHECKVERSION_Task(void *pvParameters)
{
//    DEBUG_Print("OTA task ENTER\n");           // 是否进入任务体

    OTA_check_Queue = xQueueCreate(1, sizeof(uint8_t));
//    DEBUG_Print("OTA queue = %p\n", OTA_check_Queue);   // 是否创建成功

//    if (OTA_check_Queue == NULL) {
//        DEBUG_Print("OTA queue create FAILED!\n");}
		while(1)
		{
			DEBUG_Print("OTA00\n");
			xEventGroupWaitBits(Wifi_Switch_Event_Group,(1 << 6),pdTRUE,pdFALSE,portMAX_DELAY);
			DEBUG_Print("OTA11\n");
			int res = Wifi_check_OTA_Version();
			unsigned char ota_msg = 0X00;
			DEBUG_Print("OTA22\n");
			if(res == 0)//表示成功检测到升级
			{	
				
				if(SetUpdateVerFlag()) //表示成功写入参数区
				{
						ota_msg = 0XA0;
				}
				else
				{
						ota_msg = 0xA1; //表示参数区没有写标记
				}
			}
			else if(res == 2) //表示现在还没有数据包
			{
					ota_msg = 0xA2; 
			}
			else if(res == 1) //表示获取升级包失败
			{
				ota_msg = 0xA1;
			}				
			xQueueSend(OTA_check_Queue,&ota_msg,1000);
			DEBUG_Print("OTA33\n");
//			vTaskSuspend(NULL);
		}
}






