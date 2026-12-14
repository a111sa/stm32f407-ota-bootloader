/**
 * @file    Bootloader/Inc/flash_layout.h
 * @brief   Three-partition flash layout for STM32F407VG (1 MiB).
 *
 * 32 KiB bootloader, 480 KiB App, 480 KiB backup, 32 KiB metadata.
 * Compile-time typedef assertions guard the boundaries. Port_FLASH_BASE / 
 * PORT_FLASH_END are prefixed to avoid collision with the ST device header.
 *
 * @note    If you change a partition size, update the linker IROM ranges in both
 * uvprojx files and the sector mapping in flash_hal.c.
 */

#ifndef FLASH_LAYOUT_H
#define FLASH_LAYOUT_H

#include <stdint.h>

/* STM32F407VG: 1 MiB internal flash, three-partition layout. */
#define PORT_FLASH_BASE 0x08000000u
#define BOOT_START      0x08000000u
#define BOOT_SIZE       (32u * 1024u)
#define APP_START       (BOOT_START + BOOT_SIZE)
#define APP_SIZE        (480u * 1024u)
#define BAK_START       (APP_START + APP_SIZE)
#define BAK_SIZE        (480u * 1024u)
#define META_START      (BAK_START + BAK_SIZE)
#define META_SIZE       (32u * 1024u)
#define PORT_FLASH_END  (PORT_FLASH_BASE + 1024u * 1024u)

typedef char kp_assert_app_start[(APP_START == 0x08008000u) ? 1 : -1];
typedef char kp_assert_bak_start[(BAK_START == 0x08080000u) ? 1 : -1];
typedef char kp_assert_meta_start[(META_START == 0x080F8000u) ? 1 : -1];
typedef char kp_assert_flash_end[(META_START + META_SIZE == PORT_FLASH_END) ? 1 : -1];

#endif /* FLASH_LAYOUT_H */
