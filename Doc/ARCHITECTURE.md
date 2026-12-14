# Architecture

```
Flash map
  0x08000000  Bootloader (32 KiB)   - validate, decide, jump, OTA receive
  0x08008000  App      (480 KiB)    - application image (SCB->VTOR relocated)
  0x08080000  Backup   (480 KiB)    - golden image
  0x080F8000  Metadata (32 KiB)     - slot state, versions, rollback counter

Boot sequence
  reset -> meta_load() -> boot_decide_with_watchdog()
        -> BOOT_GO_APP    : boot_jump_to_image(APP_START)
        -> BOOT_GO_BACKUP : boot_rollback() + meta_save() + jump
        -> BOOT_STAY      : OTA receive loop
```

## Layering

| Layer | Directory | Notes |
| --- | --- | --- |
| MCU setup | `Core/` | shared by both projects |
| Boot policy | `Bootloader/` | `boot_decision.c`, `firmware.c`, `ota_transport.c` |
| Flash/IWDG | `Bootloader/Src/flash_hal.c` | also linked by the app for IWDG refresh |
| App entry | `App/` | example firmware image |
| Utilities | `Common/` | `crc32.c`, `ringbuf.c` |

The host test tree under `../../projects/ota-bootloader/` verifies the same
logic with a POSIX build. Keep `boot_decision.c`, `firmware.c` and
`ota_transport.c` in sync across both trees; they are copied, not symlinked,
to keep each Keil project self-contained.
