#ifndef BSP_SW_EXTI_H
#define BSP_SW_EXTI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx.h"
#include "stm32f4xx_hal.h"

#include "Com_Debug.h"

#define SW_EXTI_GPIO_Port GPIOE
#define SW_EXTI_Pin GPIO_PIN_10
#define SW_EXTI_GET_STATE HAL_GPIO_ReadPin(SW_EXTI_GPIO_Port, SW_EXTI_Pin)

uint8_t BSP_SW_EXTI_JUDGE_UP(void);

#ifdef __cplusplus
}
#endif

#endif

