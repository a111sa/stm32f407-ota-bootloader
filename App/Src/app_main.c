/**
 * @file    App/Src/app_main.c
 * @brief   Example application linked at 0x08008000.
 *
 * Feeds the independent watchdog to confirm a trial image, then exposes the
 * OTA entry point. Replace the placeholder loop with product firmware.
 *
 * @note    The linker IROM start (0x08008000) must match APP_START in flash_layout.h.
 */

#include "bsp.h"
#include "main.h"

#include "flash_hal.h"

/* Example application image for the A/B OTA scheme.
 * Linked at 0x08008000; the bootloader relocates VTOR before jumping here. */
int main(void)
{
    BSP_Init();
    hw_iwdg_init();

    for (;;) {
        hw_iwdg_refresh();
        HAL_GPIO_TogglePin(LED_GPIO_PORT, LED_GPIO_PIN);
        HAL_Delay(500);
    }
}
