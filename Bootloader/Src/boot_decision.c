/**
 * @file    Bootloader/Src/boot_decision.c
 * @brief   Boot policy implementation.
 *
 * Priority: valid App boots; a trial App is confirmed when the watchdog was
 * fed; a watchdog timeout during trial or an invalid App with a valid backup
 * triggers rollback. If neither slot is valid, the bootloader stays resident.
 */

#include "boot_decision.h"

#include <string.h>

/* Boot policy:
 *  - confirmed valid App  -> jump to App
 *  - App booting but watchdog expired -> roll back to backup
 *  - App invalid and backup valid    -> jump to backup
 *  - neither valid -> stay in bootloader for a new OTA session */
boot_action_t boot_decide(const boot_meta_t *meta)
{
    if (!meta) {
        return BOOT_STAY;
    }
    if (meta->app_state == FW_STATE_VALID) {
        return BOOT_GO_APP;
    }
    if (meta->backup_state == FW_STATE_VALID) {
        return BOOT_GO_BACKUP;
    }
    return BOOT_STAY;
}


/** Extends boot_decide() with trial-image semantics: a TESTING app keeps
 *  running while the watchdog is fed; a timeout falls back to the backup. */
boot_action_t boot_decide_with_watchdog(const boot_meta_t *meta, int iwdg_expired)
{
    if (!meta) {
        return BOOT_STAY;
    }
    if (meta->app_state == FW_STATE_TESTING) {
        /* Firmware is on trial: keep running it while the watchdog is fed,
         * otherwise fall back to the known-good backup image. */
        if (iwdg_expired && meta->backup_state == FW_STATE_VALID) {
            return BOOT_GO_BACKUP;
        }
        return BOOT_GO_APP;
    }
    return boot_decide(meta);
}


/** Mark a rollback: the restored app stays on trial until confirmed, the
 *  backup remains valid, and rollback_count is incremented for diagnostics.
 *  The actual flash copy is performed by the caller. */
int boot_rollback(boot_meta_t *meta)
{
    if (!meta || meta->backup_state != FW_STATE_VALID) {
        return -1;
    }
    /* Restore the golden backup image into the app slot. The restored app
     * remains on trial until boot_confirm_app() is called; backup stays valid. */
    meta->app_state = FW_STATE_TESTING;
    meta->backup_state = FW_STATE_VALID;
    ++meta->rollback_count;
    return BOOT_ROLLBACK_EST_MS;
}


/** Promote a successfully trialled image to VALID for both slots. */
int boot_confirm_app(boot_meta_t *meta)
{
    if (!meta || meta->app_state != FW_STATE_TESTING) {
        return -1;
    }
    meta->app_state = FW_STATE_VALID;
    meta->backup_state = FW_STATE_VALID;
    return 0;
}


/** Set the App slot to TESTING after a new image is installed, before the
 *  first boot. This is what enables automatic rollback on watchdog timeout. */
int boot_mark_testing(boot_meta_t *meta)
{
    if (!meta) {
        return -1;
    }
    meta->app_state = FW_STATE_TESTING;
    return 0;
}
