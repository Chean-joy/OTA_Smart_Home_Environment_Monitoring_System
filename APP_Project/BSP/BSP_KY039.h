 #ifndef __BSP_KY039_H__
#define __BSP_KY039_H__


#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "adc.h"
//血氧检测模块 ADC2 PC3 CHANNEL  13

#define KY039_ADC    ADC2
#define KY039_ADC_CHANNEL ADC_CHANNEL_13
#define KY039_ADC_HANDLER  (&hadc2)

#define KY039_Pin GPIO_PIN_0
#define KY039_GPIO_Port GPIOA

void KY039_Init(void);
uint16_t KY039_Get_Vlaue(void);
uint16_t KY_0039_ADC_Filter_mdeian(void);

#ifdef __cplusplus
}
#endif

#endif

