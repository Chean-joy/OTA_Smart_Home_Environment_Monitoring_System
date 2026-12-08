#include "BSP_BLE.h"

#include "string.h"

/* BLE 接收队列句柄：头文件中只有 extern 声明，这里才是唯一定义 */
QueueHandle_t BSP_BLE_RX_QUEUE_HANDLE = NULL;

//用来接收手机发来的通信协议
static uint8_t RX_BLE_Data_BUFF[20]; //防止编译器优化

static uint16_t RX_BLE_Data_Len = 0; //防止编译器优化

// uint8_t BSP_BLE_RX_COMPLETE_FLAG = 0;

void BSP_BLE_Init(void)
{
    //串口已经在MX_USART2_UART_Init()中初始化，这里不再重复初始化
    HAL_UARTEx_ReceiveToIdle_IT(BSP_BLE_UART_HANDLE,RX_BLE_Data_BUFF,20);
}

//static uint8_t BSP_BLE_Buffer[30];
void BSP_BLE_Send(const uint8_t *pData, uint16_t size)
{
    HAL_UART_Transmit(BSP_BLE_UART_HANDLE, pData, size, 1000);    
}

//----------------------------------
//  对于接收到的蓝牙数据,你可以自拟一个通信协议来解析数据
//  
//----------------------------------

void BSP_BLE_GET_RX_DATA(void)
{
		/* 用来打印数据(print) 或者用来赋值数据(memcpy)*/
    BSP_BLE_Send(RX_BLE_Data_BUFF,RX_BLE_Data_Len);
}

void BSP_BLE_GET_RX_DATA_LEN(uint16_t size)
{
	RX_BLE_Data_Len = size;
}

uint8_t * BSP_BLE_GET_RX_DATA_BUFF(void)
{
	return (&RX_BLE_Data_BUFF[0]);
}





