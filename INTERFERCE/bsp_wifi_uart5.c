#include "bsp_wifi_uart5.h"
#include "delay.h"
//C库
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* 路由器凭据 ———— 实际使用时替换 */
#define WIFI_SSID        "iPhone13Pro"
#define WIFI_PASSWORD    "chean666"

/* AT 指令单步超时（毫秒） */
#define AT_STEP_TIMEOUT_MS   5000U



/* ---------------- 接收缓冲区与状态 ---------------- */
volatile uint8_t  g_uart5_rx_buf[UART5_RX_BUF_SIZE];
volatile uint16_t g_uart5_rx_len      = 0;
volatile uint8_t  g_uart5_frame_ready = 0;

/*
 * UART5 原始字节环形缓冲区。
 * AT 控制响应仍使用上面的帧缓冲区；HTTP 下载响应使用这里的字节流缓冲区。
 * 这样 SEND OK、Recv xxx bytes 和 +IPD 数据即使交错到达，也不会被 AT 等待函数吞掉。
 */
#define UART5_STREAM_BUF_SIZE 8192U
static volatile uint8_t  g_uart5_stream_buf[UART5_STREAM_BUF_SIZE];
static volatile uint16_t g_uart5_stream_head = 0;
static volatile uint16_t g_uart5_stream_tail = 0;
static volatile uint8_t  g_uart5_stream_overflow = 0;
static volatile uint8_t  g_uart5_uart_overrun = 0;

static void uart5_stream_clear(void)
{
    __disable_irq();
    g_uart5_stream_tail = g_uart5_stream_head;
    g_uart5_stream_overflow = 0;
    g_uart5_uart_overrun = 0;
    __enable_irq();
}

static uint8_t uart5_stream_pop(uint8_t *ch)
{
    uint8_t available = 0;

    if (ch == NULL)
        return 0;

    __disable_irq();
    if (g_uart5_stream_tail != g_uart5_stream_head)
    {
        *ch = g_uart5_stream_buf[g_uart5_stream_tail];
        g_uart5_stream_tail++;
        if (g_uart5_stream_tail >= UART5_STREAM_BUF_SIZE)
            g_uart5_stream_tail = 0;
        available = 1;
    }
    __enable_irq();

    return available;
}

static uint8_t uart5_stream_has_overflowed(void)
{
    uint8_t overflow;
    __disable_irq();
    overflow = g_uart5_stream_overflow;
    __enable_irq();
    return overflow;
}

static uint8_t uart5_has_hardware_overrun(void)
{
    uint8_t overrun;
    __disable_irq();
    overrun = g_uart5_uart_overrun;
    __enable_irq();
    return overrun;
}

static void uart5_stream_push_from_isr(uint8_t ch)
{
    uint16_t next = g_uart5_stream_head + 1U;
    if (next >= UART5_STREAM_BUF_SIZE)
        next = 0;

    if (next == g_uart5_stream_tail)
    {
        g_uart5_stream_overflow = 1U;
        return;
    }

    g_uart5_stream_buf[g_uart5_stream_head] = ch;
    g_uart5_stream_head = next;
}

/* ============================================================
 * PB6 / PB7 配置为通用推挽输出
 * ============================================================ */
void BSP_UART5_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_OUT;          // 通用输出
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;          // 推挽
    GPIO_InitStruct.GPIO_Speed = GPIO_Fast_Speed;        // 50MHz，按需可改 Low/High
    GPIO_InitStruct.GPIO_PuPd  = GPIO_PuPd_UP;           // 默认上拉，按硬件决定
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* 上电默认输出低电平，避免外设误动作；可按需改为 SetBits */
    GPIO_ResetBits(GPIOB, GPIO_Pin_6 | GPIO_Pin_7);
}

void wifi_uart5_init(void)
{
		GPIO_InitTypeDef  GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef  NVIC_InitStruct;

    /* 1. 先配 PB6 / PB7 */
    BSP_UART5_GPIO_Init();

    /* 2. 时钟：USART5 在 APB1；PC12/PD2 在 GPIOC/GPIOD */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);

    /* 3. 引脚复用映射：PC12 -> USART5_TX，PD2 -> USART5_RX */
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource12, GPIO_AF_UART5);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource2,  GPIO_AF_UART5);

    /* 4. PC12 / PD2 配为复用推挽 */
    GPIO_InitStruct.GPIO_Pin   = GPIO_Pin_12;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_High_Speed;
    GPIO_InitStruct.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2;
    GPIO_Init(GPIOD, &GPIO_InitStruct);

    /* 5. USART5 参数：115200-8-N-1 */
    USART_InitStruct.USART_BaudRate            = 115200;
    USART_InitStruct.USART_WordLength          = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits            = USART_StopBits_1;
    USART_InitStruct.USART_Parity              = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(UART5, &USART_InitStruct);

    /* 6. NVIC：USART5 中断 */
    NVIC_InitStruct.NVIC_IRQChannel                   = UART5_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    /* 7. 开启 RXNE（接收非空）和 IDLE（空闲）中断 */
    USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);
    USART_ITConfig(UART5, USART_IT_IDLE, ENABLE);

    /* 8. 使能 USART5 */
    USART_Cmd(UART5, ENABLE);
}

