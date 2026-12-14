/**
 * @file    Bootloader/Inc/ota_transport.h
 * @brief   Packetised OTA transfer state machine.
 *
 * 256-byte packets, strict ordering, idempotent duplicates, resume from the
 * first missing sequence number and downgrade rejection.
 */

#ifndef OTA_TRANSPORT_H
#define OTA_TRANSPORT_H

#include "firmware.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OTA_PKT_SIZE 256u

typedef struct {
    uint8_t target_slot; /* 0 = app partition, 1 = backup partition */
    uint32_t version;
    uint32_t total_size;
    uint32_t expected_crc;
    uint32_t received;
    uint8_t *buffer;
    size_t buffer_cap;
} ota_session_t;

int    ota_begin(ota_session_t *s, uint8_t slot, const fw_header_t *h,
                 uint32_t current_version, uint8_t *buffer, size_t buffer_cap);
int    ota_feed(ota_session_t *s, uint32_t seq, const uint8_t *data, size_t len);
int    ota_finalize(ota_session_t *s);
size_t ota_remaining(const ota_session_t *s);

#ifdef __cplusplus
}
#endif

#endif /* OTA_TRANSPORT_H */
