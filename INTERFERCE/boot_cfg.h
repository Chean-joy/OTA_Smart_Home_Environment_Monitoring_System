#ifndef __BOOT_CFG_H
#define __BOOT_CFG_H

#include <stdint.h>
#include <stdbool.h>

/* ========== Flash 物理参数 ========== */
#define FLASH_BASE_ADDR         0x08000000UL
#define FLASH_TOTAL_SIZE        0x80000UL       /* 512 KB */

/* ========== 分区宏 ========== */
#define BOOTLOADER_ADDR         0x08000000UL
#define BOOTLOADER_SIZE         0x8000UL        /* 32 KB, Sector 0~1 */

#define PARAM_ADDR_IN_FLASH     0x08008000UL
#define PARAM_SIZE              0x4000UL        /* 16 KB, Sector 2 */

#define APP_ADDR_IN_FLASH       0x0800C000UL
#define APP_SIZE                0x74000UL       /* 448 KB, Sector 3~7 */

/* ========== 参数区结构 ========== */

#define OTA_BOOT_MODE 1 //定义OTA的升级标志为1


extern uint8_t OTA_FILE_CHEACK_inf[128];
extern uint8_t OTA_NAME[32];
extern uint32_t OTA_SIZE;
extern uint32_t OTA_TID;


/* ========== RAM 参数（F407 SRAM 0x20000000 ~ 0x2001FFFF） ========== */
#define RAM_START_ADDR          0x20000000UL
#define RAM_SIZE                0x20000UL       /* 128 KB */

/* ========== 函数指针类型 ========== */
typedef void (*FuncPtr)(void);


//检查是否需要去更新的函数
bool CheckNeedUpdate(void);

//清理参数区
void ClearUpdateVerFlag(void);

void ClearOLDApp(void);

#endif /* __BOOT_CFG_H */

