#include "BSP_TOUCH.h"
#include "BSP_LCD.h"
#include "Com_Debug.h"

/* ── 硬件引脚 ─────────────────────────── */
extern SPI_HandleTypeDef hspi2;

#define T_CS_LOW()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET)
#define T_CS_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET)

/* ── XPT2046 原始 ADC 范围 ───────────── */
#define RAW_MIN      200
#define RAW_MAX      3800

/* ── 全局状态 ─────────────────────────── */
static TouchCal  tcal;              /* 当前校准参数（跟随旋转更新） */
static uint16_t  last_x = 0;        /* 上一次有效 X（校准后）       */
static uint16_t  last_y = 0;        /* 上一次有效 Y（校准后）       */
static uint8_t   pressed = 0;       /* 当前按下状态                 */


/* ── SPI 读写 ─────────────────────────── */
static uint8_t SPI_RW(uint8_t data)
{
    uint8_t rx;
    HAL_SPI_TransmitReceive(&hspi2, &data, &rx, 1, 100);
    return rx;
}


/* ── XPT2046 单通道读取 ───────────────── */
static uint16_t XPT_Read(uint8_t cmd)
{
    uint16_t value;
    uint8_t b1, b2, b3;

    T_CS_LOW();
    b1 = SPI_RW(cmd);
    b2 = SPI_RW(0);
    b3 = SPI_RW(0);
    T_CS_HIGH();

    value = ((uint16_t)b2 << 8) | b3;

    return value >> 3;              /* 12-bit → 丢弃低 3 位噪声 */
}


/* ── 校准坐标映射 ────────────────────── */
/**
 * @brief  将 XPT2046 原始 ADC 值转换为 LCD 像素坐标
 * @note   线性映射 + 旋转/翻转处理
 */
static void TOUCH_Calibrate(uint16_t raw_x, uint16_t raw_y,
                            uint16_t *lcd_x, uint16_t *lcd_y)
{
    int32_t x, y;
    int32_t range = RAW_MAX - RAW_MIN;

    /* 1. 线性映射 → LCD 坐标（swap 在映射时处理，保证范围正确） */
    if (tcal.swap_xy) {
        x = ((int32_t)raw_y - RAW_MIN) * (int32_t)LCD_WIDTH  / range;
        y = ((int32_t)raw_x - RAW_MIN) * (int32_t)LCD_HEIGHT / range;
    } else {
        x = ((int32_t)raw_x - RAW_MIN) * (int32_t)LCD_WIDTH  / range;
        y = ((int32_t)raw_y - RAW_MIN) * (int32_t)LCD_HEIGHT / range;
    }

    /* 2. 翻转 */
    if (tcal.inv_x) x = LCD_WIDTH  - 1 - x;
    if (tcal.inv_y) y = LCD_HEIGHT - 1 - y;

    /* 3. 限幅 */
    if (x < 0)            x = 0;
    if (x >= LCD_WIDTH)   x = LCD_WIDTH  - 1;
    if (y < 0)            y = 0;
    if (y >= LCD_HEIGHT)  y = LCD_HEIGHT - 1;

    *lcd_x = (uint16_t)x;
    *lcd_y = (uint16_t)y;
}


/* ── 初始化 ───────────────────────────── */
void TOUCH_Init(void)
{
    T_CS_HIGH();
    TOUCH_SetCalibration(LCD_ROTATION_0);   /* 默认竖屏校准 */
}


/* ── 轮询读取（原始值）────────────────── */
uint8_t TOUCH_Scan(TouchPoint *p)
{
    uint16_t x, y;
    static uint32_t scan_cnt = 0;

    x = XPT_Read(0x90);             /* 读 X */
    y = XPT_Read(0xD0);             /* 读 Y */

    scan_cnt++;
    /* 前20次或检测到有效触摸时打印 */
    // if (scan_cnt <= 20 || (x > 100 && x < 4000 && y > 100 && y < 4000)) {
    //     DEBUG_Print("TOUCH_Scan[%lu] raw: x=%u y=%u valid=%d",
    //                 scan_cnt, x, y,
    //                 (x > 100 && x < 4000 && y > 100 && y < 4000) ? 1 : 0);
    // }

    if (x > 100 && x < 4000 && y > 100 && y < 4000) {
        p->x = x;
        p->y = y;
        return 1;
    }
    return 0;
}


/* ── LVGL 接口 ────────────────────────── */

/**
 * @brief  检测触摸是否按下（供 LVGL touchpad_is_pressed 调用）
 * @retval 1=按下, 0=释放
 */
uint8_t TOUCH_IsPressed(void)
{
    TouchPoint raw;

    if (TOUCH_Scan(&raw)) {
        /* 读到有效点 → 立即校准并缓存 */
        TOUCH_Calibrate(raw.x, raw.y, &last_x, &last_y);
        pressed = 1;
        return 1;
    }

    pressed = 0;
    return 0;
}


/**
 * @brief  获取最近一次有效坐标（供 LVGL touchpad_get_xy 调用）
 * @note   必须先调用 TOUCH_IsPressed() 确认按下后再读取
 */
void TOUCH_GetXY(uint16_t *x, uint16_t *y)
{
    *x = last_x;
    *y = last_y;
}


/* ── 旋转时更新校准参数 ──────────────── */
/**
 * @brief  根据屏幕旋转方向更新触摸坐标映射参数
 * @param  rotation: LCD_ROTATION_0 / _90 / _180 / _270
 * @note   每次 LCD_SetRotation 后必须调用此函数，否则触摸坐标错位
 *
 *         校准值取决于触摸屏的物理安装方向，如果触摸不准，
 *         请修改下面各 case 中的 swap_xy / inv_x / inv_y。
 */
void TOUCH_SetCalibration(uint8_t rotation)
{
    switch (rotation) {

    case LCD_ROTATION_0:    /* 竖屏 240×320 */
        tcal.swap_xy = 1;   /* 触摸 XY 与屏幕 XY 互换了 */
        tcal.inv_x   = 1;   /* 左→右 X 递增 */
        tcal.inv_y   = 0;   /* 上→下 Y 递增 */
        break;

    case LCD_ROTATION_90:   /* 横屏 320×240  MX|MV */
        tcal.swap_xy = 1;
        tcal.inv_x   = 1;
        tcal.inv_y   = 0;
        break;

    case LCD_ROTATION_180:  /* 竖屏翻转 240×320  MX|MY */
        tcal.swap_xy = 0;
        tcal.inv_x   = 1;
        tcal.inv_y   = 1;
        break;

    case LCD_ROTATION_270:  /* 横屏翻转 320×240  MY|MV */
        tcal.swap_xy = 1;
        tcal.inv_x   = 0;
        tcal.inv_y   = 1;
        break;
    }
}
