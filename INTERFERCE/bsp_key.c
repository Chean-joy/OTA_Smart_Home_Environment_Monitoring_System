#include "bsp_key.h"

#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"

/* 定义一个全局标志位，主循环通过判断它来执行 5s 任务 */
volatile uint8_t g_timer_5s_flag = 0;

/**
 * @brief 初始化 TIM6 为 5 秒定时
 * @note  TIM6 时钟为 84MHz
 *       预分频 8400，计数频率为 10KHz (0.1ms)
 *       自动重装载值 50000，即 50000 * 0.1ms = 5000ms = 5s
 */
void TIM6_5S_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 开启 TIM6 时钟 (APB1) */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);

    /* 2. 定时器基础配置 */
    // 计算方式: 84,000,000 / 8400 = 10,000 Hz (即 0.1ms 计一次数)
    // 50,000 * 0.1ms = 5,000ms = 5s
    TIM_TimeBaseStructure.TIM_Prescaler = 8400 - 1;     // 预分频器
    TIM_TimeBaseStructure.TIM_Period = 50000 - 1;       // 自动重装载值
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; // 向上计数
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);

    /* 3. 清除溢出中断标志，并开启 TIM6 更新中断 */
    TIM_ClearFlag(TIM6, TIM_FLAG_Update);
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);

    /* 4. 配置 NVIC 中断优先级 */
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn; // 注意：F4 中 TIM6 和 DAC 共用一个中断向量
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

	//开启单脉冲模式
		TIM_SelectOnePulseMode(TIM6, TIM_OPMode_Single);
    /* 5. 启动定时器 */
//    TIM_Cmd(TIM6, ENABLE);
}

void BSP_TIM_SWITCH_ON(void)
{
		TIM_Cmd(TIM6, ENABLE);
}


void BSP_Key_Init(void)
{
	
		GPIO_InitTypeDef GPIO_InitStructure = {0};
    /* 使能 GPIO 时钟（F4 用 AHB1，不是 F1 的 APB2） */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE,ENABLE);
		
		GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
		GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN ;       /* 输入模式 */
		GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;    /* 无上下拉 */
		GPIO_Init(GPIOE, &GPIO_InitStructure);
}

uint8_t BSP_Key_Get_State(void)
{
		return GPIO_ReadInputDataBit(GPIOE,GPIO_Pin_10);
}

extern volatile uint8_t g_timer_5s_flag;

/**
 * @brief TIM6 全局中断服务函数
 * @note  在 F407 标准库中，TIM6 的中断入口叫 TIM6_DAC_IRQHandler
 */
void TIM6_DAC_IRQHandler(void)
{
    /* 检查更新中断标志位 */
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
        /* 清除标志位 */
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
        
        /* 置位 5 秒标志，通知主循环 */
        g_timer_5s_flag = 1;
    }
}

