#include "Com_Store.h"

uint8_t OTA_FILE_Inf[128] = {0};
uint8_t OTA_FILE_CHEACK_inf[128]={0};


// 给App用
bool SetUpdateVerFlag(void)
{
	// 先擦除参数区域
    if (!FlashErase(PARAM_ADDR_IN_FLASH, sizeof(OTA_FILE_Inf))) {
			DEBUG_Print("V1");
        return false;
    }
		
	
		sprintf((char*)OTA_FILE_Inf,"terget:%s,tid:%d,size:%lu",
			current_ota_info.target,current_ota_info.tid,current_ota_info.size);
		
		
		FlashWrite8bit(PARAM_ADDR_IN_FLASH,OTA_FILE_Inf,strlen((char*)OTA_FILE_Inf));
		DEBUG_Print("V2");
		
		//检查是否写入成功
		if (!FlashRead(PARAM_ADDR_IN_FLASH, OTA_FILE_CHEACK_inf,strlen((char*)OTA_FILE_Inf))) {
        return false;
    }
		
		DEBUG_Print("V3");
		uint8_t res = strcmp((char*)OTA_FILE_Inf,(char*)OTA_FILE_CHEACK_inf);
		
		DEBUG_Print("FLASH DATA:%s\n",OTA_FILE_Inf);
		
		memset(OTA_FILE_Inf,0,sizeof OTA_FILE_CHEACK_inf);
		memset(OTA_FILE_CHEACK_inf,0,sizeof OTA_FILE_CHEACK_inf);
		if(!res)
		{
				return true;
		}
		return false;

}

// 给Bootloader用
bool CheckNeedUpdate(void)
{


	
	
}

void ClearUpdateVerFlag(void)
{
	
	
	
	
}









