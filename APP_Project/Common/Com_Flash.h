#ifndef __COM_FLASH_H__
#define __COM_FLASH_H__

#include "stm32f4xx_hal.h"              // HAL 库总入口，通常已包含 flash 基础声明
#include "stm32f4xx_hal_flash.h"        // Flash 基础操作：解锁/上锁、编程等
#include "stm32f4xx_hal_flash_ex.h"     // Flash 扩展操作：扇区擦除、擦除结构体定义
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>                   // 测试函数需要


#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000)  // 16 KB
#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000)  // 16 KB
#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000)  // 16 KB
#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000)  // 16 KB
#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000)  // 64 KB
#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000)  // 128 KB
#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000)  // 128 KB
#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000)  // 128 KB




#define FlashWrite(addr,p,n)				FlashWrite8bit(addr,p,n)
/**
*******************************************************************
* @function 指定地址开始读出指定个数的数据
* @param    readAddr,读取地址
* @param    pBuffer,数组首地址
* @param    numToRead,要读出的数据个数
* @return   
*******************************************************************
*/
bool FlashRead(uint32_t readAddr, uint8_t *pBuffer, uint32_t numToRead);

/**
*******************************************************************
* @function 指定地址开始写入指定个数的数据
* @param    writeAddr,写入地址
* @param    pBuffer,数组首地址
* @param    numToWrite,要写入的数据个数
* @return                                                         
*******************************************************************
*/
bool FlashWrite8bit(uint32_t writeAddr, uint8_t *pBuffer, uint32_t numToWrite);
bool FlashWrite16bit(uint32_t writeAddr, uint16_t *pBuffer, uint32_t numToWrite);

/**
*******************************************************************
* @function 擦除从eraseAddr开始到eraseAddr + numToErase的页
* @param    eraseAddr,地址
* @param    numToErase,对应写入数据时的个数
* @return                                                         
*******************************************************************
*/
bool FlashErase(uint32_t eraseAddr, uint32_t numToErase);

// 读写字符串
void FlashDrvTestStr(void);
// 读写字节数组
void FlashDrvTest(void);
// 测试 读改写 流程
void FlashDrvTestModity(void);

#endif
