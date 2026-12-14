/**
 * @file    Bootloader/Src/bootloader_main.c
 * @brief   Bootloader entry point and OTA wiring point.
 *
 * Loads metadata, applies the boot policy, starts the IWDG when required and
 * jumps to the selected slot. The physical MQTT/YModem receiver is an
 * integration point: connect it to ota_begin/ota_feed/ota_finalize.
 *
 * @note    Keep the IWDG refresh inside the normal application loop; otherwise a
 * healthy image will be rolled back.
 */

#include "bsp.h"
#include "main.h"

#include "boot_decision.h"
#include "flash_hal.h"
#include "flash_layout.h"
#include "firmware.h"

#include <string.h>

/* Bootloader: validate the active image, roll back if required, otherwise
 * stay resident and wait for a new OTA image over the transport layer. */
int main(void)
{
    boot_meta_t meta;
    boot_action_t action;

    BSP_Init();

    if (meta_load(&meta) != 0) {
        memset(&meta, 0, sizeof(meta));
        meta.app_state = FW_STATE_INVALID;
        meta.backup_state = FW_STATE_INVALID;
    }

    action = boot_decide_with_watchdog(&meta, 0);

    if (action == BOOT_GO_APP && meta.app_state == FW_STATE_VALID) {
        boot_jump_to_image(APP_START);
    } else if (action == BOOT_GO_BACKUP) {
        uint32_t elapsed = (uint32_t)boot_rollback(&meta);
        (void)elapsed; /* modeled < 3 s; measured value needs board timing */
        meta_save(&meta);
        boot_jump_to_image(APP_START);
    }

    /* Stay in bootloader: wait for UART/MQTT firmware packets.
     * Feed them into ota_begin()/ota_feed()/ota_finalize() from
     * Bootloader/Src/ota_transport.c, then program into BAK_START. */
    hw_iwdg_init();

    for (;;) {
        hw_iwdg_refresh();
        HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
        HAL_Delay(200);
    }
}
