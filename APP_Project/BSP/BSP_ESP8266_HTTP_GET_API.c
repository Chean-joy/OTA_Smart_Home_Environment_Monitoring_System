#include "BSP_ESP8266_HTTP_GET_API.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/*=====================================================================
 *  HTTPS 请求协议说明
 *
 *  1. AT+CIPSTART="SSL","devapi.qweather.com",443   建立 SSL 连接
 *  2. AT+CIPSEND=<len>                             开始发送，等 ">" 提示符
 *  3. 发送标准 HTTP/1.1 GET 请求：
 *        GET /v7/weather/now?location=101240101&key=xxx HTTP/1.1
 *        Host: devapi.qweather.com
 *        User-Agent: ESP8266/1.0
 *        Accept: *\
 *
 *        Connection: close
 *
 *  4. 服务器返回 +IPD,<len>:<HTTP响应头+JSON>
 *  5. 找到 JSON 起始 '{'，用 cJSON 解析 "now" 对象
 *  6. AT+CIPCLOSE 关闭连接
 *=====================================================================*/

/* 轮询等待 RX 缓冲里出现 keyword，返回首次出现位置（超时返回 NULL） */
static const char *esp8266_wait_str(const char *keyword, uint16_t timeout_ms)
{
    uint16_t step = 100;
    while (timeout_ms > 0) {
        vTaskDelay(step);
        timeout_ms -= step;
        if (strstr((const char *)BSP_ESP8266_GET_RX_DATA(), keyword) != NULL) {
            return (const char *)BSP_ESP8266_GET_RX_DATA();
        }
    }
    return NULL;
}

/* 发 AT 命令并等待预期应答（可设长超时，适合 SSL 建连） */
static _Bool esp8266_send_at(const char *cmd, const char *expect, uint16_t timeout_ms)
{
    ESP8266_Clear();
    HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE, (uint8_t *)cmd, strlen(cmd), 1000);
    return esp8266_wait_str(expect, timeout_ms) != NULL;
}



/**
*
*	进行HTTP请求连接
*/
_Bool ESP8266_HTTP_Connect(unsigned char ID,const char *host, uint16_t port,
                           const char *expect, uint16_t timeout_ms)
{
    char at_cmd[96];
    if (!host) return 1;

    ESP8266_Clear();
    snprintf(at_cmd, sizeof(at_cmd),
             "AT+CIPSTART=%d,\"TCP\",\"%s\",%u\r\n",ID,host, port);

    if (!esp8266_send_at(at_cmd, expect ? expect : "CONNECT", timeout_ms)) {
        DEBUG_Print("connect fail\r\n");
        return 1;
    }
    ESP8266_Clear();
    return 0;
}


/**
*
*	进行HTTP发送GET消息
*/
_Bool ESP8266_HTTP_SendGet(unsigned char ID,const char *host, const char *path,
                           uint16_t timeout_ms)
{
    char req[256];
    int  req_len;

    if (!host || !path) return 1;

    req_len = snprintf(req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "User-Agent: ESP8266/1.0\r\n"
        "Accept: */*\r\n"
        "Connection: close\r\n"
        "\r\n",
        path, host);

    if (ESP8266_SendData(ID, (uint8_t*)req, req_len) != 0) {
        DEBUG_Print("send fail\r\n");
        return 1;
    }
    return 0;
}

//读取消息
_Bool ESP8266_HTTP_ReadBody(char *out, uint16_t out_size,
                            uint16_t timeout_ms)
{
    char *buf, *ipd, *colon, *body = NULL;
    char *p;
    uint16_t clen = 0;
    uint16_t elapsed = 0;

    if (!out || out_size == 0) return 1;
    out[0] = '\0';

    /* ① 等 "+IPD," 出现且 body 有内容 */
    while (elapsed < timeout_ms) {
        vTaskDelay(100);
        elapsed += 100;

        buf   = (char *)BSP_ESP8266_GET_RX_DATA();
        ipd   = strstr(buf, "+IPD,");
        if (!ipd) continue;
        colon = strchr(ipd, ':');
        if (!colon) continue;
        body  = strstr(colon + 1, "\r\n\r\n");
        if (body && strlen(body + 4) >= 3) break;
        body = NULL;
    }
    if (!body) {
        DEBUG_Print("no body, RX=[%s]\r\n", (char*)BSP_ESP8266_GET_RX_DATA());
        return 1;
    }
    body += 4;

    /* ② 剥 +IPD 前缀 / chunked 长度行，累积到 out */
    p = body;
    while (*p && clen < out_size - 1) {

        if (strncmp(p, "+IPD,", 5) == 0) {
            char *c = strchr(p, ':');
            if (!c) break;
            p = c + 1;
            continue;
        }

        /* chunked 结束 \r\n0\r\n */
        if (p[0]=='\r' && p[1]=='\n' && p[2]=='0' &&
            p[3]=='\r' && p[4]=='\n') break;

        /* chunked 长度行 "<hex>\r\n"（≤4位） */
        if ((*p>='0'&&*p<='9')||(*p>='a'&&*p<='f')||(*p>='A'&&*p<='F')) {
            char *crlf = strstr(p, "\r\n");
            if (crlf && (crlf - p) <= 4) {
                int hx = 1, i;
                for (i = 0; i < crlf - p; i++) {
                    char c = p[i];
                    if (!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F'))) {
                        hx = 0; break;
                    }
                }
                if (hx) { p = crlf + 2; continue; }
            }
        }

        out[clen++] = *p++;
    }
    out[clen] = '\0';

    return (clen > 0) ? 0 : 1;
}

