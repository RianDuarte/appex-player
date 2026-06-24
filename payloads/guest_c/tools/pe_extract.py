#!/usr/bin/env python3
"""Extract .text section from PE file."""
import struct, sys

def extract_text_section(pe_path):
    with open(pe_path, 'rb') as f:
        data = f.read()
    # PE offset at 0x3C
    pe_off = struct.unpack('<I', data[0x3C:0x40])[0]
    # COFF header
    nsec = struct.unpack('<H', data[pe_off+2:pe_off+4])[0]
    opt_hdr_sz = struct.unpack('<H', data[pe_off+16:pe_off+18])[0]
    sec_start = pe_off + 20 + opt_hdr_sz
    for i in range(nsec):
        name = data[sec_start+i*40:sec_start+i*40+8].split(b'\x00')[0].decode('ascii', errors='replace')
        if name == '.text':
            raw_sz = struct.unpack('<I', data[sec_start+i*40+16:sec_start+i*40+20])[0]
            raw_ptr = struct.unpack('<I', data[sec_start+i*40+20:sec_start+i*40+24])[0]
            return data[raw_ptr:raw_ptr+raw_sz]
    return None

if __name__ == '__main__':
    data = extract_text_section(sys.argv[1])
    if data is None:
        print(f"ERROR: .text not found"); sys.exit(1)
    with open(sys.argv[2], 'wb') as f:
        f.write(data)
    print(f"[pe_extract] .text: {len(data)} bytes -> {sys.argv[2]}")
