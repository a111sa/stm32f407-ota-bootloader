/**
 * @file    Bootloader/Inc/firmware.h
 * @brief   Firmware container format and version helpers.
 *
 * A 32-byte header carries magic, encoded version, image size, CRC-32 of the
 * payload and a build timestamp. Versions are encoded as 0xMMmmpp00.
 */

#ifndef FIRMWARE_H
#define FIRMWARE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FW_MAGIC       0xA5A5F77Fu
#define FW_HEADER_SIZE 32u
#define FW_MAX_SIZE    (480u * 1024u)

typedef struct {
    uint32_t magic;
    uint32_t version;    /* 0x00010200 = v1.2.0 */
    uint32_t image_size; /* payload bytes, excluding header */
    uint32_t crc32;      /* CRC-32 over payload only */
    uint32_t build_ts;
    uint32_t reserved[3];
} fw_header_t;

typedef char kp_assert_fw_header[(sizeof(fw_header_t) == FW_HEADER_SIZE) ? 1 : -1];

int      fw_header_validate(const fw_header_t *h);
int      fw_image_verify(const uint8_t *image, size_t len);
uint32_t fw_version_encode(uint8_t major, uint8_t minor, uint8_t patch);
void     fw_version_format(uint32_t version, char *out, size_t out_len);
int      fw_version_is_newer(uint32_t candidate, uint32_t current);

#ifdef __cplusplus
}
#endif

#endif /* FIRMWARE_H */