void wifi_rxbuff_clear(void)
{
    __disable_irq();
    g_uart5_frame_ready = 0;
    g_uart5_rx_len = 0;
    g_uart5_rx_buf[0] = 0;
    g_uart5_stream_tail = g_uart5_stream_head;
    g_uart5_stream_overflow = 0;
    g_uart5_uart_overrun = 0;
    __enable_irq();
}

static void uart5_send_string(const char *str)
{
    uint32_t timeout;
    while (*str)
    {
        timeout = 100000;
        while (USART_GetFlagStatus(UART5, USART_FLAG_TXE) == RESET) {
            if (--timeout == 0) { printf("\r\n[ERR] UART5 TXE Timeout!\r\n"); return; }
        }
        USART_SendData(UART5, (uint8_t)*str++);
    }
    timeout = 100000;
    while (USART_GetFlagStatus(UART5, USART_FLAG_TC) == RESET) {
        if (--timeout == 0) { printf("\r\n[ERR] UART5 TC Timeout!\r\n"); return; }
    }
}

static void uart5_send_data(const uint8_t *data, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++) {
        while (USART_GetFlagStatus(UART5, USART_FLAG_TXE) == RESET);
        USART_SendData(UART5, data[i]);
    }
    while (USART_GetFlagStatus(UART5, USART_FLAG_TC) == RESET);
}



/*
 * ESP8266 HTTP Range 数据接收器
 *
 * 说明：
 * 1. 适用于 AT+CIPMUX=0
 * 2. 解析 +IPD,<len>: 数据格式
 * 3. HTTP Header 和 Body 均允许跨 UART 帧
 * 4. 只接受 HTTP 206 Partial Content
 * 5. 不把 HTTP 头部写入固件缓冲区
 */

#define HTTP_HEADER_MAX_SIZE  512

/* -1: 未收到服务端 Ota-Errno；0: 服务端表示正常；正数: 服务端拒绝下载 */
static int g_last_ota_errno = -1;

static int HTTP_GetOtaErrno(const char *header, int *errno_value)
{
    const char *p;
    int value = 0;
    int found_digit = 0;

    if (header == NULL || errno_value == NULL)
        return 0;

    p = strstr(header, "Ota-Errno:");
    if (p == NULL)
        return 0;

    p += sizeof("Ota-Errno:") - 1U;
    while (*p == ' ' || *p == '\t')
        p++;

    while (*p >= '0' && *p <= '9')
    {
        found_digit = 1;
        value = value * 10 + (*p - '0');
        p++;
    }

    if (!found_digit)
        return 0;

    *errno_value = value;
    return 1;
}

static int HTTP_CheckRangeHeader(
    const char *header,
    uint32_t start,
    uint32_t end)
{
    unsigned int status = 0;
    unsigned long range_start = 0;
    unsigned long range_end = 0;

    if (sscanf(header, "HTTP/1.%*u %u", &status) != 1)
        return 0;

    if (status != 206)
        return 0;

    const char *p = strstr(header, "Content-Range:");

    if (p == NULL)
        return 0;

    if (sscanf(p,
               "Content-Range: bytes %lu-%lu/",
               &range_start,
               &range_end) != 2)
    {
        return 0;
    }

    if (range_start != start || range_end != end)
        return 0;

    return 1;
}


