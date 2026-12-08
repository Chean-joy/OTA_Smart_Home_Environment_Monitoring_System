#include "BSP_LCD.h"


extern SPI_HandleTypeDef hspi1;

/* ── 旋转状态 ─────────────────────────── */
static uint8_t  lcd_rotation = 0;           /* 当前旋转模式 */
static uint16_t lcd_width    = LCD_WIDTH;   /* 逻辑宽度  */
static uint16_t lcd_height   = LCD_HEIGHT;  /* 逻辑高度  */

/* 各旋转模式对应的 MADCTL 寄存器值 */
static const uint8_t madctl_tbl[4] = {
    0x00,   /* 0°   竖屏 240×320         */
    0x60,   /* 90°  横屏 320×240 MX|MV   */
    0xC0,   /* 180° 竖屏 240×320 MX|MY   */
    0xA0    /* 270° 横屏 320×240 MY|MV   */
};


/* ── SPI 底层 ─────────────────────────── */
static void LCD_SPI_Send(uint8_t data)
{
    HAL_SPI_Transmit(&hspi1, &data, 1, 100);
}


/* ── 基础读写 ─────────────────────────── */
void LCD_WriteCmd(uint8_t cmd)
{
    LCD_CS_LOW();
    LCD_DC_LOW();
    LCD_SPI_Send(cmd);
    LCD_CS_HIGH();
}

void LCD_WriteData(uint8_t data)
{
    LCD_CS_LOW();
    LCD_DC_HIGH();
    LCD_SPI_Send(data);
    LCD_CS_HIGH();
}


/* ── 复位 ─────────────────────────────── */
void LCD_Reset(void)
{
    LCD_RST_LOW();
    HAL_Delay(20);
    LCD_RST_HIGH();
    HAL_Delay(100);
}


/* ── 初始化 ───────────────────────────── */
void LCD_Init(void)
{
    LCD_Reset();

    LCD_WriteCmd(0x01);     /* 软件复位 */
    HAL_Delay(100);

    LCD_WriteCmd(0x28);     /* Display OFF */

    /* 电源控制 */
    LCD_WriteCmd(0xCF);
    LCD_WriteData(0x00);
    LCD_WriteData(0xC1);
    LCD_WriteData(0x30);

    LCD_WriteCmd(0xED);
    LCD_WriteData(0x64);
    LCD_WriteData(0x03);
    LCD_WriteData(0x12);
    LCD_WriteData(0x81);

    LCD_WriteCmd(0xE8);
    LCD_WriteData(0x85);
    LCD_WriteData(0x00);
    LCD_WriteData(0x78);

    LCD_WriteCmd(0xCB);
    LCD_WriteData(0x39);
    LCD_WriteData(0x2C);
    LCD_WriteData(0x00);
    LCD_WriteData(0x34);
    LCD_WriteData(0x02);

    /* Memory Access Control — 由 LCD_SetRotation 写入 */
    LCD_SetRotation(LCD_ROTATION_0);

    /* Pixel Format: RGB565 */
    LCD_WriteCmd(0x3A);
    LCD_WriteData(0x55);

    /* Frame rate */
    LCD_WriteCmd(0xB1);
    LCD_WriteData(0x00);
    LCD_WriteData(0x18);

    /* Gamma */
    LCD_WriteCmd(0x26);
    LCD_WriteData(0x01);

    LCD_WriteCmd(0x11);     /* Sleep Out */
    HAL_Delay(120);

    LCD_WriteCmd(0x29);     /* Display ON */

    LCD_Clear(0x0000);      /* 默认黑屏 */
}


/* ── 旋转设置 ─────────────────────────── */
/**
 * @brief  设置屏幕旋转方向
 * @param  rotation: LCD_ROTATION_0 / _90 / _180 / _270
 * @note   调用后逻辑宽高自动更新，无需手动修改坐标代码
 */
void LCD_SetRotation(uint8_t rotation)
{
    rotation &= 3;
    lcd_rotation = rotation;

    LCD_WriteCmd(0x36);
    LCD_WriteData(madctl_tbl[rotation]);

    /* 横屏时交换宽高 */
    if (rotation == LCD_ROTATION_90 || rotation == LCD_ROTATION_270) {
        lcd_width  = LCD_HEIGHT;   /* 320 */
        lcd_height = LCD_WIDTH;    /* 240 */
    } else {
        lcd_width  = LCD_WIDTH;    /* 240 */
        lcd_height = LCD_HEIGHT;   /* 320 */
    }
}

uint8_t LCD_GetRotation(void)
{
    return lcd_rotation;
}

uint16_t LCD_GetWidth(void)
{
    return lcd_width;
}

uint16_t LCD_GetHeight(void)
{
    return lcd_height;
}