//关闭HTTP请求协议
void ESP8266_HTTP_Close(uint8_t link_id)
{
    char cmd[24];
    snprintf(cmd, sizeof(cmd), "AT+CIPCLOSE=%u\r\n", link_id);
    ESP8266_SendCmd(cmd, "OK");
    ESP8266_Clear();
}

ota_info_t current_ota_info;

uint8_t Wifi_check_OTA_Version(void)
{
    char body[512] = {0}; // 为JSON响应预留足够空间
    uint8_t ret = 1;

    // 1. 建立TCP连接
    if (ESP8266_HTTP_Connect(2,OTA_API_HOST, 80, "CONNECT", 8000) != 0) {
        DEBUG_Print("OTA connect fail\r\n");
        goto out;
    }

        // 2. 发送 GET 请求（带 Authorization token）
    char req[512];
    int req_len = snprintf(req, sizeof(req),
        "GET %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Authorization: %s\r\n"
        "Connection: close\r\n"
        "\r\n",
        OTA_API_PATH, OTA_API_HOST, TOKEN);

    if (ESP8266_SendData(2, (uint8_t *)req, req_len) != 0) {   // ← 直接发 req，别用 ESP8266_HTTP_SendGet
        DEBUG_Print("OTA send fail\r\n");
        goto out;
    }


    // 3. 读取响应Body
    if (ESP8266_HTTP_ReadBody(body, sizeof(body), 10000) != 0) {
        DEBUG_Print("OTA read body fail\r\n");
        goto out;
    }
		
		DEBUG_Print("body:%s\n",body);

    // 4. 解析JSON (复用你现有的解析代码)
    char *json_str = strstr(body, "{");
    if (json_str == NULL) {
        DEBUG_Print("OTA no JSON, body=[%s]\r\n", body);
        goto out;
    }
		
    cJSON *root = cJSON_Parse(json_str);
    if (root == NULL) {
        printf("cJSON_Parse failed.\n");
        goto out;
    }

//		
    // 5. 获取 code 字段并判断状态
    cJSON *code = cJSON_GetObjectItem(root, "code");
    if (code == NULL || code->type != cJSON_Number) {
        printf("JSON response error.\n");
        cJSON_Delete(root);
         goto out;
    }
//		
		//获取MSG对应的字段
		cJSON *msg = cJSON_GetObjectItem(root,"msg");
		if(msg == NULL || msg->type !=cJSON_String)
		{
				printf("JSON 'msg' object not found.\n");
				cJSON_Delete(root);
				 goto out;
		}
//		
		if(strcmp(msg->valuestring,"not exist")==0)
		{
				printf("there is not New Version\n");
				cJSON_Delete(root);
				ret = 2;
				 goto out; //表示没有OTA升级包 
		}

//    // 6. 获取 data 对象
    cJSON *data = cJSON_GetObjectItem(root, "data");
    if (data == NULL || data->type != cJSON_Object) {
        printf("JSON 'data' object not found.\n");
        cJSON_Delete(root);
        goto out;
    }

    // 7. 提取 target (固件名称)
    cJSON *target = cJSON_GetObjectItem(data, "target");
    if (target && target->type == cJSON_String && target->valuestring) {
        strncpy(current_ota_info.target, target->valuestring, sizeof(current_ota_info.target) - 1);
        current_ota_info.target[sizeof(current_ota_info.target) - 1] = '\0'; // 确保字符串以 '\0' 结尾
        printf("target: %s\n", current_ota_info.target);
    }

    // 8. 提取 tid (任务ID)
    cJSON *tid = cJSON_GetObjectItem(data, "tid");
    if (tid && tid->type == cJSON_Number) {
        current_ota_info.tid = tid->valueint;
        printf("tid: %d\n", current_ota_info.tid);
    }

    // 9. 提取 size (固件大小)
    cJSON *size = cJSON_GetObjectItem(data, "size");
    if (size && size->type == cJSON_Number) {
        current_ota_info.size = size->valueint;
        printf("size: %d\n", current_ota_info.size);
    }

    // 10. 提取 md5 (校验值)
    cJSON *md5 = cJSON_GetObjectItem(data, "md5");
    if (md5 && md5->type == cJSON_String && md5->valuestring) {
        strncpy(current_ota_info.md5, md5->valuestring, sizeof(current_ota_info.md5) - 1);
        current_ota_info.md5[sizeof(current_ota_info.md5) - 1] = '\0';
        printf("md5: %s\n", current_ota_info.md5);
    }

    // 11. 释放 cJSON 占用的内存，防止内存泄漏
    cJSON_Delete(root);
		
    ret = 0;

out:
    ESP8266_HTTP_Close(2);
    return ret;
}

