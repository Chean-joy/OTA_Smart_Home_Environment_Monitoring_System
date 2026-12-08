#ifndef __BSP_ESP8266_HTTP_GET_API_H__
#define __BSP_ESP8266_HTTP_GET_API_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "BSP_ESP8266.h"


/*======================= 和风天气接口配置（按需修改） =======================*/
#define WEATHER_API_HOST     "wttr.in"
#define WEATHER_API_PORT     80                              /* HTTP */
/* BSP_ESP8266_HTTP_GET_API.h */
#define WEATHER_API_PATH  "/Nanchang?format=%C;%t;%h"

#define WEATHER_CITY_LOC     "101240101"        /* 南昌 城市ID */
#define WEATHER_API_KEY      "你的APIKEY"        /* 和风天气开发者 key */
/*========================================================================*/

/*======================= OTA获取请求 =======================*/
#define OTA_API_HOST  "iot-api.heclouds.com"
#define TOKEN "version=2018-10-31&res=products%2FOfjy3iZQ4m%2Fdevices%2FF407VET6&et=1956499200&method=md5&sign=JWqWZGHAbWJwT0ZIkWng%2FA%3D%3D"
#define OTA_API_PATH  "/fuse-ota/Ofjy3iZQ4m/F407VET6/check?type=1&version=1.0"
/*========================================================================*/


//OTA升级包的结构
typedef struct {
    char target[32]; // 固件名称
    int  tid;        // 任务ID
    uint32_t size;       // 固件大小
    char md5[33];    // md5 校验值 (32位字符串 + '\0')
} ota_info_t;


/* 天气数据结构 */
typedef struct {
    char text[48];      /* 天气现象文字，如 "晴" / "多云" */
    int  temp;          /* 温度（摄氏度） */
    int  humidity;      /* 相对湿度 % */
} Weather_Data_t;

extern ota_info_t current_ota_info;

/* 网络时间结构（北京时间 UTC+8） */
typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
} Net_Time_t;

/*--------------------------------------------------------
 * 函数名: ESP8266_GetWeather_Nanchang
 * 功能  : 通过 HTTPS 获取江西南昌实时天气（阻塞式）
 * 参数  : weather - 输出天气数据
 * 返回  : 0-成功  1-失败
 *--------------------------------------------------------*/
//_Bool ESP8266_GetWeather_Nanchang(Weather_Data_t *weather);

//拆分成4个独立的函数
/* 建立 TCP 连接 */
_Bool ESP8266_HTTP_Connect(unsigned char ID,const char *host, uint16_t port,
                           const char *expect, uint16_t timeout_ms);

/* 发送 GET 请求（内部 CIPSEND） */
_Bool ESP8266_HTTP_SendGet(unsigned char ID,const char *host, const char *path,
                           uint16_t timeout_ms);

/* 等 +IPD 并剥前缀，输出纯 body（不含 HTTP 头）*/
_Bool ESP8266_HTTP_ReadBody(char *out, uint16_t out_size,
                            uint16_t timeout_ms);

/* 关闭连接 */
void  ESP8266_HTTP_Close(uint8_t link_id);

_Bool ESP8266_GetWeather_Nanchang(Weather_Data_t *weather);

/*--------------------------------------------------------
 * 函数名: ESP8266_Get_Network_Time
 * 功能  : 通过 HTTPS 响应的 Date 头获取网络时间（阻塞式）
 * 参数  : time - 输出北京时间（UTC+8）
 * 返回  : 0-成功  1-失败
 *--------------------------------------------------------*/
_Bool ESP8266_Get_Network_Time(Net_Time_t *time);

/*--------------------------------------------------------
 * 函数名: Wifi_check_OTA_Version
 * 功能  : 通过 HTTPS 响应的 Date 头获取版本数据
 * 参数  : time - 输出北京时间（UTC+8）
 * 返回  : 0-成功  1-失败
 *--------------------------------------------------------*/
uint8_t Wifi_check_OTA_Version(void);

#ifdef __cplusplus
}
#endif

#endif
