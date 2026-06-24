#!/usr/bin/env python3
"""
pack_apxp_sectioned.py - Pack sectioned binaries into APXP v3 container (.apxv)

Usage:
    python pack_apxp_sectioned.py --text text.bin --handler handler.bin [--data data.bin] -o output.apxv [options]
"""
import argparse, hashlib, os, struct, sys

APPEX_HEADER_MAGIC = 0x50585041
APPEX_48V_HEADER_VERSION = 3
APPEX_48V_HEADER_SIZE = 104
APPEX_48V_SECTION_SIZE = 32
APPEX_48V_MAX_SECTIONS = 8

SECTION_NAMES = {'TEXT': 0x54584554, 'HAND': 0x444E4148, 'DATA': 0x41544144, 'BSS ': 0x20535342, 'STAT': 0x54415453}

def compute_checksum32(data):
    return sum(data) & 0xFFFFFFFF

def build_section(name_val, flags, gpa, file_offset, size, cksum):
    return struct.pack('<IIQIIII', name_val, flags, gpa, file_offset, size, cksum, 0)

def main():
    parser = argparse.ArgumentParser(description="Pack sectioned binaries into APXP v3")
    parser.add_argument('--text', required=True, help='.text section binary')
    parser.add_argument('--handler', required=True, help='.handler section binary')
    parser.add_argument('--handler-gpa', type=lambda x: int(x, 16), default=0x0100, help='Handler GPA (default: 0x0100)')
    parser.add_argument('--data', help='.data section binary (optional)')
    parser.add_argument('--data-gpa', type=lambda x: int(x, 16), default=0x0200, help='Data GPA (default: 0x0200)')
    parser.add_argument('--bss', help='.bss section binary (optional)')
    parser.add_argument('--bss-gpa', type=lambda x: int(x, 16), default=0x0400, help='BSS GPA (default: 0x0400)')
    parser.add_argument('--status', help='.status section binary (optional)')
    parser.add_argument('--status-gpa', type=lambda x: int(x, 16), default=0x0500, help='Status GPA (default: 0x0500)')
    parser.add_argument('-o', '--output', required=True, help='Output .apxv file')
    parser.add_argument('--entry-gpa', type=lambda x: int(x, 16), default=0x0000)
    parser.add_argument('--stack-gpa', type=lambda x: int(x, 16), default=0x6000)
    parser.add_argument('--gdt-gpa', type=lambda x: int(x, 16), default=0x0700)
    parser.add_argument('--idt-gpa', type=lambda x: int(x, 16), default=0x0800)
    parser.add_argument('--pagetables-gpa', type=lambda x: int(x, 16), default=0x1000)
    parser.add_argument('--pf-test-gla', type=lambda x: int(x, 16), default=0x7000)
    parser.add_argument('--expected-magic', type=lambda x: int(x, 16), default=0x1122AA55CC33DD44)
    parser.add_argument('--expected-serial', default='VCMH')
    parser.add_argument('--flags', type=lambda x: int(x, 16), default=1)
    args = parser.parse_args()

    sections_data = []
    sections_info = []

    text_data = open(args.text, 'rb').read()
    sections_data.append(text_data)
    sections_info.append(('TEXT', 0x0000, text_data))

    handler_data = open(args.handler, 'rb').read()
    sections_data.append(handler_data)
    sections_info.append(('HAND', args.handler_gpa, handler_data))
    if args.handler_gpa != 0x0100:
        print(f"[pack_apxp_sectioned] Handler GPA: 0x{args.handler_gpa:04X}")

    if args.data:
        data_data = open(args.data, 'rb').read()
        sections_data.append(data_data)
        sections_info.append(('DATA', args.data_gpa, data_data))

    if args.bss:
        bss_data = open(args.bss, 'rb').read()
        sections_data.append(bss_data)
        sections_info.append(('BSS ', args.bss_gpa, bss_data))

    if args.status:
        status_data = open(args.status, 'rb').read()
        sections_data.append(status_data)
        sections_info.append(('STAT', args.status_gpa, status_data))

    section_count = len(sections_info)
    section_table_offset = APPEX_48V_HEADER_SIZE + sum(len(d) for d in sections_data)

    sections_payload = b''.join(sections_data)

    sec_entries = b''
    file_off = APPEX_48V_HEADER_SIZE
    for name_str, gpa, data in sections_info:
        flags = 0
        if name_str == 'TEXT':
            flags = 1  # EXEC
            gpa = 0x0000
        elif name_str == 'HAND':
            flags = 1
            # GPA already set from sections_info (--handler-gpa)
        elif name_str == 'DATA':
            flags = 6  # READ|WRITE
            gpa = args.data_gpa
        elif name_str == 'BSS ':
            flags = 6  # READ|WRITE
        elif name_str == 'STAT':
            flags = 6  # READ|WRITE
        cksum = compute_checksum32(data)
        sec_entries += build_section(SECTION_NAMES[name_str], flags, gpa, file_off, len(data), cksum)
        file_off += len(data)

    serial = args.expected_serial.encode('ascii')
    serial_bytes = serial.ljust(16, b'\x00')[:16]
    header_cksum = compute_checksum32(sections_payload)

    total_size = APPEX_48V_HEADER_SIZE + len(sections_payload) + len(sec_entries)
    header = struct.pack('<IHHIIIQQQQQQQI16sII',
        APPEX_HEADER_MAGIC,
        APPEX_48V_HEADER_VERSION,
        APPEX_48V_HEADER_SIZE,
        section_count,
        section_table_offset,
        total_size,
        args.entry_gpa,
        args.stack_gpa,
        args.gdt_gpa,
        args.idt_gpa,
        args.pagetables_gpa,
        args.pf_test_gla,
        args.expected_magic,
        len(serial),
        serial_bytes,
        args.flags,
        header_cksum,
    )

    with open(args.output, 'wb') as f:
        f.write(header)
        f.write(sections_payload)
        f.write(sec_entries)

    total = len(header) + len(sections_payload) + len(sec_entries)

    sha = hashlib.sha256(open(args.output, 'rb').read()).hexdigest().upper()
    print(f"[pack_apxp_sectioned] Output:       {args.output}")
    print(f"[pack_apxp_sectioned] Sections:     {section_count}")
    for name_str, gpa, data in sections_info:
        c = compute_checksum32(data)
        print(f"  {name_str}: GPA=0x{gpa:04X} size={len(data):3d}B checksum={c}")
    print(f"[pack_apxp_sectioned] Total size:   {total} bytes")
    print(f"[pack_apxp_sectioned] Serial:       {args.expected_serial}")
    print(f"[pack_apxp_sectioned] Header cksum: {header_cksum}")
    print(f"[pack_apxp_sectioned] SHA256:       {sha}")

if __name__ == '__main__':
    main()
