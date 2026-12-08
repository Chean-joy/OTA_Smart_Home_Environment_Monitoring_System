#include "BSP_KY_018.h"

//C库
#include "string.h"
#include "math.h"

extern ADC_HandleTypeDef hadc1;

void KY_018_Init(void)
{
    //GPIO引脚配置已经在MX_ADC1_Init()中完成，这里不再重复配置
    // //矫正ADC模块
    // HAL_ADCEx_Calibration_Start();
    //开启adc转换
    HAL_ADC_Start(&hadc1);
}

static uint16_t ADC_Valuebuff[10] = {0};
uint16_t KY_018_Read(void)
{
    HAL_ADC_Start(&hadc1); // 启动ADC转换

    uint16_t adc_value = 0;

    if (HAL_ADC_PollForConversion(&hadc1, 1000) == HAL_OK) // 等待转换完成
    {
        adc_value = HAL_ADC_GetValue(&hadc1); // 获取转换结果
    }
    else
    {
        return 0;   //转换失败或者超时
    }

    return adc_value;
}

//滤波中值算法
uint16_t KY_018_ADC_Filter_mdeian(void)
{
    for(int i = 0; i < 10; i++)
    {
        ADC_Valuebuff[i] = 0;

        if(KY_018_Read() != 0)
        {
            ADC_Valuebuff[i] = KY_018_Read();
        }

        // DEBUG_Print("ADC_Valuebuff[%d]: %d\r\n", i, ADC_Valuebuff[i]);
        
    }
    //冒泡排序
    for (int i = 0; i < 10; i++)
    {
        for (int j = 0; j < 10 - i - 1; j++)
        {
            if (ADC_Valuebuff[j] > ADC_Valuebuff[j + 1])
            {
                uint16_t temp = ADC_Valuebuff[j];
                ADC_Valuebuff[j] = ADC_Valuebuff[j + 1];
                ADC_Valuebuff[j + 1] = temp;
            }
        }
    }
    uint16_t filter_Value = ADC_Valuebuff[5];
    return filter_Value;
}



