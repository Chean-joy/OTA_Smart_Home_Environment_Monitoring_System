#include "Com_Debug.h"
#include <stdint.h>

int fputc(int ch,FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}


// 微秒延时，基于NOP循环，每个循环消耗2个周期（subs + bne）
__asm void Delay_us(uint32_t us) {
    // 计算循环次数：us * (168/2) = us * 84
    ldr     r1, =55
    mul     r0, r0, r1          // r0 = us * 84
loop
    subs    r0, r0, #1          // 减1，耗时1周期
    bne     loop                // 若不为0跳转，耗时1周期（跳转时）
    bx      lr                  // 返回
}
// 毫秒延时
void Delay_ms(uint32_t ms) {
    while (ms--) {
        Delay_us(1000);
    }
}

