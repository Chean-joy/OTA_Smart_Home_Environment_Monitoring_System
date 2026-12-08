#include "Com_Flash.h"


#include "string.h"
#include "Com_Debug.h"

static uint32_t GetSector(uint32_t Address)
{
    if (Address < ADDR_FLASH_SECTOR_1) return FLASH_SECTOR_0;
    else if (Address < ADDR_FLASH_SECTOR_2) return FLASH_SECTOR_1;
    else if (Address < ADDR_FLASH_SECTOR_3) return FLASH_SECTOR_2;
    else if (Address < ADDR_FLASH_SECTOR_4) return FLASH_SECTOR_3;
    else if (Address < ADDR_FLASH_SECTOR_5) return FLASH_SECTOR_4;
    else if (Address < ADDR_FLASH_SECTOR_6) return FLASH_SECTOR_5;
    else if (Address < ADDR_FLASH_SECTOR_7) return FLASH_SECTOR_6;
    else return FLASH_SECTOR_7;
}

bool FlashRead(uint32_t readAddr, uint8_t *pBuffer, uint32_t numToRead)
{
    if (pBuffer == NULL || numToRead == 0) return false;
    // 可选：检查地址是否在用户 Flash 范围（0x08000000 ~ 0x0807FFFF）
    for (uint32_t i = 0; i < numToRead; i++) {
        pBuffer[i] = *(volatile uint8_t *)(readAddr + i);
    }
    return true;
}

bool FlashWrite16bit(uint32_t writeAddr, uint16_t *pBuffer, uint32_t numToWrite)
{
    if (pBuffer == NULL || numToWrite == 0) return false;
    if (writeAddr & 0x3) return false;               // 必须 4 字节对齐

    HAL_FLASH_Unlock();
    bool ok = true;
    uint32_t i = 0;

    // 每两个半字拼成一个 32 位字
    for (; i + 1 < numToWrite; i += 2) {
        uint32_t word = (uint32_t)pBuffer[i] | ((uint32_t)pBuffer[i + 1] << 16);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, writeAddr + i * 2, word) != HAL_OK) {
            ok = false; break;
        }
    }

    // 剩余单个半字，高 16 位补 0xFFFF（擦除态）
    if (ok && i < numToWrite) {
        uint32_t word = (uint32_t)pBuffer[i] | 0xFFFF0000;
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, writeAddr + i * 2, word) != HAL_OK) {
            ok = false;
        }
    }

    HAL_FLASH_Lock();
    return ok;
}

bool FlashWrite8bit(uint32_t writeAddr, uint8_t *pBuffer, uint32_t numToWrite)
{
    if (pBuffer == NULL || numToWrite == 0) return false;
    if (writeAddr & 0x3) return false;               // 必须 4 字节对齐

    HAL_FLASH_Unlock();
    bool ok = true;
    uint32_t i = 0;

    for (; i + 3 < numToWrite; i += 4) {
        uint32_t word = (uint32_t)pBuffer[i]
                      | ((uint32_t)pBuffer[i + 1] << 8)
                      | ((uint32_t)pBuffer[i + 2] << 16)
                      | ((uint32_t)pBuffer[i + 3] << 24);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, writeAddr + i, word) != HAL_OK) {
            ok = false; break;
        }
    }

    // 处理剩余 1~3 个字节
    if (ok && i < numToWrite) {
        uint32_t word = 0xFFFFFFFF;
        uint8_t *p = (uint8_t *)&word;
        for (uint32_t j = 0; i + j < numToWrite; j++) {
            p[j] = pBuffer[i + j];
        }
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, writeAddr + i, word) != HAL_OK) {
            ok = false;
        }
    }

    HAL_FLASH_Lock();
    return ok;
}


bool FlashErase(uint32_t eraseAddr, uint32_t numToErase)
{
    if (numToErase == 0) return false;

    uint32_t startSector = GetSector(eraseAddr);
    uint32_t endSector   = GetSector(eraseAddr + numToErase - 1);

    FLASH_EraseInitTypeDef EraseInitStruct = {0};
    EraseInitStruct.TypeErase    = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3 ;   // 2.7V ~ 3.6Vup
    EraseInitStruct.Sector       = startSector;
    EraseInitStruct.NbSectors    = (endSector - startSector) + 1;

    uint32_t SectorError = 0;
    HAL_FLASH_Unlock();
		
		__HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
		
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError);
    HAL_FLASH_Lock();

    if (status != HAL_OK) {
        // 在此处记录 SectorError，便于调试
        DEBUG_Print("Erase failed at sector: %lu\r\n", SectorError);
        return false;
    }

    return true;
}

