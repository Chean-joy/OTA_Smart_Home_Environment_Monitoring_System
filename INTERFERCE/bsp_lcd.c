#include "bsp_lcd.h"

#include "ascii.h"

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

/* ============================================================
 * 硬件 SPI1 及 GPIO 初始化
 * PA5 -> SPI1_SCK
 * PA7 -> SPI1_MOSI
 * PA4 -> CS, PA2 -> DC, PA1 -> RST
 * ============================================================ */
void LCD_SPI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    SPI_InitTypeDef  SPI_InitStructure;

    /* 1. 开启时钟：GPIOA 和 SPI1 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);

    /* 2. 配置 SPI1 引脚复用 (PA5, PA7) */
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource5, GPIO_AF_SPI1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_SPI1);

    /* 3. 配置 PA5(SCK), PA7(MOSI) 为复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;    /* 100MHz，保证刷屏速度 */
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 4. 配置控制引脚 PA4(CS), PA2(DC), PA1(RST) 为通用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Fast_Speed;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 默认拉高 CS 和 RST */
    LCD_CS_HIGH();
    LCD_RST_HIGH();

    /* 5. 配置 SPI1 参数 */
    SPI_InitStructure.SPI_Direction         = SPI_Direction_1Line_Tx;  /* 只发不收，节省资源 */
    SPI_InitStructure.SPI_Mode              = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize          = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL              = SPI_CPOL_Low;  /* 改为 Mode 0 */
    SPI_InitStructure.SPI_CPHA              = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_16; /* 降速测试 84M/16 = 5.25MHz */
    SPI_InitStructure.SPI_NSS               = SPI_NSS_Soft;            /* 软件控制 CS */
    SPI_InitStructure.SPI_FirstBit          = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial     = 7;
    SPI_Init(SPI1, &SPI_InitStructure);

    /* 6. 使能 SPI1 */
    SPI_Cmd(SPI1, ENABLE);
}

/* ── SPI 底层发送 ─────────────────────── */
static void LCD_SPI_Send(uint8_t data)
{
    /* 等待发送缓冲区空 */
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);
    /* 发送数据 */
    SPI_I2S_SendData(SPI1, data);
    /* 等待 SPI 总线空闲（防止高速连续发送时丢数据） */
    while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_BSY) == SET);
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
    delay_ms(20);
    LCD_RST_HIGH();
    delay_ms(100);
}

/* ── 初始化 ───────────────────────────── */
void LCD_Init(void)
{
    /* 必须先初始化 SPI 硬件 */
    LCD_SPI_Init();

    LCD_Reset();

    LCD_WriteCmd(0x01);     /* 软件复位 */
    delay_ms(100);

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
    delay_ms(120);

    LCD_WriteCmd(0x29);     /* Display ON */

    LCD_Clear(0x0000);      /* 默认黑屏 */
}

/* ── 旋转设置 ─────────────────────────── */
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

uint8_t LCD_GetRotation(void) { return lcd_rotation; }
uint16_t LCD_GetWidth(void)   { return lcd_width; }
uint16_t LCD_GetHeight(void)  { return lcd_height; }

/* ── 地址窗口（带旋转坐标变换）────────── */
void LCD_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    uint16_t col_start, col_end, row_start, row_end;

    switch (lcd_rotation) {
    case LCD_ROTATION_0:
        col_start = x1;   col_end = x2;
        row_start = y1;   row_end = y2;
        break;
    case LCD_ROTATION_90:
        col_start = lcd_height - 1 - y2;
        col_end   = lcd_height - 1 - y1;
        row_start = x1;
        row_end   = x2;
        break;
    case LCD_ROTATION_180:
        col_start = lcd_width  - 1 - x2;
        col_end   = lcd_width  - 1 - x1;
        row_start = lcd_height - 1 - y2;
        row_end   = lcd_height - 1 - y1;
        break;
    case LCD_ROTATION_270:
        col_start = y1;
        col_end   = y2;
        row_start = lcd_width  - 1 - x2;
        row_end   = lcd_width  - 1 - x1;
        break;
    default:
        col_start = x1; col_end = x2; row_start = y1; row_end = y2;
        break;
    }

    LCD_WriteCmd(0x2A); /* CASET */
    LCD_WriteData(col_start >> 8); LCD_WriteData(col_start);
    LCD_WriteData(col_end >> 8);   LCD_WriteData(col_end);

    LCD_WriteCmd(0x2B); /* PASET */
    LCD_WriteData(row_start >> 8); LCD_WriteData(row_start);
    LCD_WriteData(row_end >> 8);   LCD_WriteData(row_end);

    LCD_WriteCmd(0x2C); /* RAMWR */
}

/* ── 画点 ─────────────────────────────── */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_SetAddress(x, y, x, y);
    LCD_WriteData(color >> 8);
    LCD_WriteData(color);
}

