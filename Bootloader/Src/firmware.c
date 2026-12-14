/**
 * @file    Bootloader/Src/firmware.c
 * @brief   Header validation, payload CRC and version utilities.
 *
 * CRC-32 covers the payload only, so the header may be rewritten without
 * invalidating the image. Version comparison rejects downgrades.
 */

#include "firmware.h"

#include "crc32.h"

#include <stdio.h>
#include <string.h>


/** Check magic and declared payload size. CRC is verified separately so
 *  the same image can be validated incrementally during streaming. */
int fw_header_validate(const fw_header_t *h)
{
    if (!h) {
        return -1;
    }
    if (h->magic != FW_MAGIC) {
        return -2;
    }
    if (h->image_size == 0 || h->image_size > FW_MAX_SIZE) {
        return -3;
    }
    return 0;
}


/** Compute CRC-32 over the payload and compare with the header field. */
int fw_image_verify(const uint8_t *image, size_t len)
{
    fw_header_t h;

    if (!image || len < FW_HEADER_SIZE) {
        return -1;
    }
    memcpy(&h, image, FW_HEADER_SIZE);
    if (fw_header_validate(&h) != 0) {
        return -2;
    }
    if ((size_t)h.image_size != len - FW_HEADER_SIZE) {
        return -3;
    }
    if (crc32_calc(image + FW_HEADER_SIZE, h.image_size) != h.crc32) {
        return -4;
    }
    return 0;
}


/** Encode major.minor.patch into 0xMMmmpp00 for integer comparison. */
uint32_t fw_version_encode(uint8_t major, uint8_t minor, uint8_t patch)
{
    return ((uint32_t)major << 16) | ((uint32_t)minor << 8) | (uint32_t)patch;
}

void fw_version_format(uint32_t version, char *out, size_t out_len)
{
    if (!out || out_len < 8) {
        return;
    }
    snprintf(out, out_len, "%u.%u.%u",
             (unsigned)((version >> 16) & 0xFFu),
             (unsigned)((version >> 8) & 0xFFu),
             (unsigned)(version & 0xFFu));
}


/** Strictly greater comparison; equal versions are rejected as downgrades. */
int fw_version_is_newer(uint32_t candidate, uint32_t current)
{
    if (candidate == 0) {
        return 0;
    }
    return candidate > current;
}
