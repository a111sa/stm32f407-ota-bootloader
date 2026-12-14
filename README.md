# Bootloader and OTA - Keil MDK projects

Two Keil uVision5 projects for the STM32F407VG A/B firmware upgrade scheme:
a bootloader resident at `0x08000000` and an application image linked at
`0x08008000`.

## Directory layout

```
ota-bootloader/
├── MDK-ARM/
│   ├── bootloader.uvprojx    bootloader target (IROM 0x08000000, 32 KiB)
│   └── app.uvprojx           application target (IROM 0x08008000, 480 KiB)
├── Core/                     clock, UART, GPIO, interrupts, MSP callbacks
├── Bootloader/               boot decision, image format, OTA session, flash HAL
├── App/                      example application entry point
├── Common/                   CRC32 and ring buffer
├── ThirdParty/               vendored CMSIS/HAL headers
├── Doc/                      architecture notes
└── README.md
```

## Prerequisites

Keil MDK 5 with ARMCC 5.06 and the `STM32F4xx_DFP` Pack installed via Pack
Installer. HAL/CMSIS sources come from the Pack; headers are vendored under
`ThirdParty/ST/`. This project does **not** need FreeRTOS. This repository is
self-contained: clone it and open either `.uvprojx` to build.

## Build and flash order

1. Open `MDK-ARM/bootloader.uvprojx`, build, flash to `0x08000000`.
2. Open `MDK-ARM/app.uvprojx`, build, flash to `0x08008000`.
3. The metadata page at `0x080F8000` stores slot state and the rollback
   counter. A blank page makes `meta_load()` fail and the bootloader stays
   resident, which is the intended first-run behaviour.
4. Prepare an image with `Tools/pack_firmware.py` (and inspect packets with
   `Tools/host_tool.py`) and feed its 256-byte packets to the UART transport.
   The physical MQTT/YModem receiver is intentionally left as an integration point in
   `bootloader_main.c`; wire it to `ota_begin()` / `ota_feed()` /
   `ota_finalize()` from `Bootloader/Src/ota_transport.c`.

## Boot policy in firmware

- Valid App: jump to `0x08008000` after setting `SCB->VTOR` and MSP.
- App on trial with a fed watchdog: keep running.
- Watchdog expired on a trial image, or App invalid with valid backup:
  `boot_rollback()` restores the golden image into the App slot, persists
  metadata and jumps.
- Neither valid: remain in bootloader for a new OTA transfer.

## Verification boundary

Both Keil targets were compiled with ARMCC 5.06 update 6 and
`STM32F4xx_DFP` 2.15.0: **0 Error(s), 0 Warning(s)**. `bootloader.hex` is
12402 bytes of code (within the 32 KiB slot); `app.hex` starts at
`0x08008000` and is 16054 bytes of code. Host logic tests also pass (9 cases /
49 assertions / 0 failures), covering CRC32, resume, downgrade rejection and
rollback transitions. No board was attached, so flash sector mapping and IWDG
timeout still need an on-target check.
