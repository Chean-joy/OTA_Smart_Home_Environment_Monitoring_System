#include "BSP_RGB_LED.h"


void RGB_LED_Init(void)
{
    RGB_LED_R_OPEN;
    RGB_LED_G_OPEN;
    RGB_LED_B_OPEN;
}

void RGB_LED_Close(void)
{
    RGB_LED_R_CLOSE;
    RGB_LED_G_CLOSE;
    RGB_LED_B_CLOSE;
}


void RGB_LED_Set(uint16_t red, uint16_t green, uint16_t blue)
{
    RGB_LED_SET_R_VALUE(red);
    RGB_LED_SET_G_VALUE(green);
    RGB_LED_SET_B_VALUE(blue);
}






