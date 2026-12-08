#include "Com_Flash.h"

/* 通用：清除所有相关标志，避免上一次操作残留影响本次 */
static void Flash_ClearAllFlags(void)
{
    FLASH_ClearFlag(FLASH_FLAG_EOP    |
                    FLASH_FLAG_OPERR  |
                    FLASH_FLAG_WRPERR |
                    FLASH_FLAG_PGAERR |
                    FLASH_FLAG_PGPERR |
                    FLASH_FLAG_PGSERR);
}

static uint32_t GetSector(uint32_t Address)
{
    if      (Address < ADDR_FLASH_SECTOR_1) return FLASH_Sector_0;
    else if (Address < ADDR_FLASH_SECTOR_2) return FLASH_Sector_1;
    else if (Address < ADDR_FLASH_SECTOR_3) return FLASH_Sector_2;
    else if (Address < ADDR_FLASH_SECTOR_4) return FLASH_Sector_3;
    else if (Address < ADDR_FLASH_SECTOR_5) return FLASH_Sector_4;
    else if (Address < ADDR_FLASH_SECTOR_6) return FLASH_Sector_5;
    else if (Address < ADDR_FLASH_SECTOR_7) return FLASH_Sector_6;
    else                                    return FLASH_Sector_7;
}

/*--------------------------------------------- 读 ---------------------------------------------*/
bool FlashRead(uint32_t readAddr, uint8_t *pBuffer, uint32_t numToRead)
{
    if (pBuffer == NULL || numToRead == 0) return false;

    for (uint32_t i = 0; i < numToRead; i++) {
        pBuffer[i] = *(volatile uint8_t *)(readAddr + i);
    }
    return true;
}

/*--------------------------------------- 16bit 写（按 Word 打包） -------------------------------*/
bool FlashWrite16bit(uint32_t writeAddr, uint16_t *pBuffer, uint32_t numToWrite)
{
    if (pBuffer == NULL || numToWrite == 0) return false;
    if (writeAddr & 0x3) return false;                 // Word 写必须 4 字节对齐

    FLASH_Unlock();
    Flash_ClearAllFlags();

    bool ok = true;
    uint32_t i = 0;

    for (; i + 1 < numToWrite; i += 2) {
        uint32_t word = (uint32_t)pBuffer[i] | ((uint32_t)pBuffer[i + 1] << 16);
        if (FLASH_ProgramWord(writeAddr + i * 2, word) != FLASH_COMPLETE) {
            ok = false; break;
        }
    }

    /* 剩余单个半字，高位补擦除态 0xFFFF */
    if (ok && i < numToWrite) {
        uint32_t word = (uint32_t)pBuffer[i] | 0xFFFF0000U;
        if (FLASH_ProgramWord(writeAddr + i * 2, word) != FLASH_COMPLETE) {
            ok = false;
        }
    }

    FLASH_Lock();
    return ok;
}

/*---------------------------------------- 8bit 写（按 Word 打包） ------------------------------*/
bool FlashWrite8bit(uint32_t writeAddr, uint8_t *pBuffer, uint32_t numToWrite)
{
    if (pBuffer == NULL || numToWrite == 0) return false;
    if (writeAddr & 0x3) return false;

    FLASH_Unlock();
    Flash_ClearAllFlags();

    bool ok = true;
    uint32_t i = 0;

    for (; i + 3 < numToWrite; i += 4) {
        uint32_t word = (uint32_t)pBuffer[i]
                      | ((uint32_t)pBuffer[i + 1] << 8)
                      | ((uint32_t)pBuffer[i + 2] << 16)
                      | ((uint32_t)pBuffer[i + 3] << 24);
        if (FLASH_ProgramWord(writeAddr + i, word) != FLASH_COMPLETE) {
            ok = false; break;
        }
    }

    /* 剩余 1~3 字节，高位补擦除态 0xFF */
    if (ok && i < numToWrite) {
        uint32_t word = 0xFFFFFFFFU;
        uint8_t *p = (uint8_t *)&word;
        for (uint32_t j = 0; i + j < numToWrite; j++) {
            p[j] = pBuffer[i + j];
        }
        if (FLASH_ProgramWord(writeAddr + i, word) != FLASH_COMPLETE) {
            ok = false;
        }
    }

    FLASH_Lock();
    return ok;
}

