#ifndef __COM_DEBUG_H__
#define __COM_DEBUG_H__ 
    
#ifdef __cplusplus
extern "C" {
#endif


#include "stm32f4xx_hal.h"

#include <stdio.h>
#include "usart.h"

#define DEBUG_ENABLED 1

#if DEBUG_ENABLED
#define DEBUG_Print(x,...) printf("[%s:%s:%d]" x "\n",\
    __FILE__,\
    __FUNCTION__,\
    __LINE__,\
    ##__VA_ARGS__)
#else
#define DEBUG_Print(...)
#endif

void Delay_ms(uint32_t ms);

void Delay_us(uint32_t us);

void Delay_s(uint32_t s);

#ifdef __cplusplus
}
#endif


#endif
