#include "BSP_SW_EXTI.h"

uint8_t BSP_SW_EXTI_JUDGE_UP(void)
{
    //阻塞延时10ms
    Delay_ms(10);
    //获取引脚数据
    GPIO_PinState State = SW_EXTI_GET_STATE;

    if(State == GPIO_PIN_SET)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}