/*---------------------------------------------- 擦除 ------------------------------------------*/
/* SPL 的 FLASH_EraseSector 一次只能擦一个扇区，需要手动循环 */
bool FlashErase(uint32_t eraseAddr, uint32_t numToErase)
{
    if (numToErase == 0) return false;

    uint32_t startSector = GetSector(eraseAddr);
    uint32_t endSector   = GetSector(eraseAddr + numToErase - 1);

    FLASH_Unlock();
    Flash_ClearAllFlags();

    bool ok = true;
    for (uint32_t sector = startSector; sector <= endSector; sector++) {
        if (FLASH_EraseSector(sector, VoltageRange_3) != FLASH_COMPLETE) {
            ok = false; break;
        }
    }

    FLASH_Lock();
    return ok;
}

/*------------------------------------------ 测试函数 ------------------------------------------*/
#define TEST_BASE_ADDR   0x08060000UL   // Sector 7

void FlashDrvTestStr(void)
{
    #define TEST_STR_ADDR  TEST_BASE_ADDR
    char txBuf[] = "Hello STM32VET6 Flash!";
    char rxBuf[64] = {0};
    uint32_t len = sizeof(txBuf);

    printf("--- FlashDrvTestStr ---\r\n");

    if (FlashErase(TEST_STR_ADDR, len) != true) {
        printf("Erase failed!\r\n"); return;
    }
    if (FlashWrite8bit(TEST_STR_ADDR, (uint8_t *)txBuf, len) != true) {
        printf("Write failed!\r\n"); return;
    }
    if (FlashRead(TEST_STR_ADDR, (uint8_t *)rxBuf, len) != true) {
        printf("Read failed!\r\n"); return;
    }

    printf("Write: %s\r\n", txBuf);
    printf("Read : %s\r\n", rxBuf);
    printf("Result: %s\r\n", (memcmp(txBuf, rxBuf, len) == 0) ? "PASS" : "FAIL");
}

void FlashDrvTest(void)
{
    #define TEST_ARRAY_ADDR  TEST_BASE_ADDR
    uint8_t txArr[] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77};
    uint8_t rxArr[sizeof(txArr)] = {0};

    printf("--- FlashDrvTest ---\r\n");

    if (FlashErase(TEST_ARRAY_ADDR, sizeof(txArr)) != true) {
        printf("Erase failed!\r\n"); return;
    }
    if (FlashWrite8bit(TEST_ARRAY_ADDR, txArr, sizeof(txArr)) != true) {
        printf("Write failed!\r\n"); return;
    }
    if (FlashRead(TEST_ARRAY_ADDR, rxArr, sizeof(rxArr)) != true) {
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

    static uint8_t pageBuf[PAGE_SIZE];
    uint32_t modifyOffset = 100;
    uint8_t  newValue     = 0xA5;

    printf("--- FlashDrvTestModity ---\r\n");

    for (uint32_t i = 0; i < PAGE_SIZE; i++) pageBuf[i] = (uint8_t)i;
    if ((FlashErase(MODIFY_BASE_ADDR, PAGE_SIZE) != true) ||
        (FlashWrite8bit(MODIFY_BASE_ADDR, pageBuf, PAGE_SIZE) != true)) {
        printf("Initial write failed!\r\n"); return;
    }

    if (FlashRead(MODIFY_BASE_ADDR, pageBuf, PAGE_SIZE) != true) {
        printf("Read page failed!\r\n"); return;
    }

    uint8_t oldValue = pageBuf[modifyOffset];
    pageBuf[modifyOffset] = newValue;

    if ((FlashErase(MODIFY_BASE_ADDR, PAGE_SIZE) != true) ||
        (FlashWrite8bit(MODIFY_BASE_ADDR, pageBuf, PAGE_SIZE) != true)) {
        printf("Rewrite failed!\r\n"); return;
    }

    uint8_t verify;
    FlashRead(MODIFY_BASE_ADDR + modifyOffset, &verify, 1);

    printf("Offset %lu: old=0x%02X, new=0x%02X, readback=0x%02X\r\n",
           modifyOffset, oldValue, newValue, verify);
    printf("Result: %s\r\n", (verify == newValue) ? "PASS" : "FAIL");
}