static uint32_t ESP8266_HTTP_ReadRange(
    uint8_t *out,
    uint32_t expected_len,
    uint32_t range_start,
    uint32_t range_end,
    uint32_t timeout_ms)
{
    enum
    {
        IPD_FIND = 0,
        IPD_I,
        IPD_P,
        IPD_D,
        IPD_COMMA,
        IPD_LENGTH,
        IPD_INFO,
        IPD_DATA
    };

    uint8_t ipd_state = IPD_FIND;
    uint32_t ipd_length = 0;
    uint32_t ipd_remaining = 0;

    char http_header[HTTP_HEADER_MAX_SIZE];
    uint16_t header_len = 0;
    uint8_t header_done = 0;
    uint8_t header_valid = 0;
    uint32_t body_len = 0;
    uint32_t elapsed = 0;
    uint32_t raw_rx_count = 0;
    /* 保存完整的小型错误响应，便于识别 OneNET 返回的 JSON 错误原因。 */
    uint8_t rx_preview[512];
    uint16_t rx_preview_len = 0;

    if (out == NULL || expected_len == 0 || range_end < range_start ||
        (range_end - range_start + 1U) != expected_len)
    {
        printf("[HTTP] Invalid Range receive arguments!\r\n");
        return 0;
    }

    memset(http_header, 0, sizeof(http_header));
    g_last_ota_errno = -1;

    /* 不清空环形缓冲区：请求发出后可能已经有响应字节进入缓冲区。 */
    while (elapsed < timeout_ms)
    {
        uint8_t ch;

        while (uart5_stream_pop(&ch))
        {
            raw_rx_count++;
            if (rx_preview_len < sizeof(rx_preview))
                rx_preview[rx_preview_len++] = ch;

            if (ipd_state != IPD_DATA)
            {
                switch (ipd_state)
                {
                    case IPD_FIND:
                        if (ch == '+')
                            ipd_state = IPD_I;
                        break;

                    case IPD_I:
                        if (ch == 'I') ipd_state = IPD_P;
                        else ipd_state = (ch == '+') ? IPD_I : IPD_FIND;
                        break;

                    case IPD_P:
                        if (ch == 'P') ipd_state = IPD_D;
                        else ipd_state = (ch == '+') ? IPD_I : IPD_FIND;
                        break;

                    case IPD_D:
                        if (ch == 'D') ipd_state = IPD_COMMA;
                        else ipd_state = (ch == '+') ? IPD_I : IPD_FIND;
                        break;

                    case IPD_COMMA:
                        /* +IPD, 的逗号必须先消费；此前版本漏掉了这一步，
                         * 导致状态机永远无法识别任何 +IPD 数据包。 */
                        if (ch == ',')
                        {
                            ipd_length = 0;
                            ipd_state = IPD_LENGTH;
                        }
                        else
                        {
                            ipd_state = (ch == '+') ? IPD_I : IPD_FIND;
                        }
                        break;

                    case IPD_LENGTH:
                        if (ch >= '0' && ch <= '9')
                        {
                            uint32_t digit = (uint32_t)(ch - '0');
                            if (ipd_length > (0xFFFFFFFFUL - digit) / 10UL)
                            {
                                printf("[HTTP] +IPD length overflow!\r\n");
                                return 0;
                            }
                            ipd_length = ipd_length * 10UL + digit;
                        }
                        else if (ch == ':')
                        {
                            ipd_remaining = ipd_length;
                            ipd_state = (ipd_remaining == 0U) ? IPD_FIND : IPD_DATA;
                            if (ipd_remaining == 0U)
                                ipd_length = 0;
                        }
                        else if (ch == ',')
                        {
                            /* 兼容开启 CIPDINFO 后的 +IPD,len,ip,port: 格式 */
                            ipd_state = IPD_INFO;
                        }
                        else
                        {
                            ipd_length = 0;
                            ipd_state = (ch == '+') ? IPD_I : IPD_FIND;
                        }
                        break;

                    case IPD_INFO:
                        if (ch == ':')
                        {
                            ipd_remaining = ipd_length;
                            ipd_state = (ipd_remaining == 0U) ? IPD_FIND : IPD_DATA;
                            if (ipd_remaining == 0U)
                                ipd_length = 0;
                        }
                        break;

                    default:
                        ipd_state = IPD_FIND;
                        break;
                }

                continue;
            }

            /* 处于 +IPD 数据区：先取 HTTP 头，再把 Body 原样写入输出缓冲区。 */
            if (!header_done)
            {
                if (header_len >= HTTP_HEADER_MAX_SIZE - 1U)
                {
                    printf("[HTTP] HTTP header too long!\r\n");
                    return 0;
                }

                http_header[header_len++] = (char)ch;
                http_header[header_len] = '\0';

                if (header_len >= 4U &&
                    memcmp(&http_header[header_len - 4U], "\r\n\r\n", 4U) == 0)
                {
                    int ota_errno_value = -1;
                    unsigned int http_status = 0;

                    header_done = 1U;
                    (void)sscanf(http_header, "HTTP/1.%*u %u", &http_status);

                    if (HTTP_GetOtaErrno(http_header, &ota_errno_value))
                    {
                        g_last_ota_errno = ota_errno_value;
                        if (ota_errno_value != 0)
                        {
                            printf("[OneNET] Server rejected OTA download: Ota-Errno=%d, HTTP=%u.\r\n",
                                   ota_errno_value, http_status);
                            printf("[OneNET] Response headers:\r\n%s\r\n",
                                   http_header);
                            return 0;
                        }
                    }

                    header_valid = (uint8_t)HTTP_CheckRangeHeader(
                        http_header, range_start, range_end);

                    if (!header_valid)
                    {
                        printf("[HTTP] Unexpected HTTP response header (HTTP=%u):\r\n%s\r\n",
                               http_status, http_header);
                        return 0;
                    }

                    printf("[HTTP] HTTP 206 and Content-Range verified.\r\n");
                }
            }
            else
            {
                if (body_len >= expected_len)
                {
                    printf("[HTTP] Body longer than requested Range!\r\n");
                    return 0;
                }

                out[body_len++] = ch;
            }

            if (ipd_remaining == 0U)
            {
                printf("[HTTP] Internal +IPD length error!\r\n");
                return 0;
            }

            ipd_remaining--;
            if (ipd_remaining == 0U)
            {
                ipd_state = IPD_FIND;
                ipd_length = 0;
            }

            if (header_valid && body_len == expected_len)
            {
                printf("[HTTP] Received complete Range body: %lu bytes.\r\n",
                       (unsigned long)body_len);
                return body_len;
            }
        }

        if (uart5_stream_has_overflowed() || uart5_has_hardware_overrun())
        {
            printf("[HTTP] UART data loss detected (ring-buffer full or USART ORE).\r\n");
            printf("[HTTP] Raw bytes consumed before error: %lu\r\n",
                   (unsigned long)raw_rx_count);
            return 0;
        }

        delay_ms(1);
        elapsed++;
    }

    printf("[HTTP] Timeout! Received: %lu / %lu bytes; header=%u; ipd_state=%u; ipd_remaining=%lu\r\n",
           (unsigned long)body_len,
           (unsigned long)expected_len,
           header_done,
           ipd_state,
           (unsigned long)ipd_remaining);
    printf("[HTTP] Raw UART bytes consumed: %lu; captured=%u bytes\r\n",
           (unsigned long)raw_rx_count, (unsigned int)rx_preview_len);

    /* 先打印可读文本；CR/LF 保留为真实换行，其他不可打印字节用点代替。 */
    printf("[HTTP] Raw response text (including AT/IPD framing):\r\n");
    for (uint16_t i = 0; i < rx_preview_len; i++)
    {
        uint8_t c = rx_preview[i];
        if (c == '\r')
            printf("\\r");
        else if (c == '\n')
            printf("\\n\r\n");
        else if (c >= 32U && c <= 126U)
            putchar((int)c);
        else
            printf("<%02X>", c);
    }
    printf("\r\n[HTTP] Raw response HEX:\r\n");
    for (uint16_t i = 0; i < rx_preview_len; i++)
    {
        printf("%02X ", rx_preview[i]);
        if ((i & 0x0FU) == 0x0FU)
            printf("\r\n");
    }
    printf("\r\n");
    return 0;
}

