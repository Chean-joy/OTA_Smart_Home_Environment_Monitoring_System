#ifndef __BSP_BLE_H__
#define __BSP_BLE_H__

#ifdef __cplusplus
extern "C" {
#endif 

//**********FREERTOS************** */
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "queue.h"

extern QueueHandle_t BSP_BLE_RX_QUEUE_HANDLE;
//******************************** */

#include "usart.h"

extern UART_HandleTypeDef huart2;

#define BSP_BLE_UART_HANDLE (&huart2)

void BSP_BLE_Init(void); //蓝牙串口已经初始化

void BSP_BLE_Send(const uint8_t *pData, uint16_t size);

void BSP_BLE_GET_RX_DATA(void);

void BSP_BLE_GET_RX_DATA_LEN(uint16_t size);

uint8_t * BSP_BLE_GET_RX_DATA_BUFF(void);

#ifdef __cplusplus
}
#endif

#endif


