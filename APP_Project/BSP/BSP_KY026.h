#ifndef __BSP_KY026_H__
#define __BSP_KY026_H__

#include "stm32f407xx.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

//火焰检测模块 PE 8
#define KY026_GPIO_PORT GPIOE
// #define KY026_GPIO_PIN  GPIO_PIN_8
#define KY026_GPIO_PIN  GPIO_PIN_8
#define KY026_GPIO_READ_STATE HAL_GPIO_ReadPin(KY026_GPIO_PORT, KY026_GPIO_PIN)


void KY026_Init(void);
void KY026_DeInit(void);

//----------------------------
// 函数声明 : KY026_Read_file_flag
// 描述    : 读取火焰检测模块状态
// 参数    : 无
// 返回值 : 1:异常 0:正常
//--------------------------------
uint8_t KY026_Read_fire_flag(void);

#ifdef __cplusplus
}
#endif

#endif
