#include "stm32f4xx.h"
#include "usart.h"
#include "delay.h"
#include "stm32f4xx_Flash.h"

#include "boot_cfg.h"
#include "bsp_key.h"
#include "stdio.h"
#include "bsp_wifi_uart5.h"

#include "bsp_lcd.h"
#include "ascii.h"
#include <string.h>

char text[512];

void BoottoApp(void)
{
    /* 1. ȡ APP ��������һ������Ϊջ����ַ */
    uint32_t stackTopAddr = *((__IO uint32_t *)APP_ADDR_IN_FLASH);
    printf("stackTopAddr: 0x%08X\r\n", stackTopAddr);

    /* 2. ջ����ַ�Ϸ��Լ�飨������ SRAM ��Χ�ڣ� */
    if ((stackTopAddr >= RAM_START_ADDR) && (stackTopAddr < (RAM_START_ADDR + RAM_SIZE)))
    {
        /* 3. ȡ APP �������ڶ�������Ϊ Reset_Handler ��ַ */
        uint32_t resetHandlerAddr = *((__IO uint32_t *)(APP_ADDR_IN_FLASH + 4));
        printf("resetHandlerAddr: 0x%08X\r\n", resetHandlerAddr);

        /* 4. ��һ����� Reset_Handler ��ַ�Ƿ����� APP ���ڣ���ֹ��Ƭ��ת�� */
        if ((resetHandlerAddr < APP_ADDR_IN_FLASH) ||
            (resetHandlerAddr >= (APP_ADDR_IN_FLASH + APP_SIZE))) {
            printf("ERROR: resetHandlerAddr out of APP range\r\n");
            return;
        }

				    /* ����תǰ����ϵͳʱ���л��ڲ� HSI (16MHz)���ر��ⲿ���� */
					RCC_DeInit();               
					RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI); 
					while (RCC_GetSYSCLKSource() != 0x00) {}
				
        /* 5. �ر�ȫ���ж� */
        __disable_irq();

        /* 6. �ر����������жϣ����ʹ�� + ���� */
        for (int i = 0; i < 8; i++) {
            NVIC->ICER[i] = 0xFFFFFFFF;
            NVIC->ICPR[i] = 0xFFFFFFFF;
        }

        /* 7. �ر� SysTick��������ת������������� SysTick_Handler�� */
        SysTick->CTRL = 0;
        SysTick->LOAD = 0;
        SysTick->VAL  = 0;

        /* 8. �ض����������� APP ����APP �������Լ�������һ�Σ�������˫���գ� */
        SCB->VTOR = APP_ADDR_IN_FLASH;
        __DSB();
        __ISB();

        /* 9. ���� MSP Ϊ APP ��ջ�� */
        __set_MSP(stackTopAddr);

        /* 10. ��ת */
        FuncPtr jumpToApp = (FuncPtr)resetHandlerAddr;
        jumpToApp();
    }
    else {
        printf("ERROR: invalid stackTopAddr, cannot jump to APP\r\n");
    } 
}

int main(void)
{
	uart_init(115200);
	delay_init(168);
	
	TIM6_5S_Init();
	
		LCD_Init(); // �ڲ������ LCD_SPI_Init()
    
//		delay_ms(1000);
//		
//    // ��������ɫ
    LCD_Clear(0xFFFF); 
////	
		LCD_ShowString(30, 100, "welcome to version 1.0", 0xF800, 0xFFFF, 0);
	
		BSP_Key_Init();
	
	if(CheckNeedUpdate()) //检查参数区是否有参数
		{
			
			
			sprintf(text,"PG_Name:%s\nPG_Size:%d\nPG_TID:%d\n",OTA_NAME,OTA_SIZE,OTA_TID);
			
			
			LCD_ShowString(30, 50, text, 0xF800, 0xFFFF, 0);
			
			memset(text,0,512);
			
			LCD_ShowString(30, 120, "you will want to update ?", 0xF800, 0xFFFF, 0);
			ClearUpdateVerFlag(); //清除参数区参数
			
				LCD_ShowString(30,140,"if you want,press the key 5s",0xF800, 0xFFFF, 0);
			
			//5s时间考虑升级
				 BSP_TIM_SWITCH_ON();
		 
					while(!g_timer_5s_flag)
					{
							if(BSP_Key_Get_State() == Bit_RESET)
							{
									delay_ms(10);
								
									if(BSP_Key_Get_State() == Bit_RESET)
									{
										
										g_timer_5s_flag= 0 ;
										goto download;
										
//									printf("TEST1\n");
										
									}
							}
						delay_ms(5);
					}
					
					
		}
		
			LCD_ShowString(30, 120, "go to in 5s", 0xF800, 0xFFFF, 0);
		
			delay_ms(5000);
			
			BoottoApp();

		download:
		
	
				LCD_ShowString(30, 170,
						"START WIFI CONNECTING",
						0xF800, 0xFFFF, 0);

				wifi_uart5_init();

				wifi_connect_init();

				LCD_ShowString(10, 185,
						"CONNECT SUCCESS",
						0xF800, 0xFFFF, 0);

				/*
				 * 注意：
				 * ClearOLDApp 必须只擦除 OTA 目标分区，
				 * 不能擦除当前正在运行的 Bootloader 或应用程序。
				 */
				ClearOLDApp();

				LCD_ShowString(50, 200,
						"ERASE OLD APP",
						0xF800, 0xFFFF, 0);

				/*
				 * 执行 OTA 下载。
				 */
				if (Wifi_DOWNLOAD_OTA_Version() == 1)
				{
						LCD_ShowString(30, 260,
								"DOWNLOAD SUCCESS!",
								0xF800, 0xFFFF, 0);

						printf("[OTA] Prepare to boot new application!\r\n");

						delay_ms(10000);

						BoottoApp();
				}
				else
				{
						LCD_ShowString(30, 260,
								"DOWNLOAD FAILED!",
								0xF800, 0xFFFF, 0);

						printf("[OTA] Update aborted! Do not boot new application.\r\n");
				}
		
    while(1)
    {

			
    }
		
}