#define TEST_BASE_ADDR   0x08060000UL   // Sector 7

void FlashDrvTestStr(void)
{
    #define TEST_STR_ADDR  TEST_BASE_ADDR          // 用户区靠后位置，避开代码
    char txBuf[] = "Hello STM32VET6 Flash!";
    char rxBuf[64] = {0};
    uint32_t len = sizeof(txBuf);

    printf("--- FlashDrvTestStr ---\r\n");

    if (FlashErase(TEST_STR_ADDR, len) != HAL_OK) {
        printf("Erase failed!\r\n"); return;
    }
    if (FlashWrite8bit(TEST_STR_ADDR, (uint8_t *)txBuf, len)!= true) {
        printf("Write failed!\r\n"); return;
    }
    if (FlashRead(TEST_STR_ADDR, (uint8_t *)rxBuf, len)!= true) {
        printf("Read failed!\r\n"); return;
    }

    printf("Write: %s\r\n", txBuf);
    printf("Read : %s\r\n", rxBuf);
    printf("Result: %s\r\n", (memcmp(txBuf, rxBuf, len) == 0) ? "PASS" : "FAIL");
}

void FlashDrvTest(void)
{
    #define TEST_ARRAY_ADDR  TEST_BASE_ADDR
    uint8_t txArr[] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77};   // 7 字节，奇数测试
    uint8_t rxArr[sizeof(txArr)] = {0};

    printf("--- FlashDrvTest ---\r\n");

    if (FlashErase(TEST_ARRAY_ADDR, sizeof(txArr))!= HAL_OK) {
        printf("Erase failed!\r\n"); return;
    }
    if (FlashWrite8bit(TEST_ARRAY_ADDR, txArr, sizeof(txArr))!= true) {
        printf("Write failed!\r\n"); return;
    }
    if (FlashRead(TEST_ARRAY_ADDR, rxArr, sizeof(rxArr))!= true) {
        printf("Read failed!\r\n"); return;
    }

    printf("TX: ");
    for (uint32_t i = 0; i < sizeof(txArr); i++) printf("%02X ", txArr[i]);
    printf("\r\nRX: ");
    for (uint32_t i = 0; i < sizeof(rxArr); i++) printf("%02X ", rxArr[i]);
    printf("\r\nResult: %s\r\n", (memcmp(txArr, rxArr, sizeof(txArr)) == 0) ? "PASS" : "FAIL");
}

void FlashDrvTestModity(void)
{
    #define MODIFY_BASE_ADDR  TEST_BASE_ADDR
    #define PAGE_SIZE         2048U

    static uint8_t pageBuf[PAGE_SIZE];              // 建议静态或全局，避免栈溢出
    uint32_t modifyOffset = 100;                     // 要修改的字节在页内的偏移
    uint8_t  newValue     = 0xA5;

    printf("--- FlashDrvTestModity ---\r\n");

    // 1. 先构造初始数据并写入
    for (uint32_t i = 0; i < PAGE_SIZE; i++) pageBuf[i] = (uint8_t)i;
    if ((FlashErase(MODIFY_BASE_ADDR, PAGE_SIZE)!=HAL_OK) ||
        (FlashWrite8bit(MODIFY_BASE_ADDR, pageBuf, PAGE_SIZE)!= HAL_OK)) {
        printf("Initial write failed!\r\n"); return;
    }

    // 2. 读回整页到 RAM
    if (FlashRead(MODIFY_BASE_ADDR, pageBuf, PAGE_SIZE)!= HAL_OK) {
        printf("Read page failed!\r\n"); return;
    }

    // 3. 在 RAM 中修改
    uint8_t oldValue = pageBuf[modifyOffset];
    pageBuf[modifyOffset] = newValue;

    // 4. 擦除该页，再把修改后的整页写回
    if ((FlashErase(MODIFY_BASE_ADDR, PAGE_SIZE)!= HAL_OK) ||
        (FlashWrite8bit(MODIFY_BASE_ADDR, pageBuf, PAGE_SIZE)!= HAL_OK)) {
        printf("Rewrite failed!\r\n"); return;
    }

    // 5. 验证
    uint8_t verify;
    FlashRead(MODIFY_BASE_ADDR + modifyOffset, &verify, 1);

    printf("Offset %lu: old=0x%02X, new=0x%02X, readback=0x%02X\r\n",
           modifyOffset, oldValue, newValue, verify);
    printf("Result: %s\r\n", (verify == newValue) ? "PASS" : "FAIL");
}
