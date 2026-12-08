#ifndef __BSP_LCD_H
#define __BSP_LCD_H


#include "stm32f4xx.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_spi.h"

#include "delay.h"

/* 物理分辨率（硬件固定） */
#define LCD_WIDTH   240
#define LCD_HEIGHT  320

/* 旋转模式 */
#define LCD_ROTATION_0    0   /* 竖屏 240×320 */
#define LCD_ROTATION_90   1   /* 横屏 320×240 */
#define LCD_ROTATION_180  2   /* 竖屏翻转 240×320 */
#define LCD_ROTATION_270  3   /* 横屏翻转 320×240 */

/* 标准库 GPIO 操作宏 */
#define LCD_CS_LOW()   GPIO_ResetBits(GPIOA, GPIO_Pin_4)
#define LCD_CS_HIGH()  GPIO_SetBits(GPIOA, GPIO_Pin_4)

#define LCD_DC_LOW()   GPIO_ResetBits(GPIOA, GPIO_Pin_2)
#define LCD_DC_HIGH()  GPIO_SetBits(GPIOA, GPIO_Pin_2)

#define LCD_RST_LOW()  GPIO_ResetBits(GPIOA, GPIO_Pin_1)
#define LCD_RST_HIGH() GPIO_SetBits(GPIOA, GPIO_Pin_1)

/* 外部提供的毫秒级延时函数，需根据你的工程自行替换 */

void LCD_SPI_Init(void);
void LCD_Init(void);

void LCD_WriteCmd(uint8_t cmd);
void LCD_WriteData(uint8_t data);

void LCD_SetAddress(uint16_t x1, uint16_t y1,
                    uint16_t x2, uint16_t y2);

void LCD_SetRotation(uint8_t rotation);
uint8_t LCD_GetRotation(void);

uint16_t LCD_GetWidth(void);
uint16_t LCD_GetHeight(void);

void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void LCD_FillArea(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                  const uint16_t *color_p);
void LCD_Clear(uint16_t color);

// 显示单个字符 (x,y:起始坐标; chr:字符; fc:字体颜色; bc:背景颜色; mode: 0-非叠加模式(有背景), 1-叠加模式(无背景透明))
void LCD_ShowChar(uint16_t x, uint16_t y, char chr, uint16_t fc, uint16_t bc, uint8_t mode);


// 显示字符串
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t mode);

#endif

