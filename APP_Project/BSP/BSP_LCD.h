#ifndef __LCD_H
#define __LCD_H

#include "stm32f4xx_hal.h"


/* 物理分辨率（硬件固定） */
#define LCD_WIDTH   240
#define LCD_HEIGHT  320


/* 旋转模式 */
#define LCD_ROTATION_0    0   /* 竖屏 240×320 */
#define LCD_ROTATION_90   1   /* 横屏 320×240 */
#define LCD_ROTATION_180  2   /* 竖屏翻转 240×320 */
#define LCD_ROTATION_270  3   /* 横屏翻转 320×240 */


#define LCD_CS_LOW()   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define LCD_CS_HIGH()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)

#define LCD_DC_LOW()   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET)
#define LCD_DC_HIGH()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET)

#define LCD_RST_LOW()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET)
#define LCD_RST_HIGH() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET)


/*

| 颜色   | RGB565值  |
| ------ | --------- |
| 红色   | `0xF800`  |
| 绿色   | `0x07E0`  |
| 蓝色   | `0x001F`  |
| 白色   | `0xFFFF`  |
| 黑色   | `0x0000`  |
| 黄色   | `0xFFE0`  |
| 青色   | `0x07FF`  |
| 紫色   | `0xF81F`  |
| 灰色   | `0x8410`  |

*/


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


#endif
