/**
 * @file    Bootloader/Src/ota_transport.c
 * @brief   OTA packet handling with resume support.
 *
 * Each packet carries a sequence number. Out-of-order packets are rejected,
 * duplicates are acknowledged without rewriting flash, and resume_request()
 * returns the first missing sequence so the sender can retransmit only the
 * tail of the image.
 */

#include "ota_transport.h"

#include "crc32.h"

#include <string.h>


/** Start a transfer. Validates header, size and version; refuses a
 *  downgrade or duplicate. buffer must hold at least h->image_size bytes. */
int ota_begin(ota_session_t *s, uint8_t slot, const fw_header_t *h,
              uint32_t current_version, uint8_t *buffer, size_t buffer_cap)
{
    if (!s || !h || !buffer) {
        return -1;
    }
    if (fw_header_validate(h) != 0) {
        return -2;
    }
    if (current_version != 0 && !fw_version_is_newer(h->version, current_version)) {
        return -3; /* refuse downgrade / duplicate version */
    }
    if (slot > 1 || h->image_size > buffer_cap || h->image_size > FW_MAX_SIZE) {
        return -4;
    }

    memset(s, 0, sizeof(*s));
    s->target_slot = slot;
    s->version = h->version;
    s->total_size = h->image_size;
    s->expected_crc = h->crc32;
    s->buffer = buffer;
    s->buffer_cap = buffer_cap;
    return 0;
}

/* Strictly in-order with idempotent duplicates:
 *   seq < expected  -> already received; accept only if bytes match
 *   seq > expected  -> gap; caller must resend from ota_remaining()
 * This is the resume contract used after an MQTT disconnect. */
int ota_feed(ota_session_t *s, uint32_t seq, const uint8_t *data, size_t len)
{
    if (!s || !data || len == 0) {
        return -1;
    }

    uint32_t expected_seq = s->received / OTA_PKT_SIZE;
    if (seq < expected_seq) {
        size_t offset = (size_t)seq * OTA_PKT_SIZE;
        if (offset + len <= s->received &&
            memcmp(s->buffer + offset, data, len) == 0) {
            return 0; /* duplicate packet, ignored */
        }
        return -4; /* conflicting retransmission */
    }
    if (seq > expected_seq) {
        return -2; /* out of order, request resend */
    }

    size_t offset = (size_t)seq * OTA_PKT_SIZE;
    if (offset + len > s->total_size || offset + len > s->buffer_cap) {
        return -5; /* exceeds negotiated image size */
    }
    memcpy(s->buffer + offset, data, len);
    s->received += (uint32_t)len;
    return 0;
}


/** Accept the image only when all bytes arrived and the payload CRC-32
 *  matches the header. The caller then programs flash and marks the slot. */
int ota_finalize(ota_session_t *s)
{
    if (!s) {
        return -1;
    }
    if (s->received != s->total_size) {
        return -2; /* incomplete */
    }
    if (crc32_calc(s->buffer, s->total_size) != s->expected_crc) {
        return -3; /* integrity check failed */
    }
    return 0;
}


/** Bytes still missing. Combined with the packet size this yields the
 *  resume request sent after a transport reconnect. */
size_t ota_remaining(const ota_session_t *s)
{
    if (!s || s->received >= s->total_size) {
        return 0;
    }
    return (size_t)(s->total_size - s->received);
}