// 等待 UART5 收到包含 expect 的数据帧

static bool ESP8266_WaitResponse(
    const char *expect,
    uint32_t timeout_ms)
{
    uint32_t elapsed = 0;

    while (elapsed < timeout_ms)
    {
        if (g_uart5_frame_ready)
        {
            char frame[UART5_RX_BUF_SIZE];
            uint16_t frame_len;
            bool matched;

            __disable_irq();
            frame_len = g_uart5_rx_len;
            if (frame_len >= UART5_RX_BUF_SIZE)
                frame_len = UART5_RX_BUF_SIZE - 1U;

            memcpy(frame, (const void *)g_uart5_rx_buf, frame_len);
            frame[frame_len] = '\0';

            /* 关键：匹配成功和失败都消费当前帧，不能让下一次等待重复读旧帧。 */
            g_uart5_rx_len = 0;
            g_uart5_frame_ready = 0;
            g_uart5_rx_buf[0] = 0;
            __enable_irq();

            matched = (expect == NULL) || (strstr(frame, expect) != NULL);
            if (matched)
                return true;

            printf("[AT RX ignored while waiting %s]: ",
                   (expect != NULL) ? expect : "any frame");
            for (uint16_t i = 0; i < frame_len; i++)
                printf("%02X ", (unsigned char)frame[i]);
            printf("\r\n");
        }

        delay_ms(1);
        elapsed++;
    }

    return false;
}

static uint8_t ESP8266_SendData(const uint8_t *data, uint16_t len)
{
    char cmd[32];

    if (data == NULL || len == 0U)
        return 1;

    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%u\r\n", (unsigned int)len);

    wifi_rxbuff_clear();
    uart5_send_string(cmd);

    /* 等待 ESP8266 的发送提示符。WaitResponse 会消费包含提示符的整帧。 */
    if (!ESP8266_WaitResponse(">", 3000U))
    {
        printf("[HTTP] CIPSEND prompt timeout!\r\n");
        return 1;
    }

    /* 清掉 CIPSEND/提示符阶段的镜像字节；请求尚未发送，不会丢服务器响应。 */
    uart5_stream_clear();

    uart5_send_data(data, len);

    /*
     * 不在这里等待 SEND OK。
     * ESP8266 的 SEND OK 与 +IPD 可能先后或交错到达；若在此处等 SEND OK，
     * 普通帧等待器可能把服务器 +IPD 数据误当作“不匹配帧”丢弃。
     * 后续 ESP8266_HTTP_ReadRange() 会从原始 UART 字节流中同时跳过
     * Recv xxx bytes / SEND OK，并提取 +IPD 中的 HTTP 响应。
     */
    printf("[HTTP] Request bytes sent to ESP8266: %u\r\n", (unsigned int)len);
    return 0;
}

/*
 * 等待空闲中断标记 g_uart5_frame_ready 置位，
 * 然后在已接收的字符串中查找 expect（可为 NULL 表示只等一帧）。
 * 返回 true 表示在超时前收到帧且（若指定）包含 expect。
 */
static bool uart5_wait_frame(const char *expect, uint32_t timeout_ms)
{
    uint32_t tick = 0;

    while (tick < timeout_ms)
    {
        if (g_uart5_frame_ready)
        {
						
//						printf("\r\n[UART5 RAW RX]: %s\r\n", (char *)g_uart5_rx_buf);
					
            bool matched = (expect == NULL) ? true
                                            : (strstr((char *)g_uart5_rx_buf, expect) != NULL);

            /* 无论是否匹配，一帧处理完就复位接收状态，避免阻塞下一帧 */
            g_uart5_rx_len      = 0;
            g_uart5_frame_ready = 0;

            if (matched) return true;
            /* 如果不匹配，继续在剩余超时时间内等下一帧 */
        }
        delay_ms(2);   // 或自定义毫秒延时函数，如 delay_ms(1)
        tick++;
    }
    return false;
}