/* ── 区域填充 ─────────────────────────── */
void LCD_FillArea(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, const uint16_t *color_p)
{
    uint32_t x, y;
    uint32_t w = (uint32_t)(x2 - x1) + 1;
    uint32_t h = (uint32_t)(y2 - y1) + 1;

    if (lcd_rotation == LCD_ROTATION_0 || lcd_rotation == LCD_ROTATION_180) {
        uint32_t total = w * h;
        LCD_SetAddress(x1, y1, x2, y2);
        LCD_CS_LOW();
        LCD_DC_HIGH();
        for (uint32_t i = 0; i < total; i++) {
            LCD_SPI_Send(color_p[i] >> 8);
            LCD_SPI_Send(color_p[i]);
        }
        LCD_CS_HIGH();
        return;
    }

    for (y = y1; y <= y2; y++) {
        LCD_SetAddress(x1, y, x2, y);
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

    LCD_CS_LOW();
    LCD_DC_HIGH();
    for (i = 0; i < total; i++) {
        LCD_SPI_Send(color >> 8);
        LCD_SPI_Send(color);
    }
    LCD_CS_HIGH();
}

extern const uint8_t ascii_8x16[95][16];
/* 引入刚刚定义的字库，如果放在其他文件，请在 BSP_LCD.c 中 extern 声明 */
//void LCD_ShowChar(uint16_t x, uint16_t y, char chr, uint16_t fc, uint16_t bc, uint8_t mode)
//{
//    uint8_t i, j;
//    uint8_t temp;
//    uint16_t lineBuf[8]; // 用于存储一行 8 个像素的颜色，一次发给 LCD

//    // 只显示可见字符，超出范围替换为空格
//    if (chr < ' ' || chr > '~') chr = ' ';

//    // 获取字库偏移
//    chr = chr - ' ';

//    for (i = 0; i < 16; i++) // 16行
//    {
//        temp = ascii_8x16[(uint8_t)chr][i]; // 取出该行的 8 个 bit
//        for (j = 0; j < 8; j++)             // 8列
//        {
//            if (temp & (0x80 >> j)) // 如果是 1，画字体颜色
//            {
//                lineBuf[j] = fc;
//            }
//            else // 如果是 0
//            {
//                if (mode == 1) // 叠加模式（透明背景）
//                {
//                    // 用当前屏幕背景色或特定颜色，但为了最高效，
//                    // 如果支持透明，这里需要用透明算法或读屏。
//                    // 为了简化并在 SPI 屏上保持高速，这里透明模式先填一个约定颜色。
//                    lineBuf[j] = 0x0000; // 实际上透明模式最好跳过不画，但 8x16 逐行打包更方便
//                }
//                else // 非叠加模式（带背景色）
//                {
//                    lineBuf[j] = bc;
//                }
//            }
//        }
//        
//        // 按行写入 LCD 显存
//        LCD_SetAddress(x, y + i, x + 7, y + i);
//        
//        // 连续写入 8 个像素
//        LCD_CS_LOW();
//        LCD_DC_HIGH();
//        for(uint8_t k = 0; k < 8; k++) {
//            LCD_SPI_Send(lineBuf[k] >> 8);
//            LCD_SPI_Send(lineBuf[k] & 0xFF);
//        }
//        LCD_CS_HIGH();
//    }
//}

void LCD_ShowChar(uint16_t x, uint16_t y, char chr, uint16_t fc, uint16_t bc, uint8_t mode)
{
    uint8_t i, j;
    uint8_t temp;

    if (chr < ' ' || chr > '~') chr = ' ';
    chr = chr - ' ';

    for (i = 0; i < 16; i++) // 16行
    {
        temp = ascii_8x16[(uint8_t)chr][i]; 
        for (j = 0; j < 8; j++)             
        {
            // 设置单个点窗口
            LCD_SetAddress(x + j, y + i, x + j, y + i);
            
            LCD_CS_LOW();
            LCD_DC_HIGH();
            
            if (temp & (0x80 >> j)) 
            {
                LCD_SPI_Send(fc >> 8);
                LCD_SPI_Send(fc & 0xFF);
            }
            else 
            {
                if (mode == 0) 
                {
                    LCD_SPI_Send(bc >> 8);
                    LCD_SPI_Send(bc & 0xFF);
                }
                else // 如果是叠加模式(mode=1)，画背景色会漏，这里先填个黑色或你需要的底纹
                {
                    LCD_SPI_Send(bc >> 8);
                    LCD_SPI_Send(bc & 0xFF);
                }
            }
            LCD_CS_HIGH();
        }
    }
}
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc, uint8_t mode)
{
    while (*str != '\0')
    {
        LCD_ShowChar(x, y, *str, fc, bc, mode);
        x += 8; // 8x16 字体，宽度为 8
        
        // 如果到达屏幕边缘，自动换行 (假设使用逻辑宽度)
        if (x + 8 > LCD_GetWidth())
        {
            x = 0;
            y += 16; // 高度 16
        }
        str++;
    }
}

