#ifndef __BSP_RGB_LED_H__
#define __BSP_RGB_LED_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx.h"
#include "tim.h"

//------------------------------
//R : TIM3 CH1 PC6控制
//G : TIM4 CH1 PD12控制
//B : TIM5 CH4 PA3控制
//-------------------------------

extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;

#define RGB_LED_R_CHANNEL TIM_CHANNEL_1
#define RGB_LED_R_TIM (&htim3)

#define RGB_LED_G_CHANNEL TIM_CHANNEL_1
#define RGB_LED_G_TIM (&htim4)  

#define RGB_LED_B_CHANNEL TIM_CHANNEL_4
#define RGB_LED_B_TIM (&htim5)

#define RGB_LED_R_OPEN ( HAL_TIM_PWM_Start(RGB_LED_R_TIM, RGB_LED_R_CHANNEL) )
#define RGB_LED_G_OPEN ( HAL_TIM_PWM_Start(RGB_LED_G_TIM, RGB_LED_G_CHANNEL) )
#define RGB_LED_B_OPEN ( HAL_TIM_PWM_Start(RGB_LED_B_TIM, RGB_LED_B_CHANNEL) )

#define RGB_LED_R_CLOSE ( HAL_TIM_PWM_Stop(RGB_LED_R_TIM, RGB_LED_R_CHANNEL) )
#define RGB_LED_G_CLOSE ( HAL_TIM_PWM_Stop(RGB_LED_G_TIM, RGB_LED_G_CHANNEL) )
#define RGB_LED_B_CLOSE ( HAL_TIM_PWM_Stop(RGB_LED_B_TIM, RGB_LED_B_CHANNEL) )


//范围 0 ~ 1000-1
#define RGB_LED_SET_R_VALUE(x) ( __HAL_TIM_SET_COMPARE(RGB_LED_R_TIM, RGB_LED_R_CHANNEL, x) )
#define RGB_LED_SET_G_VALUE(x) ( __HAL_TIM_SET_COMPARE(RGB_LED_G_TIM, RGB_LED_G_CHANNEL, x) )
#define RGB_LED_SET_B_VALUE(x) ( __HAL_TIM_SET_COMPARE(RGB_LED_B_TIM, RGB_LED_B_CHANNEL, x) ) 


void RGB_LED_Init(void);

void RGB_LED_Close(void);

void RGB_LED_Set(uint16_t red, uint16_t green, uint16_t blue);


#ifdef __cplusplus
}
#endif
#endif


