#include "boot_cfg.h"
#include <string.h>

#include "Com_Flash.h"
#include "delay.h"

#if OTA_BOOT_MODE
uint8_t OTA_FILE_CHEACK_inf[128]={0};
uint8_t OTA_NAME[32] = {0};
uint32_t OTA_SIZE = 0;
uint32_t OTA_TID = 0;
#endif

// 给Bootloader用
bool CheckNeedUpdate(void){
		#if OTA_BOOT_MODE
		if (!FlashRead(PARAM_ADDR_IN_FLASH, OTA_FILE_CHEACK_inf,sizeof(OTA_FILE_CHEACK_inf))) 
		{
        return false;
    }
		//开始解析数据
		/**
		数据格式:
		*  sprintf((char*)OTA_FILE_Inf,"terget:%s,tid:%d,size:%d",
		*		current_ota_info.target,current_ota_info.tid,current_ota_info.size);
		*/
		uint16_t i = 0;
		
		char* index_n = strstr((char *)OTA_FILE_CHEACK_inf,"terget:");
		if(index_n == NULL) return false;
		else {
			index_n+=7;
			while(*index_n!=',')
			{
				OTA_NAME[i++] = *index_n;
				index_n ++;
			}
		}
		index_n = strstr((char *)OTA_FILE_CHEACK_inf,"tid:");
		if(index_n == NULL) return false;
		else {
			index_n+=4;
			while(*index_n!=',')
			{
				OTA_TID = ((*index_n)-'0')+OTA_TID*10;
				index_n ++;
			}
		}
		index_n = strstr((char *)OTA_FILE_CHEACK_inf,"size:");
		if(index_n == NULL) return false;
		else {
			index_n+=5;
			
			//PS;我知道有5位数据,这是一个BUG,你需要自己在后面添加一个
			
//			uint8_t i = 0;
			while((uint8_t)(*index_n) != 0xFF)
			{
				OTA_SIZE = ((*index_n)-'0')+OTA_SIZE*10;
				printf("ch:%c",*index_n);
				
				index_n ++;
			}
		}
		memset(OTA_FILE_CHEACK_inf,0,128);
		
		return true;
		#else
		//普通参数标志位
    uint16_t update_flag = 0xFFFF;

    // 读取需要升级标志位
    if (!FlashRead(PARAM_ADDR_IN_FLASH, (uint8_t *)&update_flag, sizeof(update_flag))) {
        return false;
    }

    return (update_flag == NEED_UPDATE_VERSION_FLAG);
		#endif
}


//清理参数区
void ClearUpdateVerFlag(void){
		#if OTA_BOOT_MODE
		FlashErase(PARAM_ADDR_IN_FLASH, 128);
		#else
    // 擦除参数区域 清理普通标志
    (void)FlashErase(PARAM_ADDR_IN_FLASH, sizeof(uint16_t));
		#endif
}

//#define ADDR_FLASH_SECTOR_0     ((uint32_t)0x08000000)  // 16 KB
//#define ADDR_FLASH_SECTOR_1     ((uint32_t)0x08004000)  // 16 KB
//#define ADDR_FLASH_SECTOR_2     ((uint32_t)0x08008000)  // 16 KB
//#define ADDR_FLASH_SECTOR_3     ((uint32_t)0x0800C000)  // 16 KB
//#define ADDR_FLASH_SECTOR_4     ((uint32_t)0x08010000)  // 64 KB
//#define ADDR_FLASH_SECTOR_5     ((uint32_t)0x08020000)  // 128 KB
//#define ADDR_FLASH_SECTOR_6     ((uint32_t)0x08040000)  // 128 KB
//#define ADDR_FLASH_SECTOR_7     ((uint32_t)0x08060000)  // 128 KB

void ClearOLDApp(void)
{
	//檫除第3个到第7个 128没有意义,只是为了方便计算
		// 擦除整个扇区，传大一点的值或者直接写逻辑
    if(!FlashErase(ADDR_FLASH_SECTOR_3, 16 * 1024)) printf("Erase Sec3 Fail!\r\n"); 
    delay_ms(100);
    if(!FlashErase(ADDR_FLASH_SECTOR_4, 64 * 1024)) printf("Erase Sec4 Fail!\r\n"); 
    // ... 依次检查
		delay_ms(100);
	
		if(!FlashErase(ADDR_FLASH_SECTOR_5, 128 * 1024)) printf("Erase Sec5 Fail!\r\n"); 
	
		delay_ms(100);
	
		if(!FlashErase(ADDR_FLASH_SECTOR_6, 128 * 1024)) printf("Erase Sec6 Fail!\r\n");
	
		delay_ms(100);
	
		if(!FlashErase(ADDR_FLASH_SECTOR_7, 128 * 1024)) printf("Erase Sec7 Fail!\r\n");
	
    printf("ClearOLDApp Done.\r\n");	
}


