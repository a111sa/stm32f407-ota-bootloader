/**
 * @file    Bootloader/Inc/boot_decision.h
 * @brief   Boot-slot decision and rollback API.
 *
 * The metadata page records the state of the App and backup slots. The
 * decision function selects the slot to boot; rollback restores the golden
 * image into the App slot when a trial image fails.
 */

#ifndef BOOT_DECISION_H
#define BOOT_DECISION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FW_STATE_VALID   0xA5A5A5A5u
#define FW_STATE_TESTING 0x5A5A5A5Au
#define FW_STATE_INVALID 0x00000000u

#define BOOT_ROLLBACK_EST_MS 1200u /* modeled copy time for 480 KiB */

typedef enum {
    BOOT_GO_APP = 0,
    BOOT_GO_BACKUP,
    BOOT_STAY
} boot_action_t;

typedef struct {
    uint32_t app_state;
    uint32_t backup_state;
    uint32_t app_version;
    uint32_t backup_version;
    uint32_t rollback_count;
} boot_meta_t;

boot_action_t boot_decide(const boot_meta_t *meta);
boot_action_t boot_decide_with_watchdog(const boot_meta_t *meta, int iwdg_expired);
int           boot_rollback(boot_meta_t *meta);
int           boot_confirm_app(boot_meta_t *meta);
int           boot_mark_testing(boot_meta_t *meta);

#ifdef __cplusplus
}
#endif

#endif /* BOOT_DECISION_H */
