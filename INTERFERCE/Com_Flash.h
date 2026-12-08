#ifndef __COM_FLASH_H__
#define __COM_FLASH_H__

#include "stm32f4xx.h"                 // 标准库总入口
#include "stm32f4xx_flash.h"           // SPL Flash 驱动（解锁/擦除/编程）
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000)  // 16 KB
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000)  // 16 KB
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000)  // 16 KB
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000)  // 16 KB
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000)  // 64 KB
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000)  // 128 KB
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000)  // 128 KB
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000)  // 128 KB

#define FlashWrite(addr,p,n)    FlashWrite8bit(addr,p,n)

bool FlashRead(uint32_t readAddr, uint8_t *pBuffer, uint32_t numToRead);
bool FlashWrite8bit(uint32_t writeAddr, uint8_t *pBuffer, uint32_t numToWrite);
bool FlashWrite16bit(uint32_t writeAddr, uint16_t *pBuffer, uint32_t numToWrite);
bool FlashErase(uint32_t eraseAddr, uint32_t numToErase);

void FlashDrvTestStr(void);
void FlashDrvTest(void);
void FlashDrvTestModity(void);

#endif

