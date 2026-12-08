#include "BSP_DHT11.h"
// #include "Delay_us.h"   // 微秒延时函数，见下文说明

//FREERTOS
#include "FreeRTOSConfig.h"
#include "FreeRTOS.h"
#include "task.h"

static void DHT11_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

static void DHT11_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

static uint8_t DHT11_ReadByte(void)
{
    uint8_t byte = 0;
    for (uint8_t i = 0; i < 8; i++) {
        // 等待低电平结束 (50us)
        while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == 0);
        // 延时 40us，判断高电平持续时间
        Delay_us(40);
        if (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == 1) {
            byte |= (1 << (7 - i));   // 高电平 > 40us 表示 bit=1
            while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == 1);
        }
    }
    return byte;
}

void DHT11_Init(void)
{
    DHT11_SetOutput();
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
}

uint8_t DHT11_Read(DHT11_Data_t *pData)
{
    uint8_t buf[5] = {0};
    
    // 1. 主机发送起始信号
    DHT11_SetOutput();
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    HAL_Delay(18);                      // 拉低至少 18ms
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    Delay_us(30);                       // 拉高 20-40us
    DHT11_SetInput();
    
    // 2. 等待传感器响应
    uint16_t timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == 1) {
        if (++timeout > 1000) {
            pData->error = 1;
            return 1;
        }
        Delay_us(1);
//				vTaskDelay();
    }
    
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == 0) {
        if (++timeout > 1000) {
            pData->error = 1;
            return 1;
        }
        Delay_us(1);
    }
    
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == 1) {
        if (++timeout > 1000) {
            pData->error = 1;
            return 1;
        }
        Delay_us(1);
    }
    
    // 3. 读取 5 个字节 (湿度整数+小数, 温度整数+小数, 校验和)
    for (uint8_t i = 0; i < 5; i++) {
        buf[i] = DHT11_ReadByte();
    }
    
    // 4. 校验
    if (buf[4] != (buf[0] + buf[1] + buf[2] + buf[3])) {
        pData->error = 1;
        return 1;
    }
    
    pData->humidity_int    = buf[0];
    pData->humidity_dec    = buf[1];
    pData->temperature_int = buf[2];
    pData->temperature_dec = buf[3];
    pData->checksum        = buf[4];
    pData->error           = 0;
    
    return 0;
}

