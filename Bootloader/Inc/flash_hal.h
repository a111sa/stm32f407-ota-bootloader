/**
 * @file    Bootloader/Inc/flash_hal.h
 * @brief   Hardware abstraction for flash, IWDG and image jump.
 *
 * Kept separate from portable OTA logic so the host tests can substitute a
 * memory-backed implementation.
 */

#ifndef FLASH_HAL_H
#define FLASH_HAL_H

#include "boot_decision.h"

#include <stddef.h>
#include <stdint.h>

int  hw_flash_erase(uint32_t address, uint32_t length);
int  hw_flash_program(uint32_t address, const uint8_t *data, size_t length);
void hw_iwdg_init(void);
void hw_iwdg_refresh(void);
void boot_jump_to_image(uint32_t image_base);
int  meta_load(boot_meta_t *meta);
int  meta_save(const boot_meta_t *meta);

#endif /* FLASH_HAL_H */
