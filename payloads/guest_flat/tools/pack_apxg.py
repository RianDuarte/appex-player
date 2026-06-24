#!/usr/bin/env python3
"""
pack_apxg.py - Pack a flat binary into an APXP-container (.apxg)

Reads a flat binary payload, builds an APPEX_GUEST_PAYLOAD_HEADER (128 bytes)
with magic 'APXP', version 1, checksum32, SHA256, and writes the .apxg file.

Usage:
    python pack_apxg.py <input_bin> <output_apxg> [options]

Options:
    --entry-gpa HEX      Entry GPA (default: 0x0000)
    --load-gpa HEX       Load GPA (default: 0x0000)
    --stack-gpa HEX      Stack GPA (default: 0x6000)
    --handler-gpa HEX    Handler GPA (default: 0x0100)
    --gdt-gpa HEX        GDT GPA (default: 0x0700)
    --idt-gpa HEX        IDT GPA (default: 0x0800)
    --pagetables-gpa HEX Page tables GPA (default: 0x1000)
    --pf-test-gla HEX    #PF test GLA (default: 0x7000)
    --expected-magic HEX Expected magic (default: 0x1122AA55CC33DD44)
    --flags HEX          Flags (default: 0x00000000)
"""

import argparse
import hashlib
import os
import struct
import sys

APPEX_HEADER_MAGIC = 0x50585041  # 'APXP'
APPEX_HEADER_VERSION = 1
APPEX_HEADER_SIZE = 128
APPEX_MAX_PAYLOAD_SIZE = 4096

# Header flags (must match appexhyper.h)
APPEX_48T_HEADER_FLAG_SERIAL_UCMH = 0x00000001


def compute_checksum32(data: bytes) -> int:
    """Simple 32-bit sum of all payload bytes (same as driver Appex48tChecksum32)."""
    return sum(data) & 0xFFFFFFFF


def compute_sha256(data: bytes) -> bytes:
    """Compute SHA256 of payload data."""
    return hashlib.sha256(data).digest()


def build_header(
    payload_size: int,
    total_size: int,
    checksum32: int,
    sha256: bytes,
    entry_gpa: int = 0x0000,
    load_gpa: int = 0x0000,
    stack_gpa: int = 0x6000,
    handler_gpa: int = 0x0100,
    gdt_gpa: int = 0x0700,
    idt_gpa: int = 0x0800,
    pagetables_gpa: int = 0x1000,
    pf_test_gla: int = 0x7000,
    expected_magic: int = 0x1122AA55CC33DD44,
    flags: int = 0x00000000,
) -> bytes:
    """Build a 128-byte APPEX_GUEST_PAYLOAD_HEADER."""
    header = struct.pack(
        '<IHHII'
        'QQQQQQQQQ'
        'II',
        APPEX_HEADER_MAGIC,
        APPEX_HEADER_VERSION,
        APPEX_HEADER_SIZE,
        payload_size,
        total_size,
        entry_gpa,
        load_gpa,
        stack_gpa,
        handler_gpa,
        gdt_gpa,
        idt_gpa,
        pagetables_gpa,
        pf_test_gla,
        expected_magic,
        flags,
        checksum32,
    )
    assert len(header) == 96, f"Header prefix (before SHA256) size mismatch: {len(header)}"

    if len(sha256) != 32:
        raise ValueError(f"SHA256 must be 32 bytes, got {len(sha256)}")

    return header + sha256


def main():
    parser = argparse.ArgumentParser(
        description="Pack flat binary into APXP-container (.apxg)"
    )
    parser.add_argument("input_bin", help="Path to input .bin file")
    parser.add_argument("output_apxg", help="Path to output .apxg file")
    parser.add_argument("--entry-gpa", type=lambda x: int(x, 16), default=0x0000)
    parser.add_argument("--load-gpa", type=lambda x: int(x, 16), default=0x0000)
    parser.add_argument("--stack-gpa", type=lambda x: int(x, 16), default=0x6000)
    parser.add_argument("--handler-gpa", type=lambda x: int(x, 16), default=0x0100)
    parser.add_argument("--gdt-gpa", type=lambda x: int(x, 16), default=0x0700)
    parser.add_argument("--idt-gpa", type=lambda x: int(x, 16), default=0x0800)
    parser.add_argument("--pagetables-gpa", type=lambda x: int(x, 16), default=0x1000)
    parser.add_argument("--pf-test-gla", type=lambda x: int(x, 16), default=0x7000)
    parser.add_argument("--expected-magic", type=lambda x: int(x, 16), default=0x1122AA55CC33DD44)
    parser.add_argument("--flags", type=lambda x: int(x, 16), default=None)
    parser.add_argument("--expected-serial", type=str, default="UCMH",
                        help="Expected serial string (sets Flags bit for UCMH vs LCMH)")
    args = parser.parse_args()

    if not os.path.exists(args.input_bin):
        print(f"ERROR: Input file not found: {args.input_bin}", file=sys.stderr)
        sys.exit(1)

    with open(args.input_bin, "rb") as f:
        payload = f.read()

    payload_size = len(payload)
    if payload_size == 0:
        print("ERROR: Payload is empty", file=sys.stderr)
        sys.exit(1)
    if payload_size > APPEX_MAX_PAYLOAD_SIZE:
        print(f"ERROR: Payload too large: {payload_size} > {APPEX_MAX_PAYLOAD_SIZE}", file=sys.stderr)
        sys.exit(1)

    total_size = APPEX_HEADER_SIZE + payload_size
    checksum32 = compute_checksum32(payload)
    sha256 = compute_sha256(payload)

    # Determine flags based on expected serial
    if args.flags is not None:
        flags_value = args.flags
    elif args.expected_serial.upper() == "UCMH":
        flags_value = APPEX_48T_HEADER_FLAG_SERIAL_UCMH
    else:
        flags_value = 0  # LCMH default

    print(f"[pack_apxg] Expected serial: {args.expected_serial}")
    print(f"[pack_apxg] Header flags:   0x{flags_value:08X}")

    header = build_header(
        payload_size=payload_size,
        total_size=total_size,
        checksum32=checksum32,
        sha256=sha256,
        entry_gpa=args.entry_gpa,
        load_gpa=args.load_gpa,
        stack_gpa=args.stack_gpa,
        handler_gpa=args.handler_gpa,
        gdt_gpa=args.gdt_gpa,
        idt_gpa=args.idt_gpa,
        pagetables_gpa=args.pagetables_gpa,
        pf_test_gla=args.pf_test_gla,
        expected_magic=args.expected_magic,
        flags=flags_value,
    )

    with open(args.output_apxg, "wb") as f:
        f.write(header)
        f.write(payload)

    sha256_hex = sha256.hexdigest() if hasattr(sha256, 'hexdigest') else sha256.hex()

    print(f"[pack_apxg] Input:         {args.input_bin}")
    print(f"[pack_apxg] Output:        {args.output_apxg}")
    print(f"[pack_apxg] Payload size:  {payload_size} bytes")
    print(f"[pack_apxg] Total size:    {total_size} bytes")
    print(f"[pack_apxg] Checksum32:    {checksum32}")
    print(f"[pack_apxg] SHA256:        {sha256_hex.upper()}")
    print(f"[pack_apxg] Entry GPA:     0x{args.entry_gpa:04X}")
    print(f"[pack_apxg] Load GPA:      0x{args.load_gpa:04X}")
    print(f"[pack_apxg] Handler GPA:   0x{args.handler_gpa:04X}")


if __name__ == "__main__":
    main()