//多链接模式下ID号为1
_Bool ESP8266_GetWeather_Nanchang(Weather_Data_t *weather)
{
    char body[128] = {0};
    _Bool ret = 1;

    if (!weather) return 1;
    weather->text[0]  = '\0';
    weather->temp     = 0;
    weather->humidity = 0;

    if (ESP8266_HTTP_Connect(1,WEATHER_API_HOST, WEATHER_API_PORT,
                             "CONNECT", 8000) != 0) goto out;

    if (ESP8266_HTTP_SendGet(1,WEATHER_API_HOST, WEATHER_API_PATH,
                             2000) != 0) goto out;

    if (ESP8266_HTTP_ReadBody(body, sizeof(body), 10000) != 0) goto out;

    /* 按 ';' 三段解析 "Sunny;+25°C;65%" */
    char *s1 = strchr(body, ';');
    char *s2 = s1 ? strchr(s1 + 1, ';') : NULL;
    if (!s1 || !s2) {
        DEBUG_Print("body parse fail: [%s]\r\n", body);
        goto out;
    }
    int n = s1 - body;
    if (n > (int)sizeof(weather->text) - 1) n = sizeof(weather->text) - 1;
    memcpy(weather->text, body, n);
    weather->text[n] = '\0';
    weather->temp     = atoi(s1 + 1);
    weather->humidity = atoi(s2 + 1);
    ret = 0;

out:
    ESP8266_HTTP_Close(1);
    return ret;
}


/*=====================================================================
 *  网络时间获取：用 SNTP（UDP，不需要 SSL）
 *
 *  1. AT+CIPSNTPCFG=1,8,"ntp.aliyun.com"   使能SNTP + 时区8(北京)
 *  2. AT+CIPSNTPTIME?                       查询时间
 *     返回 +CIPSNTPTIME:Sun Aug 15 20:17:18 2026（已是本地时间）
 *=====================================================================*/

/* 月名缩写 → 数字 */
static uint8_t month_name_to_num(const char *mon)
{
    static const char *names[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                  "Jul","Aug","Sep","Oct","Nov","Dec"};
    uint8_t i;
    for (i = 0; i < 12; i++) {
        if (strncmp(mon, names[i], 3) == 0) {
            return (uint8_t)(i + 1);
        }
    }
    return 0;
}

_Bool ESP8266_Get_Network_Time(Net_Time_t *time)
{
    char wday[4];
    char mon[4];
    int  day, year, hour, min, sec;
    char *ptr = NULL;
    uint8_t retry;

    if (time == NULL) {
        return 1;
    }

    /* 1. 使能 SNTP：时区 8（北京时间），用阿里云 NTP */
    ESP8266_SendCmd("AT+CIPSNTPCFG=1,8,\"ntp.aliyun.com\"\r\n", "OK");

    /* 2. 轮询查询时间，直到同步到有效年份（>=2020） */
    for (retry = 0; retry < 10; retry++) {
        ESP8266_Clear();
        HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,
                          (uint8_t *)"AT+CIPSNTPTIME?\r\n",
                          strlen("AT+CIPSNTPTIME?\r\n"), 1000);
        vTaskDelay(1000);

        ptr = strstr((char *)BSP_ESP8266_GET_RX_DATA(), "+CIPSNTPTIME:");
        if (ptr == NULL) {
            continue;
        }

        /* 解析 "+CIPSNTPTIME:Sun Aug 15 20:17:18 2026" */
        if (sscanf(ptr, "+CIPSNTPTIME:%3s %3s %d %d:%d:%d %d",
                   wday, mon, &day, &hour, &min, &sec, &year) == 7 &&
            year >= 2020) {
            time->year   = (uint16_t)year;
            time->month  = month_name_to_num(mon);
            time->day    = (uint8_t)day;
            time->hour   = (uint8_t)hour;
            time->minute = (uint8_t)min;
            time->second = (uint8_t)sec;
            ESP8266_Clear();
            return 0;
        }
    }

    DEBUG_Print("sntp time sync failed");
    return 1;
}




