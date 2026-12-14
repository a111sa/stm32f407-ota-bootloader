#!/usr/bin/env python3
"""Build a CRC32-protected .fw image from a raw firmware binary.

Header (32 bytes, little endian):
    magic | version | image_size | crc32 | build_ts | reserved[3]
"""
import argparse
import struct
import zlib
from pathlib import Path

MAGIC = 0xA5A5F77F
HEADER_FMT = "<8I"
HEADER_SIZE = 32


def encode_version(text: str) -> int:
    parts = [int(p) for p in text.split(".")]
    if len(parts) != 3 or any(p < 0 or p > 255 for p in parts):
        raise ValueError("version must be MAJOR.MINOR.PATCH with 0-255 parts")
    return (parts[0] << 16) | (parts[1] << 8) | parts[2]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("-i", "--input", required=True, help="raw firmware .bin")
    ap.add_argument("-o", "--output", required=True, help="packed .fw output")
    ap.add_argument("-v", "--version", default="1.0.0")
    ap.add_argument("-t", "--timestamp", type=int, default=0)
    args = ap.parse_args()

    payload = Path(args.input).read_bytes()
    version = encode_version(args.version)
    crc = zlib.crc32(payload) & 0xFFFFFFFF
    header = struct.pack(
        HEADER_FMT, MAGIC, version, len(payload), crc, args.timestamp, 0, 0, 0
    )
    assert len(header) == HEADER_SIZE
    Path(args.output).write_bytes(header + payload)

    print(f"input      : {args.input}")
    print(f"output     : {args.output}")
    print(f"version    : {args.version} (0x{version:08X})")
    print(f"image_size : {len(payload)} bytes")
    print(f"crc32      : 0x{crc:08X}")
    print(f"total      : {len(header) + len(payload)} bytes")


if __name__ == "__main__":
    main()
