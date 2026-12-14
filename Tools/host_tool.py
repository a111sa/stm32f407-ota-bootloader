#!/usr/bin/env python3
"""Host-side OTA sender: split a .fw image into MQTT/YModem packets.

Demonstrates the resume contract used by ota_transport.c:
packets are sent in order; dropped packets are reported so the device can
request retransmission starting at the first missing offset.
"""
import argparse
import struct
import zlib
from pathlib import Path

MAGIC = 0xA5A5F77F
HEADER_FMT = "<8I"
HEADER_SIZE = 32
PACKET_SIZE = 256


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("-f", "--firmware", required=True, help="packed .fw image")
    ap.add_argument("--drop", default="", help="comma-separated packet indexes to drop")
    ap.add_argument("--resume-from", type=int, default=0,
                    help="start from this packet index (resume scenario)")
    args = ap.parse_args()

    image = Path(args.firmware).read_bytes()
    if len(image) < HEADER_SIZE:
        raise SystemExit("image too short")
    magic, version, size, crc, timestamp, *_ = struct.unpack(
        HEADER_FMT, image[:HEADER_SIZE]
    )
    if magic != MAGIC:
        raise SystemExit("bad magic")
    payload = image[HEADER_SIZE:]
    if len(payload) != size or zlib.crc32(payload) & 0xFFFFFFFF != crc:
        raise SystemExit("image integrity check failed")

    dropped = {int(x) for x in args.drop.split(",") if x.strip()}
    packets = [payload[i:i + PACKET_SIZE] for i in range(0, len(payload), PACKET_SIZE)]

    print(f"version=0x{version:08X} size={size} crc=0x{crc:08X} packets={len(packets)}")
    print(f"{'seq':>4} {'offset':>8} {'len':>5} {'packet_crc':>12}  status")
    for seq, packet in enumerate(packets):
        status = "SKIP(dropped)" if seq in dropped else (
            "PENDING(resume)" if seq < args.resume_from else "SENT"
        )
        print(f"{seq:>4} {seq * PACKET_SIZE:>8} {len(packet):>5} "
              f"{zlib.crc32(packet) & 0xFFFFFFFF:>12X}  {status}")

    missing = [i for i in range(args.resume_from, len(packets)) if i in dropped]
    if missing:
        print(f"resume_request: first_missing_seq={missing[0]} "
              f"offset={missing[0] * PACKET_SIZE} count={len(missing)}")
    else:
        print("resume_request: none (all packets acknowledged)")


if __name__ == "__main__":
    main()
