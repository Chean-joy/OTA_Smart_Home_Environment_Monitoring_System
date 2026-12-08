#include "Com_IAP.h"
#include "stm32f4xx_hal.h"

// 偏移量：即 APP 程序在 Flash 中的起始地址 - 0x08000000
// 例如 Bootloader 占 64KB，APP 从 0x08004000 开始，则 VECTOR_OFFSET = 0x10000
#define VECTOR_OFFSET   0xC000

/**
 * @brief  IAP 初始化：重定向中断向量表并开中断
 *         此函数应在 APP 程序的 main() 中、SystemInit() 之后调用
 */
void iap_init_irq(void)
{
    // 将中断向量表基址设置为 APP 程序的起始地址
    // 直接将中断向量表基址重定向到 APP 区
    SCB->VTOR = FLASH_BASE | VECTOR_OFFSET;
    __DSB();    // 确保 VTOR 写入完成后再开中断
    // 启用全局中断
    __enable_irq();
}

/**
 * @brief  软复位，跳回 Bootloader
 *         关闭中断后触发系统复位，芯片会从 Bootloader 的复位向量重新开始执行
 */
void iap_reset_to_boot(void)
{
    // 关闭全局中断，避免复位期间有中断触发
    __disable_irq();
    // 触发系统复位（HAL 库封装了 CMSIS 的 NVIC_SystemReset）
    HAL_NVIC_SystemReset();
}