/* ── 地址窗口（带旋转坐标变换）────────── */
/**
 * @brief  设置显存写入窗口
 * @param  x1, y1: 起始坐标（逻辑坐标）
 * @param  x2, y2: 结束坐标（逻辑坐标）
 * @note   内部根据当前旋转模式完成逻辑→物理坐标映射
 */
void LCD_SetAddress(uint16_t x1, uint16_t y1,
                    uint16_t x2, uint16_t y2)
{
    uint16_t col_start, col_end, row_start, row_end;

    switch (lcd_rotation) {

    case LCD_ROTATION_0:
        /* 竖屏 240×320：逻辑 = 物理 */
        col_start = x1;   col_end = x2;
        row_start = y1;   row_end = y2;
        break;

    case LCD_ROTATION_90:
        /* 横屏 320×240  MX|MV: X→行, Y→列(反) */
        col_start = lcd_height - 1 - y2;
        col_end   = lcd_height - 1 - y1;
        row_start = x1;
        row_end   = x2;
        break;

    case LCD_ROTATION_180:
        /* 竖屏翻转 240×320  MX|MY: X/Y 均反转 */
        col_start = lcd_width  - 1 - x2;
        col_end   = lcd_width  - 1 - x1;
        row_start = lcd_height - 1 - y2;
        row_end   = lcd_height - 1 - y1;
        break;

    case LCD_ROTATION_270:
        /* 横屏翻转 320×240  MY|MV: X→行(反), Y→列 */
        col_start = y1;
        col_end   = y2;
        row_start = lcd_width  - 1 - x2;
        row_end   = lcd_width  - 1 - x1;
        break;
    }

    /* CASET — 列地址 */
    LCD_WriteCmd(0x2A);
    LCD_WriteData(col_start >> 8);
    LCD_WriteData(col_start);
    LCD_WriteData(col_end >> 8);
    LCD_WriteData(col_end);

    /* PASET — 行地址 */
    LCD_WriteCmd(0x2B);
    LCD_WriteData(row_start >> 8);
    LCD_WriteData(row_start);
    LCD_WriteData(row_end >> 8);
    LCD_WriteData(row_end);

    /* Memory Write */
    LCD_WriteCmd(0x2C);
}


/* ── 画点 ─────────────────────────────── */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_SetAddress(x, y, x, y);

    LCD_WriteData(color >> 8);
    LCD_WriteData(color);
}


/* ── 区域填充（供 LVGL disp_flush 调用）── */
/**
 * @brief  向指定矩形区域批量写入像素数据
 * @note   横屏模式(MV=1)时 GRAM 为列优先填充，与 LVGL 行优先数据不匹配，
 *         需按行分段写入来避免画面转置
 * @note   像素数据写入期间 CS 保持低电平，避免 ILI9341 误判为传输结束
 */
void LCD_FillArea(uint16_t x1, uint16_t y1,
                  uint16_t x2, uint16_t y2,
                  const uint16_t *color_p)
{
    uint32_t x, y;
    uint32_t w = (uint32_t)(x2 - x1) + 1;
    uint32_t h = (uint32_t)(y2 - y1) + 1;

    /* 竖屏模式(rotation 0/180)：GRAM 填充顺序 = LVGL 数据顺序，直接整块写入 */
    if (lcd_rotation == LCD_ROTATION_0 || lcd_rotation == LCD_ROTATION_180) {
        uint32_t total = w * h;
        LCD_SetAddress(x1, y1, x2, y2);
        /* ── 关键：CS 保持低电平，连续写入全部像素数据 ── */
        LCD_CS_LOW();
        LCD_DC_HIGH();
        for (uint32_t i = 0; i < total; i++) {
            LCD_SPI_Send(color_p[i] >> 8);
            LCD_SPI_Send(color_p[i]);
        }
        LCD_CS_HIGH();
        return;
    }

    /* 横屏模式(rotation 90/270)：按行分段写入，每行一次 SetAddress */
    for (y = y1; y <= y2; y++) {
        LCD_SetAddress(x1, y, x2, y);           /* 单行窗口 */
        LCD_CS_LOW();
        LCD_DC_HIGH();
        for (x = 0; x < w; x++) {
            LCD_SPI_Send((*color_p) >> 8);
            LCD_SPI_Send((*color_p));
            color_p++;
        }
        LCD_CS_HIGH();
    }
}


/* ── 清屏 ─────────────────────────────── */
void LCD_Clear(uint16_t color)
{
    uint32_t i;
    uint32_t total = (uint32_t)lcd_width * lcd_height;

    LCD_SetAddress(0, 0, lcd_width - 1, lcd_height - 1);

    /* CS 保持低电平，连续写入全部像素 */
    LCD_CS_LOW();
    LCD_DC_HIGH();
    for (i = 0; i < total; i++) {
        LCD_SPI_Send(color >> 8);
        LCD_SPI_Send(color);
    }
    LCD_CS_HIGH();
}