/*
 * 发送一条 AT 指令（自动追加 \r\n），并等待响应中出现 expect。
 * 返回 true 表示成功。
 */
static bool at_send_and_wait(const char *cmd, const char *expect, uint32_t timeout_ms)
{
    /* 发送前先清空可能残留的接收状态 */
    g_uart5_rx_len      = 0;
    g_uart5_frame_ready = 0;

    uart5_send_string(cmd);
    uart5_send_string("\r\n");

    return uart5_wait_frame(expect, timeout_ms);
}

void wifi_connect_init(void)
{
	/*--------0. 拉高esp8266的en引脚和RST引脚-----------------------*/
		GPIO_SetBits(GPIOB, GPIO_Pin_6 | GPIO_Pin_7);
	
	
    printf("\r\n[WiFi] Start initializing...\r\n");

		delay_ms(2000);
	
    /* ---------- 1. 检测模块是否在线：AT ---------- */
    if (!at_send_and_wait("AT", "OK", 2000U))
    {
        printf("[WiFi] AT test failed. Check wiring / baudrate / power.\r\n");
        return;
    }
    printf("[WiFi] AT OK, module online.\r\n");

    /* ---------- 2. 可选：软重启，清空模块历史状态 ---------- */
    /* 部分模块刚上电时 AT 可用但内部状态不稳定，重启一次更可靠。
       如果不需要重启，可注释掉这一段。 */
    at_send_and_wait("AT+RST", "OK", 3000U);
    /* 重启后模块需要时间就绪，等待一会儿再发下一条 AT */
    if (!at_send_and_wait("AT", "OK", 5000U))
    {
        printf("[WiFi] Module not responding after reset.\r\n");
        return;
    }
    printf("[WiFi] Module reset done.\r\n");

    /* ---------- 3. 设置 STA 模式：AT+CWMODE=1 ---------- */
    if (!at_send_and_wait("AT+CWMODE=1", "OK", 2000U))
    {
        printf("[WiFi] Set STA mode failed.\r\n");
        return;
    }
    printf("[WiFi] STA mode set.\r\n");

    /* ---------- 4. 可选：先断开已有连接，避免 ALREADY CONNECTED ---------- */
    /* 如果模块上次已经连过某个 AP，直接 CWJAP 可能返回 “ALREADY CONNECTED”。
       先发 CWQAP 断开，再连接新 AP，更稳妥。 */
    at_send_and_wait("AT+CWQAP", "OK", 2000U);

    /* ---------- 5. 连接路由器：AT+CWJAP="SSID","PASSWORD" ---------- */
    char cwjap_cmd[128];
    snprintf(cwjap_cmd, sizeof(cwjap_cmd),
             "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASSWORD);

    /*
     * CWJAP 的响应可能分多帧到达：
     *   先返回 "WIFI CONNECTED"，再返回 "WIFI GOT IP"，
     *   最后才是 "OK"。
     * 这里等待 "OK"，超时给足 15 秒（连接加密 AP 可能较慢）。
     * 如果你的模块固件将 OK 和 GOT IP 合并在同一帧，也不会影响。
     */
    if (!at_send_and_wait(cwjap_cmd, "OK", 15000U))
    {
        /* 再尝试检查一下是否之前已经连上（ALREADY CONNECTED 场景） */
        if (at_send_and_wait("AT+CWJAP?", "OK", 2000U))
        {
            printf("[WiFi] Already connected to an AP.\r\n");
        }
        else
        {
            printf("[WiFi] Connect to '%s' failed.\r\n", WIFI_SSID);
            return;
        }
    }
    else
    {
        printf("[WiFi] Connected to '%s'.\r\n", WIFI_SSID);
    }

    /* ---------- 6. 确认已获取 IP（DHCP 通常自动完成） ---------- */
    /*
     * ESP8266/ESP32 在 CWJAP 成功后会自动启动 DHCP，
     * 通常伴随 "WIFI GOT IP" 提示。这里可以查询一下 IP 做最终确认。
     * AT+CIFSR 返回当前 IP，不需要解析具体地址，只确认模块有响应即可。
     */
    if (at_send_and_wait("AT+CIFSR", "OK", 3000U))
    {
        printf("[WiFi] Network stack ready.\r\n");
    }
    else
    {
        printf("[WiFi] IP query failed (may still be OK, check module).\r\n");
    }
		
		delay_ms(100);
		
		//开启单连接连接模式 AT+CIPMUX
		if (at_send_and_wait("AT+CIPMUX=0", "OK", 3000U))
    {
        printf("[WiFi] Network single connect ready.\r\n");
    }
    else
    {
        printf("[WiFi] Network multiple connect failed.\r\n");
    }

    printf("[WiFi] Initialization finished.\r\n");
}



uint8_t ESP8266_HTTP_Connect(
    const char *host,
    uint16_t port,
    const char *proto,
    const char *expect,
    uint16_t timeout_ms)
{
    char at_cmd[128];

    if (host == NULL || proto == NULL)
        return 1;

    printf("[CONN] Connecting...\r\n");

    wifi_rxbuff_clear();

    snprintf(at_cmd,
             sizeof(at_cmd),
             "AT+CIPSTART=\"%s\",\"%s\",%u\r\n",
             proto,
             host,
             port);

    printf("[CONN] CMD: %s", at_cmd);

    uart5_send_string(at_cmd);

    uint32_t elapsed = 0;
    uint8_t got_ok = 0;

    while (elapsed < timeout_ms)
    {
        if (g_uart5_frame_ready)
        {
            char frame[UART5_RX_BUF_SIZE];

            __disable_irq();

            uint16_t len = g_uart5_rx_len;

            if (len >= UART5_RX_BUF_SIZE)
                len = UART5_RX_BUF_SIZE - 1;

            memcpy(frame, (const void *)g_uart5_rx_buf, len);
            frame[len] = '\0';

            g_uart5_rx_len = 0;
            g_uart5_frame_ready = 0;

            __enable_irq();

            printf("[CONN RX] %s\r\n", frame);

            /* 先判断失败，避免 CONNECT FAIL 被误判为连接成功。 */
            if (strstr(frame, "ERROR") != NULL ||
                strstr(frame, "CONNECT FAIL") != NULL ||
                strstr(frame, "FAIL") != NULL)
            {
                printf("[CONN] TCP CONNECT FAILED!\r\n");
                return 1;
            }

            if (strstr(frame, "ALREADY CONNECTED") != NULL)
            {
                printf("[CONN] ALREADY CONNECTED!\r\n");
                return 0;
            }

            if (strstr(frame, "CONNECT") != NULL)
            {
                printf("[CONN] TCP CONNECTED!\r\n");
                return 0;
            }

            if (strstr(frame, "OK") != NULL)
            {
                got_ok = 1;
            }
        }

        delay_ms(1);
        elapsed++;
    }

    if (got_ok)
        printf("[CONN] AT accepted, but TCP CONNECT not received!\r\n");
    else
        printf("[CONN] No valid TCP connection response!\r\n");

    return 1;
}



/**
 * 进行 HTTP GET 消息发送 (支持分段 Range)
 */
_Bool ESP8266_HTTP_SendGet(const char *host, const char *path, uint32_t start, uint32_t end, uint16_t timeout_ms)
{
    char req[1024];
    int req_len;

    (void)timeout_ms; /* 当前发送函数使用固定的 CIPSEND 提示符超时。 */
    if (host == NULL || path == NULL || end < start)
        return 1;

    req_len = snprintf(req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: %s\r\n"
        "User-Agent: ESP8266/1.0\r\n"
        "Accept: */*\r\n"
        "Range: bytes=%lu-%lu\r\n"
        "Connection: close\r\n"
        "\r\n",
        path, host, TOKEN, (unsigned long)start, (unsigned long)end);

    if (req_len <= 0 || req_len >= (int)sizeof(req))
    {
        printf("[HTTP] GET request buffer too small!\r\n");
        return 1;
    }

    printf("\r\n[HTTP] Sending GET...\r\n");
    printf("[HTTP] Range: %lu-%lu\r\n",
           (unsigned long)start,
           (unsigned long)end);
    printf("[HTTP] Request length: %d bytes (Authorization hidden)\r\n", req_len);

    if (ESP8266_SendData((const uint8_t *)req, (uint16_t)req_len) != 0)
    {
        printf("[HTTP] GET send failed!\r\n");
        return 1;
    }

    printf("[HTTP] GET request transmitted; waiting for +IPD response.\r\n");
    return 0;
}

uint32_t ESP8266_HTTP_ReadBinary(uint8_t *out, uint32_t expected_len, uint16_t timeout_ms)
{
    uint32_t clen = 0;
    uint32_t tick = 0;
    uint32_t idle_count = 0;
    
    static uint8_t header_state = 0; 
    static uint8_t crlf_count = 0;
    static uint8_t ipd_match = 0; // KMP 匹配 "+IPD," 的进度

    header_state = 0; 
    crlf_count = 0;
    ipd_match = 0;

    if (!out || expected_len == 0) return 0;

    while (tick <= timeout_ms) {
        if (g_uart5_frame_ready) {
            __disable_irq();
            uint16_t len = g_uart5_rx_len;
            g_uart5_rx_len = 0; 
            g_uart5_frame_ready = 0;
            __enable_irq();
            
            if (len == 0) continue;
            
            uint8_t *p = (uint8_t *)g_uart5_rx_buf;
            idle_count = 0;

            for (uint16_t i = 0; i < len; i++) {
                if (header_state == 0) {
                    // 找 HTTP 头
                    if (p[i] == 'H' && len - i >= 9 && memcmp(&p[i], "HTTP/1.1 ", 9) == 0) {
                        header_state = 1;
                        i += 8; 
                    }
                } else if (header_state == 1) {
                    // 找 \r\n\r\n
                    if (p[i] == '\r' || p[i] == '\n') {
                        crlf_count++;
                        if (crlf_count == 4) header_state = 2; 
                    } else {
                        crlf_count = 0;
                    }
                } else if (header_state == 2) {
                    // 数据拷贝（带防跨帧的 +IPD 过滤）
                    if (ipd_match > 0 || p[i] == '+') {
                        const char *ipd_key = "+IPD,";
                        if (p[i] == ipd_key[ipd_match]) {
                            ipd_match++;
                            if (ipd_match == 5) {
                                header_state = 3; // 匹配到完整的 "+IPD,"，进入丢弃模式
                                ipd_match = 0;
                            }
                        } else {
                            // 匹配失败，把刚才误判的字符原样吐出来
                            for (uint8_t k = 0; k < ipd_match; k++) {
                                if (clen < expected_len) out[clen++] = ipd_key[k];
                            }
                            ipd_match = 0;
                            if (p[i] == '+') ipd_match = 1;
                            else if (clen < expected_len) out[clen++] = p[i];
                        }
                    } else {
                        if (clen < expected_len) out[clen++] = p[i];
                    }
                    
                    if (clen >= expected_len) return clen;
                } else if (header_state == 3) {
                    // 一直丢弃，直到遇到 ':'，说明 +IPD 的长度信息结束
                    if (p[i] == ':') header_state = 2;
                }
            }
        }
        
        delay_ms(1);
        tick += 1;
        
        if (clen > 0) {
            idle_count += 1;
            if (idle_count >= 3000) break; 
        }
    }
    return clen;
}
/**
 * 关闭 HTTP 请求协议 (断开 TCP/SSL 链接)
 */
void ESP8266_HTTP_Close(void)
{
    char cmd[32] = "AT+CIPCLOSE\r\n";
    uint32_t elapsed = 0;
    uint8_t got_response = 0;

    /* 每个 Range 请求结束后释放 TCP；服务器若已主动关闭，ERROR 是可预期的。 */
    wifi_rxbuff_clear();
    uart5_send_string(cmd);

    while (elapsed < 1500U)
    {
        if (g_uart5_frame_ready)
        {
            char frame[UART5_RX_BUF_SIZE];
            uint16_t len;

            __disable_irq();
            len = g_uart5_rx_len;
            if (len >= UART5_RX_BUF_SIZE)
                len = UART5_RX_BUF_SIZE - 1U;
            memcpy(frame, (const void *)g_uart5_rx_buf, len);
            frame[len] = '\0';
            g_uart5_rx_len = 0;
            g_uart5_frame_ready = 0;
            g_uart5_rx_buf[0] = 0;
            __enable_irq();

            if (strstr(frame, "OK") != NULL || strstr(frame, "CLOSED") != NULL)
            {
                printf("[CONN] TCP link closed.\r\n");
                got_response = 1;
                break;
            }
            if (strstr(frame, "ERROR") != NULL || strstr(frame, "link is not") != NULL)
            {
                printf("[CONN] TCP link was already closed by peer.\r\n");
                got_response = 1;
                break;
            }
        }
        delay_ms(1);
        elapsed++;
    }

    if (!got_response)
        printf("[CONN] No CIPCLOSE reply; continue with next retry.\r\n");

    wifi_rxbuff_clear();
}

#define OTA_CHUNK_SIZE       3072U
#define OTA_RETRY_COUNT      5U
/* 每次在 OneNET 新建 OTA 任务后，都要更新这个任务 ID。 */
//#define OTA_CURRENT_TASK_ID  1556174UL

uint8_t Wifi_DOWNLOAD_OTA_Version(void)
{
//    OTA_SIZE = 407096;
//    OTA_TID  = OTA_CURRENT_TASK_ID;

    const char *host = "iot-api.heclouds.com";
    const char *proto = "TCP";

    const uint16_t port = 80;

    char path[128];
    char lcd_text[64];

    uint32_t write_offset = 0;

    /*
     * 固定缓冲区，避免大数组占用栈空间。
     */
    static uint8_t bin_buffer[OTA_CHUNK_SIZE];

    if (OTA_SIZE == 0)
    {
        printf("[OTA] Invalid firmware size!\r\n");
        return 0;
    }

    snprintf(path,
             sizeof(path),
             "/fuse-ota/Ofjy3iZQ4m/F407VET6/%lu/download",
             (unsigned long)OTA_TID);

    printf("\r\n========== OTA DOWNLOAD START ==========\r\n");
    printf("[OTA] Firmware: bsp_wifi_uart5_ota_fixed_v3_1\r\n");
    printf("[OTA] Download path: %s\r\n", path);

    printf("[OTA] Firmware Size: %lu bytes\r\n",
           (unsigned long)OTA_SIZE);

    printf("[OTA] Task ID: %lu\r\n",
           (unsigned long)OTA_TID);

    while (write_offset < OTA_SIZE)
    {
        uint32_t start = write_offset;

        uint32_t end = start + OTA_CHUNK_SIZE - 1;

        if (end >= OTA_SIZE)
            end = OTA_SIZE - 1;

        uint32_t expected_len = end - start + 1;

        uint32_t bin_len = 0;

        uint8_t download_success = 0;

        printf("\r\n[OTA] Request Range: %lu - %lu\r\n",
               (unsigned long)start,
               (unsigned long)end);

        /*
         * 当前分段最多重试 5 次。
         */
        for (uint8_t retry = 0;
             retry < OTA_RETRY_COUNT;
             retry++)
        {
            printf("[OTA] Attempt %u / %u\r\n",
                   retry + 1,
                   OTA_RETRY_COUNT);

            /*
             * 1. 建立 TCP 连接。
             */
            if (ESP8266_HTTP_Connect(
                    host,
                    port,
                    proto,
                    "CONNECT",
                    8000) != 0)
            {
                printf("[OTA] TCP connect failed!\r\n");

                delay_ms(500);
                continue;
            }

            /*
             * 2. 发送原有 HTTP Range GET 请求。
             */
            if (ESP8266_HTTP_SendGet(
                    host,
                    path,
                    start,
                    end,
                    5000) != 0)
            {
                printf("[OTA] HTTP GET failed!\r\n");

                ESP8266_HTTP_Close();

                delay_ms(500);
                continue;
            }

            /*
             * 3. 接收并验证 HTTP Body。
             *
             * 只有完整接收 expected_len 字节，
             * 并通过 HTTP 206 / Content-Range 检查，
             * 才会返回有效长度。
             */
            bin_len = ESP8266_HTTP_ReadRange(
                bin_buffer,
                expected_len,
                start,
                end,
                20000
            );

            /*
             * 4. 关闭本次 TCP 连接。
             */
            ESP8266_HTTP_Close();

            /* 服务端已明确返回 Ota-Errno 时，重复请求同一 TID 没有意义。 */
            if (g_last_ota_errno > 0)
            {
                printf("[OTA] Stop retries: OneNET returned Ota-Errno=%d.\r\n",
                       g_last_ota_errno);
                break;
            }

            /*
             * 5. 检查本次数据是否完整。
             */
            if (bin_len == expected_len)
            {
                download_success = 1;

                printf("[OTA] Receive success: %lu bytes\r\n",
                       (unsigned long)bin_len);

                break;
            }

            printf("[OTA] Receive failed: %lu / %lu\r\n",
                   (unsigned long)bin_len,
                   (unsigned long)expected_len);

            delay_ms(500);
        }

        /*
         * 6. 当前分段多次下载失败。
         */
        if (!download_success)
        {
            printf("\r\n[OTA] DOWNLOAD FAILED!\r\n");
            printf("[OTA] Failed offset: %lu\r\n",
                   (unsigned long)write_offset);

            return 0;
        }

        /*
         * 7. 写入 Flash。
         *
         * 必须确保 FlashWrite8bit 的返回值：
         * 非 0 = 成功，0 = 失败。
         *
         * 这里沿用你原来的返回值判断方式。
         */
        if (!FlashWrite8bit(
                APP_ADDR_IN_FLASH + write_offset,
                bin_buffer,
                expected_len))
        {
            printf("[OTA] Flash write failed!\r\n");

            return 0;
        }

        /*
         * 8. Flash 写入成功后才推进偏移量。
         */
        write_offset += expected_len;

        /*
         * 9. 更新 LCD 下载进度。
         */
        {
            uint32_t percent =
                (write_offset * 100U) / OTA_SIZE;

            snprintf(lcd_text,
                     sizeof(lcd_text),
                     "DOWNLOAD: %lu%%",
                     (unsigned long)percent);

            LCD_ShowString(
                30,
                240,
                lcd_text,
                0xF800,
                0xFFFF,
                0
            );

            printf("[OTA] Progress: %lu%% (%lu/%lu)\r\n",
                   (unsigned long)percent,
                   (unsigned long)write_offset,
                   (unsigned long)OTA_SIZE);
        }

        delay_ms(20);
    }

    /*
     * 10. 最终长度检查。
     */
    if (write_offset != OTA_SIZE)
    {
        printf("[OTA] Firmware size mismatch!\r\n");
        return 0;
    }

    printf("\r\n========== OTA DOWNLOAD SUCCESS ==========\r\n");

    printf("[OTA] Total: %lu bytes\r\n",
           (unsigned long)write_offset);

    return 1;
}


void UART5_IRQHandler(void)
{
    uint32_t sr = UART5->SR;  /* 必须先读 SR，再按标志情况读 DR */

    /*
     * 一次 DR 读取同时完成 RXNE/IDLE/ORE 等标志清理。
     * 旧代码先在 RXNE 分支读 DR、随后又在 IDLE 分支读 DR，
     * 若下一个字节恰好到达，第二次读取可能把真实数据吞掉。
     */
    if ((sr & (USART_SR_RXNE | USART_SR_IDLE | USART_SR_ORE |
               USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
    {
        uint16_t dr = (uint16_t)UART5->DR;

        if ((sr & USART_SR_RXNE) != 0U)
        {
            uint8_t ch = (uint8_t)(dr & 0x00FFU);

            /* HTTP 数据流与 AT 分帧缓冲区同时保存。 */
            uart5_stream_push_from_isr(ch);

            if (g_uart5_rx_len < UART5_RX_BUF_SIZE - 1U)
                g_uart5_rx_buf[g_uart5_rx_len++] = ch;
        }

        if ((sr & USART_SR_ORE) != 0U)
            g_uart5_uart_overrun = 1U;
    }

    /* IDLE 标志在上面的 SR->DR 序列中已清除，这里只发布帧完成标记。 */
    if ((sr & USART_SR_IDLE) != 0U)
    {
        if (g_uart5_rx_len > 0U)
        {
            g_uart5_rx_buf[g_uart5_rx_len] = '\0';
            g_uart5_frame_ready = 1U;
        }
    }
}
