#include "BSP_ESP8266.h"

#include "string.h"
#include "stdbool.h"
#include "stdio.h" 
#include "cJSON.h"

uint8_t RX_CH;
uint8_t esp8266_RX_BUF[1024];
static uint16_t RX_Len =0;

//---------------------------------------------
// 函数名 : BSP_ESP8266_GET_RX_DATA_LEN
// 参数 : size (得到的数据大小)
// 返回 : 无
//---------------------------------------------
void BSP_ESP8266_GET_RX_DATA_LEN(uint16_t size)
{
	RX_Len = size;
}

//---------------------------------------------
// 函数名 : BSP_ESP8266_GET_RX_DATA
// 描述 : 获取ESP8266接收缓存数据
// 参数 : 无
// 返回 : 字符指针
//------------------------------------------------
uint8_t* BSP_ESP8266_GET_RX_DATA(void)
{
	return (&esp8266_RX_BUF[0]);
}


//---------------------------------------------
// 函数名 : ESP8266_C
// 描述 : 清空ESP8266接收缓存
// 参数 : 无
// 返回 : 无
//----------------------------------------------
void ESP8266_Clear(void)
{
	memset(esp8266_RX_BUF,0,sizeof(esp8266_RX_BUF));
	RX_Len = 0;
}


uint8_t ESP8266_SendData(uint8_t link_id, uint8_t *data, uint32_t len)
{
	char cmd[32];
	int timeout;
	ESP8266_Clear();
	sprintf(cmd, "AT+CIPSEND=%u,%lu\r\n", link_id, len);
	HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE, (uint8_t *)cmd, strlen(cmd), 1000);
	timeout = 1500;
	while (strstr((char *)esp8266_RX_BUF, ">") == NULL && --timeout)
		// Delay_ms(1);
		vTaskDelay(1);
	if (timeout == 0) {
        DEBUG_Print("CIPSEND no '>', RX=[%s]\r\n", (char*)esp8266_RX_BUF);
        return 1;        /* ← 让调用者能知道失败 */
    }
	HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE, data, len, 1000);
	return 0;
}

//==========================================================
//	函数名: ESP8266_SendCmd
//
//	参数: cmd(AT命令) ,res(匹配字符串)
//
//	锟斤拷诓锟斤拷锟斤拷锟�???cmd锟斤拷锟斤拷锟斤拷
//				res锟斤拷锟斤拷要锟斤拷锟侥凤拷锟斤拷指锟斤拷
//
//	返回:	0-成功	1-失败
//		
//==========================================================
_Bool ESP8266_SendCmd(char *cmd, char *res)
{
  HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE, (uint8_t *)cmd, strlen((const char *)cmd), 500);
	
	// Delay_ms(500);
	vTaskDelay(500);
	
	if(strstr((const char *)esp8266_RX_BUF, res) != NULL)
	{
		ESP8266_Clear();									//锟斤拷栈锟斤拷锟�???
				return 0;
	}
	else
	{
		
		return 1;
	}
	
}



//==========================================================
//  函数名 ： ESP8266_GetIPD
//  参数: data
//  返回 ： 字符指针		
//	说锟斤拷锟斤拷		锟斤拷同锟斤拷锟斤拷锟借备锟斤拷锟截的革拷式锟斤拷同锟斤拷锟斤拷要去锟斤拷锟斤拷
//				锟斤拷ESP8266锟侥凤拷锟截革拷式为	"+IPD,x:yyy"	x锟斤拷锟斤拷锟斤拷锟捷筹拷锟饺ｏ拷yyy锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷
//==========================================================
unsigned char *ESP8266_GetIPD(uint8_t *data, uint32_t len, unsigned short timeOut)
{
	char *ptrIPD = NULL;

	ESP8266_SendData(0, data, len);

	do {
		// Delay_ms(500);
		vTaskDelay(500);
		ptrIPD = strstr((char *)esp8266_RX_BUF, "IPD,");

		if (ptrIPD != NULL)
		{
			ptrIPD = strchr(ptrIPD, ':');
			if (ptrIPD != NULL)
			{
				ptrIPD++;
				return (unsigned char *)(ptrIPD);
			}
		}
	} while (timeOut--);

	return NULL;
}


