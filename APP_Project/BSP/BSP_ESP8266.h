#ifndef __ESP8266_H__
#define __ESP8266_H__


#ifdef __cplusplus__
extern "C" {
#endif 


#include "stm32f4xx.h"
#include "stm32f4xx_hal.h"
#include "usart.h"
#include "Com_Debug.h"

//*******************FREERTOS******************** */
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "task.h"


//*********************************************** */


#define ESP8266_WIFI_INFO		"AT+CWJAP=\"iPhone13Pro\",\"chean666\"\r\n"
#define ESP8266_ONENET_INFO		"AT+CIPSTART=0,\"TCP\",\"mqtts.heclouds.com\",1883\r\n"
    
		
// #define OTA_VERSION_CHEACK_URL "AT+HTTPCLIENT=2,0,\"http://iot-api.heclouds.com/fuse-ota/H14gVsQnXZ/device1/check?\
// type=1&version=1.0\",\"\",\"\",1,\"Authorization: version=2018-10-31&res=products%2FOfjy3iZQ4m%2Fdevices%2FF407VET6&et=1956499200&method=md5&sign=JWqWZGHAbWJwT0ZIkWng%2FA%3D%3D\"\r\n"


		
#define _Bool  uint8_t

#define REV_OK		0	//接收完成
#define REV_WAIT	1	//接收等待

#define ESP8266_EN_GPIO_PORT GPIOB
#define ESP8266_EN_GPIO_PIN GPIO_PIN_6

#define ESP8266_RST_GPIO_PORT GPIOB
#define ESP8266_RST_GPIO_PIN GPIO_PIN_7

#define ESP8266_EN_HIGH  ( HAL_GPIO_WritePin(ESP8266_EN_GPIO_PORT,ESP8266_EN_GPIO_PIN,GPIO_PIN_SET) )
#define ESP8266_EN_LOW   ( HAL_GPIO_WritePin(ESP8266_EN_GPIO_PORT,ESP8266_EN_GPIO_PIN,GPIO_PIN_RESET) )

#define ESP8266_RST_HIGH  ( HAL_GPIO_WritePin(ESP8266_RST_GPIO_PORT,ESP8266_RST_GPIO_PIN,GPIO_PIN_SET) )
#define ESP8266_RST_LOW   ( HAL_GPIO_WritePin(ESP8266_RST_GPIO_PORT,ESP8266_RST_GPIO_PIN,GPIO_PIN_RESET) )


extern uint8_t RX_CH;
extern uint8_t esp8266_RX_BUF[1024];
extern uint16_t RX_Len;

extern UART_HandleTypeDef huart5;

#define BSP_ESP8266_UART_HANDLE (&huart5)


void ESP8266_Clear(void);

uint8_t ESP8266_Init(void);
 
void ESP8266_Close(void);

uint8_t ESP8266_SendData(uint8_t link_id, uint8_t *data, uint32_t len);

uint8_t ESP8266_RE_CONNECT_ONENET(void);

unsigned char *ESP8266_GetIPD(uint8_t *data,uint32_t len,unsigned short timeOut);

_Bool ESP8266_SendCmd(char *cmd, char *res);

void BSP_ESP8266_GET_RX_DATA_LEN(uint16_t size);

uint8_t* BSP_ESP8266_GET_RX_DATA(void);

//uint8_t Wifi_check_OTA_Version(void);

#ifdef __cplusplus__
}
#endif


#endif


