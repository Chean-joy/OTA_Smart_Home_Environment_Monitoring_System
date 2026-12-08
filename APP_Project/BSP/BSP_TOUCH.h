#ifndef __TOUCH_H
#define __TOUCH_H

#include "stm32f4xx_hal.h"

/* ── 触摸坐标结构体 ──────────────────── */
typedef struct {
    uint16_t x;
    uint16_t y;
} TouchPoint;

/* ── 校准参数 ────────────────────────── */
typedef struct {
    uint8_t swap_xy;    /* 横屏时交换 X/Y       */
    uint8_t inv_x;      /* X 轴镜像翻转        */
    uint8_t inv_y;      /* Y 轴镜像翻转        */
} TouchCal;

/* ── API ─────────────────────────────── */
void     TOUCH_Init(void);
uint8_t  TOUCH_Scan(TouchPoint *p);            /* 读取原始值（轮询）      */
uint8_t  TOUCH_IsPressed(void);                /* 当前是否按下（LVGL用）  */
void     TOUCH_GetXY(uint16_t *x, uint16_t *y); /* 获取校准后坐标（LVGL用）*/
void     TOUCH_SetCalibration(uint8_t rotation);/* 根据旋转更新校准参数    */

#endif
