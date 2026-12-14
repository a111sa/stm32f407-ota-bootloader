/**
 * @file    Bootloader/Src/flash_hal.c
 * @brief   STM32F4 flash programming, IWDG and vector-table jump.
 *
 * Sector mapping: App starts at sector 4 (128 KiB sectors), backup at sector 8,
 * metadata occupies sector 11. Erase works on whole sectors; programming is
 * word-aligned. meta_record_t must fit in one 64-byte metadata record.
 *
 * @note    boot_jump_to_image() validates the stack pointer, disables interrupts,
 * stops SysTick and relocates SCB->VTOR before jumping.
 */

#include "flash_hal.h"
#include "stm32f4xx_hal.h"

#include "flash_layout.h"

#include <string.h>

typedef void (*p_function)(void);

#define META_MAGIC 0x4D455441u /* "META" */

typedef struct {
    uint32_t magic;
    boot_meta_t meta;
    uint32_t reserved[8];
} meta_record_t;

typedef char kp_assert_meta_size[(sizeof(meta_record_t) <= 64u) ? 1 : -1];


/** Erase the sectors covering [address, address+length).
 *  App uses sectors 4+, backup sectors 8+, metadata is sector 11.
 *  STM32F4 sector size is 128 KiB, so partial ranges erase whole sectors. */
int hw_flash_erase(uint32_t address, uint32_t length)
{
    FLASH_EraseInitTypeDef erase;
    uint32_t sector_error = 0;
    uint32_t sector;

    if (address < APP_START) {
        return -1;
    }
    if (address == META_START) {
        if (length > META_SIZE) {
            return -1;
        }
        sector = FLASH_SECTOR_11;
    } else if (address + length > META_START) {
        return -1;
    } else if (address < BAK_START) {
        sector = FLASH_SECTOR_4 + (address - APP_START) / (128u * 1024u);
    } else {
        sector = FLASH_SECTOR_8 + (address - BAK_START) / (128u * 1024u);
    }

    HAL_FLASH_Unlock();
    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Sector = sector;
    erase.NbSectors = (length + (128u * 1024u) - 1u) / (128u * 1024u);
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    int rc = HAL_FLASHEx_Erase(&erase, &sector_error) == HAL_OK ? 0 : -2;
    HAL_FLASH_Lock();
    return rc;
}


/** Program word-aligned data. length must be a multiple of 4 bytes. */
int hw_flash_program(uint32_t address, const uint8_t *data, size_t length)
{
    if (!data || (length % 4u) != 0u) {
        return -1;
    }
    HAL_FLASH_Unlock();
    for (size_t offset = 0; offset < length; offset += 4u) {
        uint32_t word;
        memcpy(&word, data + offset, sizeof(word));
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
                              address + (uint32_t)offset, word) != HAL_OK) {
            HAL_FLASH_Lock();
            return -2;
        }
    }
    HAL_FLASH_Lock();
    return 0;
}


/** Read the metadata record; -1 means blank/invalid and makes the
 *  bootloader stay resident for the first OTA transfer. */
int meta_load(boot_meta_t *meta)
{
    const meta_record_t *record = (const meta_record_t *)META_START;

    if (!meta || record->magic != META_MAGIC) {
        return -1;
    }
    *meta = record->meta;
    return 0;
}


/** Erase the metadata sector and write one record atomically enough for
 *  the boot decision to remain consistent across resets. */
int meta_save(const boot_meta_t *meta)
{
    meta_record_t record;

    if (!meta) {
        return -1;
    }
    memset(&record, 0, sizeof(record));
    record.magic = META_MAGIC;
    record.meta = *meta;
    if (hw_flash_erase(META_START, sizeof(record)) != 0) {
        return -2;
    }
    return hw_flash_program(META_START, (const uint8_t *)&record, sizeof(record));
}

static IWDG_HandleTypeDef g_iwdg;


/** Independent watchdog with a roughly 3 s timeout from the LSI clock.
 *  A trial image must refresh it or rollback will occur on the next boot. */
void hw_iwdg_init(void)
{
    g_iwdg.Instance = IWDG;
    g_iwdg.Init.Prescaler = IWDG_PRESCALER_64;
    g_iwdg.Init.Reload = 1500u; /* ~3 s with LSI; window mode disabled by default */
    HAL_IWDG_Init(&g_iwdg);
}

void hw_iwdg_refresh(void)
{
    HAL_IWDG_Refresh(&g_iwdg);
}


/** Validate the image MSP, disable interrupts, stop SysTick, relocate
 *  SCB->VTOR and jump. An invalid stack pointer returns to the bootloader. */
void boot_jump_to_image(uint32_t image_base)
{
    p_function jump;
    uint32_t msp = *(volatile uint32_t *)image_base;
    uint32_t reset = *(volatile uint32_t *)(image_base + 4u);

    if ((msp & 0x2FFE0000u) != 0x20000000u) {
        return; /* invalid stack pointer: stay in bootloader */
    }

    __disable_irq();
    SysTick->CTRL = 0;
    SCB->VTOR = image_base; /* vector table relocation */
    __set_MSP(msp);
    jump = (p_function)reset;
    jump();
}
