#ifndef __COM_STORE_H__
#define __COM_STORE_H__

#include "Com_IAP.h"
#include "Com_Flash.h"
#include "BSP_ESP8266_HTTP_GET_API.h"
#include "stdbool.h"

#define PARAM_ADDR_IN_FLASH 0x08008000U


// 给App用
bool SetUpdateVerFlag(void);   // 设置升级标记

// 给Bootloader用
bool CheckNeedUpdate(void);    // 检查升级标记
void ClearUpdateVerFlag(void); // 清理升级标记

#endif







