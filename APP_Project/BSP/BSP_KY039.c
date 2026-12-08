#include "BSP_KY039.h"

void KY039_Init(void)
{
    //开启ADC
    HAL_ADC_Start(KY039_ADC_HANDLER);
}

// static uint16_t KY039_Valuebuff[10] = {0};

static uint16_t adc_value_last = 0;

static uint16_t adc_value_now = 0;

static uint16_t adc_value_filter = 0;
uint16_t KY039_Get_Vlaue(void)
{
    adc_value_filter = adc_value_now;

    HAL_ADC_Start(KY039_ADC_HANDLER); // 启动ADC转换

    if (HAL_ADC_PollForConversion(KY039_ADC_HANDLER, 1000) == HAL_OK) // 等待转换完成
    {
        adc_value_last = HAL_ADC_GetValue(KY039_ADC_HANDLER); // 获取转换结果
    }
    else
    {
        return 0;   //转换失败或者超时
    }

    adc_value_now = (0.3 * adc_value_last + 0.7 * adc_value_now); //一阶低通滤波算法

    if (adc_value_now < 2900)
    {
       adc_value_filter = 0;
    }
    else
    {
        adc_value_filter = adc_value_now - 2900;
    }

    return (adc_value_filter / 2);
}

// uint16_t KY_0039_ADC_Filter_mdeian(void)
// {
//     for(int i = 0; i < 10; i++)
//     {
//         KY039_Valuebuff[i] = 0;

//         if(KY039_Get_Vlaue() != 0)
//         {
//             KY039_Valuebuff[i] = KY039_Get_Vlaue();
//         }

//         // DEBUG_Print("ADC_Valuebuff[%d]: %d\r\n", i, ADC_Valuebuff[i]);
        
//     }
//     //冒泡排序
//     for (int i = 0; i < 10; i++)
//     {
//         for (int j = 0; j < 10 - i - 1; j++)
//         {
//             if (KY039_Valuebuff[j] > KY039_Valuebuff[j + 1])
//             {
//                 uint16_t temp = KY039_Valuebuff[j];
//                 KY039_Valuebuff[j] = KY039_Valuebuff[j + 1];
//                 KY039_Valuebuff[j + 1] = temp;
//             }
//         }
//     }
//     uint16_t filter_Value = KY039_Valuebuff[5];
//     return filter_Value;
// }


