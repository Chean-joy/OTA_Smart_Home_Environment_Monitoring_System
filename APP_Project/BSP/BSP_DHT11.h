#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "gpio.h"
#include "Com_Debug.h"

#define DHT11_PORT GPIOB
#define DHT11_PIN GPIO_PIN_0 //开漏输出
#define DHT11_HIGH HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET)
#define DHT11_LOW HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET)
#define DHT11_READ HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN)

typedef struct {
    uint8_t  humidity_int;      // 湿度整数部分
    uint8_t  humidity_dec;      // 湿度小数部分 (DHT11 通常为 0)
    uint8_t  temperature_int;   // 温度整数部分
    uint8_t  temperature_dec;   // 温度小数部分 (DHT11 通常为 0)
    uint8_t  checksum;          // 校验和
    uint8_t  error;             // 0=成功, 1=读取失败
} DHT11_Data_t;

void     DHT11_Init(void);
uint8_t  DHT11_Read(DHT11_Data_t *pData);


#ifdef __cplusplus
}
#endif


#endif


