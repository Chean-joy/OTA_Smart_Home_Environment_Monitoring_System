#include "BSP_BUZZLE.h"

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "task.h"

void BSP_BUZZLE_Init(void)
{
    //GPIO的驱动已经在MX_Init中完成

    //设置占空比
    BSP_BUZZLE_SET_DUTY(600);
    //开启BSP_BUZZLE;
    BSP_BUZZLE_START;
}

void BSP_BUZZLE_Stop(void)
{
    BSP_BUZZLE_SET_DUTY(0);
    //开启BSP_BUZZLE;
    BSP_BUZZLE_STOP;
}

void BSP_BUZZLE_WARNING_VOICE(void)
{
    uint16_t duty = 0;

    for(duty = 0; duty < 1000; duty += 50)
    {
        BSP_BUZZLE_SET_DUTY(duty);
        // HAL_Delay(10);
        vTaskDelay(10);
    }

    for(duty = 1000; duty > 0; duty -= 50)
    {
        BSP_BUZZLE_SET_DUTY(duty);
        // HAL_Delay(10);
        vTaskDelay(10);
    }

}

