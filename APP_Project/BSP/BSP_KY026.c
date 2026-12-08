#include "BSP_KY026.h"


//----------------------------
// 函数声明 : KY026_Read_file_flag
// 描述    : 读取火焰检测模块状态
// 参数    : 无
// 返回值 : 1:异常 0:正常
//--------------------------------
uint8_t KY026_Read_fire_flag(void)
{
    if( KY026_GPIO_READ_STATE == GPIO_PIN_SET)
    {
        return 1;
    }

    return 0;
}


