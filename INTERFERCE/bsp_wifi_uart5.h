#ifndef __BSP_WIFI_UART5_H__
#define __BSP_WIFI_UART5_H__

#include "Com_Flash.h"
#include "boot_cfg.h"
#include "bsp_lcd.h"
#include <stdint.h>

#define UART5_RX_BUF_SIZE (10 * 1024) // 10KB 缓冲区，完全能吃下 8KB 突发数据

#define TOKEN "version=2018-10-31&res=products%2FOfjy3iZQ4m%2Fdevices%2FF407VET6&et=1956499200&method=md5&sign=JWqWZGHAbWJwT0ZIkWng%2FA%3D%3D"

extern volatile uint8_t  g_uart5_rx_buf[UART5_RX_BUF_SIZE];
extern volatile uint16_t g_uart5_rx_len;        // 当前帧接收到的字节数
extern volatile uint8_t  g_uart5_frame_ready;   // 1 = 收到一帧完整数据（空闲中断已触发）

void wifi_uart5_init(void);

void wifi_connect_init(void);

uint8_t Wifi_DOWNLOAD_OTA_Version(void);

void wifi_rxbuff_clear(void);

uint8_t wifi_Download(void);


#endif







