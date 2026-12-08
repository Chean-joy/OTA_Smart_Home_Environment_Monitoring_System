#ifndef __BSP_KEY_H__
#define __BSP_KEY_H__

#include "stdio.h"
#include "stm32f4xx.h"

//PE10 Îª°´Å¥Òý½Å

extern volatile uint8_t g_timer_5s_flag;

void BSP_Key_Init(void);

uint8_t BSP_Key_Get_State(void);

void TIM6_5S_Init(void);

void BSP_TIM_SWITCH_ON(void);



#endif