//==========================================================
// 函数名 ： ESP8266_Init
// 参数 ： 无
// 返回 ： 无
// 描述 ： ESP8266初始化
//==========================================================
uint8_t ESP8266_Init(void)
{
	
	//----------------引脚配置已经在mx_main.c中配置了------
	// __HAL_RCC_GPIOB_CLK_ENABLE();
	// GPIO_InitTypeDef GPIO_Initure = {0};
	// //ESP8266锟斤拷位锟斤拷锟斤拷
	// GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP ;
	// GPIO_Initure.Pin = GPIO_PIN_15;			//GPIOB15EN锟斤拷锟斤拷  GPIOB14-锟斤拷位
	// GPIO_Initure.Speed = GPIO_SPEED_FREQ_MEDIUM;
	// HAL_GPIO_Init(GPIOB, &GPIO_Initure);
	// HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
	//------------------------------------------------------

	// HAL_UART_Receive_IT(BSP_ESP8266_UART_HANDLE, &RX_CH, 1);
	ESP8266_EN_HIGH;
	// Delay_ms(10);
	vTaskDelay(10);
	ESP8266_RST_HIGH;
	// Delay_ms(10);
	vTaskDelay(10);
	ESP8266_RST_LOW;
	vTaskDelay(10);
	ESP8266_RST_HIGH;
	// Delay_ms(10);
	vTaskDelay(10);

	HAL_UARTEx_ReceiveToIdle_IT(BSP_ESP8266_UART_HANDLE ,esp8266_RX_BUF, sizeof(esp8266_RX_BUF));

	uint8_t wait_count = 5;
	
	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,"AT\r\n",4,1000);
		// Delay_ms(500);
		vTaskDelay(500);
		if(strstr((const char *)esp8266_RX_BUF,"AT") != NULL)
		{
			DEBUG_Print("AT\r\n");
		
			ESP8266_Clear();
			
			break;
		}
	}while(wait_count);

	if(wait_count == 0)
	{
		DEBUG_Print("AT ERROR\r\n");
		return 1;
	}


	wait_count = 5;
	
	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,"AT+CWMODE=1\r\n",13,1000);
		vTaskDelay(2000);
		// Delay_ms(2000);
		if(strstr((const char *)esp8266_RX_BUF,"OK") != NULL)
		{
			DEBUG_Print("AT+CWMODE=1 OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);

	if(wait_count == 0)
	{
		DEBUG_Print("AT+CWMODE=1 ERROR\r\n");
		return 1;
	}

	wait_count = 5;
	
	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,"AT+CWDHCP=1,1\r\n",15,1000);
		// Delay_ms(2000);
		vTaskDelay(2000);
		if(strstr((const char *)esp8266_RX_BUF,"OK") != NULL)
		{
			DEBUG_Print("AT+CWDHCP=1,1 OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);
	
	if(wait_count == 0)
	{
		DEBUG_Print("AT+CWDHCP=1,1 ERROR\r\n");

		return 1;
	}

	wait_count = 5;
	
	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,"AT+CWQAP\r\n",10,1000);
		// Delay_ms(1000);
		vTaskDelay(1000);
		if(strstr((const char *)esp8266_RX_BUF,"OK") != NULL)
		{
			DEBUG_Print("AT+CWQAP OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);

	wait_count = 5;
	
	do{
		wait_count--; //设置多链接模式
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,"AT+CIPMUX=1\r\n",13,1000);
		// Delay_ms(1000);
		vTaskDelay(1000);
		if(strstr((const char *)esp8266_RX_BUF,"OK") != NULL)
		{
			DEBUG_Print("AT+CIPMUX=1 OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);

	if(wait_count == 0)
	{
		DEBUG_Print("AT+CIPMUX=1 ERROR\r\n");

		return 1;
	}
	
	wait_count = 6;

	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,(uint8_t*)ESP8266_WIFI_INFO,strlen(ESP8266_WIFI_INFO),1000);
		// Delay_ms(4000);
		vTaskDelay(4000);
		// DEBUG_Print("%s\r\n",esp8266_RX_BUF);
		if(strstr((const char *)esp8266_RX_BUF,"OK") != NULL)
		{
			DEBUG_Print("WI-IF GOT IP OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);

	if(wait_count == 0)
	{
		DEBUG_Print("WI-IF GOT IP ERROR\r\n");

		return 1;
	}

	wait_count = 5;

	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,(uint8_t*)ESP8266_ONENET_INFO,strlen(ESP8266_ONENET_INFO),1000);
		// Delay_ms(2000);
		vTaskDelay(2000);
		if(strstr((const char *)esp8266_RX_BUF,"CONNECT") != NULL)
		{
			DEBUG_Print("CONNECT OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);

	if(wait_count == 0)
	{
		DEBUG_Print("CONNECT ERROR\r\n");

		return 1;
	}
	
	return 0;
}

void ESP8266_Close(void)
{

	uint8_t wait_count = 5;
	
	do{
		wait_count--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,"AT+CWQAP\r\n",10,1000);
		// Delay_ms(2000);
		vTaskDelay(2000);
		if(strstr((const char *)esp8266_RX_BUF,"OK") != NULL)
		{
			DEBUG_Print("AT+CWQAP OK\r\n");
		
			ESP8266_Clear();	
			
			break;
		}
	}while(wait_count);

	ESP8266_EN_LOW;

	vTaskDelay(500);
	// Delay_ms(500);
}


uint8_t ESP8266_RE_CONNECT_ONENET(void)
{

	uint8_t wait_count1 = 5;
	ESP8266_SendCmd("AT+CIPCLOSE\r\n", "OK");
	ESP8266_Clear();
	do{
		wait_count1--;
		HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE,(uint8_t*)ESP8266_ONENET_INFO,strlen(ESP8266_ONENET_INFO),1000);
		// Delay_ms(2000);
		vTaskDelay(2000);
		if(strstr((const char *)esp8266_RX_BUF,"CONNECT") != NULL)
		{
			DEBUG_Print("CONNECT OK\r\n");
	
			ESP8266_Clear();	
		
			break;
		}
	}while(wait_count1);

	if(wait_count1 == 0)
	{
		return 1; //连接失败
	}

	if(OneNet_DevLink())
	{
		// vTaskDelay(2000);
		return 1; //连接失败
	}

	return 0; //连接成功
}


//uint8_t Wifi_check_OTA_Version(void)
//{
//   // 1. 发送 HTTP 请求获取响应
////    uint8_t res = Send_data_get_reply(OTA_VERSION_CHEACK_URL, wifi_buff, &wifi_buff_lens, 1000);
//		memset(esp8266_RX_BUF,0,sizeof(esp8266_RX_BUF )); //先全部清零 
//  
//	uint8_t res = HAL_UART_Transmit(BSP_ESP8266_UART_HANDLE, OTA_VERSION_CHEACK_URL, strlen((const char *)OTA_VERSION_CHEACK_URL), 1000);;
//    if (res != HAL_OK) {
//        printf("Send_data_get_reply failed, res = %d\n", res);
//        return 1;
//    }
//		
//		//等待500ms,等待ESP8266回收完毕
//		vTaskDelay(500);
//		
//		DEBUG_Print("RAW: [%s]\r\n", (char*)esp8266_RX_BUF);
//		
//    // 2. 检查是否接收到服务器响应
//    if (strstr((char*)esp8266_RX_BUF, "+HTTPCLIENT") == NULL) {
//        printf("No +HTTPCLIENT found in response.\n");
//        return 1;
//    }

//    // 3. 查找 JSON 字符串的起始位置（跳过 +HTTPCLIENT:184, 等前缀）
//    char *json_str = strstr((char*)esp8266_RX_BUF, "{");
//    if (json_str == NULL) {
//				printf("%s",esp8266_RX_BUF);
//        printf("JSON start symbol '{' not found.\n");
//        return 1;
//    }

//    // 4. 解析 JSON
//    cJSON *root = cJSON_Parse(json_str);
//    if (root == NULL) {
//        printf("cJSON_Parse failed.\n");
//        return 1;
//    }

//		
//    // 5. 获取 code 字段并判断状态
//    cJSON *code = cJSON_GetObjectItem(root, "code");
//    if (code == NULL || code->type != cJSON_Number || code->valueint != 0) {
//        printf("JSON response error, code != 0.\n");
//        cJSON_Delete(root);
//        return 1;
//    }
//		
//		//获取MSG对应的字段
//		cJSON *msg = cJSON_GetObjectItem(root,"msg");
//		if(msg == NULL || msg->type !=cJSON_String)
//		{
//				printf("JSON 'msg' object not found.\n");
//				cJSON_Delete(root);
//				return 1;
//		}
//		
//		if(strcmp(msg->valuestring,"not exist")==0)
//		{
//				printf("there is not New Version\n");
//				cJSON_Delete(root);
//				return 2; //表示没有OTA升级包 
//		}

//    // 6. 获取 data 对象
//    cJSON *data = cJSON_GetObjectItem(root, "data");
//    if (data == NULL || data->type != cJSON_Object) {
//        printf("JSON 'data' object not found.\n");
//        cJSON_Delete(root);
//        return 1;
//    }

//    // 7. 提取 target (固件名称)
//    cJSON *target = cJSON_GetObjectItem(data, "target");
//    if (target && target->type == cJSON_String && target->valuestring) {
//        strncpy(current_ota_info.target, target->valuestring, sizeof(current_ota_info.target) - 1);
//        current_ota_info.target[sizeof(current_ota_info.target) - 1] = '\0'; // 确保字符串以 '\0' 结尾
//        printf("target: %s\n", current_ota_info.target);
//    }

//    // 8. 提取 tid (任务ID)
//    cJSON *tid = cJSON_GetObjectItem(data, "tid");
//    if (tid && tid->type == cJSON_Number) {
//        current_ota_info.tid = tid->valueint;
//        printf("tid: %d\n", current_ota_info.tid);
//    }

//    // 9. 提取 size (固件大小)
//    cJSON *size = cJSON_GetObjectItem(data, "size");
//    if (size && size->type == cJSON_Number) {
//        current_ota_info.size = size->valueint;
//        printf("size: %d\n", current_ota_info.size);
//    }

//    // 10. 提取 md5 (校验值)
//    cJSON *md5 = cJSON_GetObjectItem(data, "md5");
//    if (md5 && md5->type == cJSON_String && md5->valuestring) {
//        strncpy(current_ota_info.md5, md5->valuestring, sizeof(current_ota_info.md5) - 1);
//        current_ota_info.md5[sizeof(current_ota_info.md5) - 1] = '\0';
//        printf("md5: %s\n", current_ota_info.md5);
//    }

//    // 11. 释放 cJSON 占用的内存，防止内存泄漏
//    cJSON_Delete(root);

//		//清除ESP8266的缓存
//		memset(esp8266_RX_BUF,0,sizeof esp8266_RX_BUF);
//		
//    return 0; // 成功
//}




