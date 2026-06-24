import struct, sys
data = open(sys.argv[1], 'rb').read()
pe_off = struct.unpack('<I', data[0x3C:0x40])[0]
nsec = struct.unpack('<H', data[pe_off+2:pe_off+4])[0]
opt_sz = struct.unpack('<H', data[pe_off+16:pe_off+18])[0]
sec_start = pe_off + 20 + opt_sz
for i in range(nsec):
    off = sec_start + i * 40
    name = data[off:off+8].split(b'\x00')[0].decode('ascii', 'ignore')
    raw_sz = struct.unpack('<I', data[off+16:off+20])[0]
    raw_ptr = struct.unpack('<I', data[off+20:off+24])[0]
    if 'text' in name.lower():
        raw = data[raw_ptr:raw_ptr+raw_sz]
        open(sys.argv[2], 'wb').write(raw)
        print(f'extracted [{name}]: {len(raw)} bytes -> {sys.argv[2]}')
        sys.exit(0)
print('ERROR: .text not found')
sys.exit(1)
