#ifndef __BSP_KY_018_H__
#define __BSP_KY_018_H__

#ifdef __cplusplus
extern "C" {
#endif


#include "stm32f4xx.h"
#include "adc.h"
#include "Com_Debug.h"


#define KY_018_GPIO_PORT  GPIOC
#define KY_018_GPIO_PIN   GPIO_PIN_4
#define KY_018_ADC_CHANNEL  ADC_CHANNEL_14  // ADC1 通道14


void KY_018_Init(void);
uint16_t KY_018_Read(void);
uint16_t KY_018_ADC_Filter_mdeian(void);

#ifdef __cplusplus
}
#endif

#endif



