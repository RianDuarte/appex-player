#!/usr/bin/env python3
"""
coff_extract.py - Extract .text and .data sections from MSVC COFF .obj file
Produces flat binary files for APXP sectioned payload.
"""
import struct, sys, os

def read_u16(data, off): return struct.unpack('<H', data[off:off+2])[0]
def read_u32(data, off): return struct.unpack('<I', data[off:off+4])[0]

def extract_section(obj_path, section_name):
    with open(obj_path, 'rb') as f:
        data = f.read()
    # COFF header
    if data[:2] != b'\x4D\x5A':
        pass  # might be pe, skip
    # COFF magic
    magic = read_u16(data, 0)
    if magic != 0x8664:  # IMAGE_FILE_MACHINE_AMD64
        # Try COFF at offset 0 (no DOS header)
        pass
    # Number of sections at offset 2
    nsec = read_u16(data, 2)
    # Size of optional header at offset 16
    opt_hdr_sz = read_u16(data, 16)
    # Section table starts after COFF header (20 bytes) + optional header
    sec_start = 20 + opt_hdr_sz
    for i in range(nsec):
        name_raw = data[sec_start + i*40 : sec_start + i*40 + 8]
        name = name_raw.split(b'\x00')[0].decode('ascii', errors='replace')
        if name == section_name:
            vsize = read_u32(data, sec_start + i*40 + 8)
            vaddr = read_u32(data, sec_start + i*40 + 12)
            raw_sz = read_u32(data, sec_start + i*40 + 16)
            raw_ptr = read_u32(data, sec_start + i*40 + 20)
            if raw_ptr + raw_sz > len(data):
                raw_sz = len(data) - raw_ptr
            return data[raw_ptr:raw_ptr + raw_sz]
    return None

if __name__ == '__main__':
    if len(sys.argv) < 4:
        print("Usage: coff_extract.py <input.obj> <section> <output.bin>")
        sys.exit(1)
    data = extract_section(sys.argv[1], sys.argv[2])
    if data is None:
        print(f"ERROR: section '{sys.argv[2]}' not found in {sys.argv[1]}")
        sys.exit(1)
    with open(sys.argv[3], 'wb') as f:
        f.write(data)
    print(f"[coff_extract] {sys.argv[2]}: {len(data)} bytes -> {sys.argv[3]}")
