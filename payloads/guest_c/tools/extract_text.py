import struct, sys
data = open(sys.argv[1], 'rb').read()
nsec = struct.unpack('<H', data[2:4])[0]
sec_start = 20
found = False
for i in range(nsec):
    off = sec_start + i * 40
    name = data[off:off+8].split(b'\x00')[0].decode('ascii', 'ignore')
    rsz = struct.unpack('<I', data[off+16:off+20])[0]
    rp = struct.unpack('<I', data[off+20:off+24])[0]
    raw = data[rp:rp+rsz]
    if 'text' in name.lower():
        open(sys.argv[2], 'wb').write(raw)
        print(f'extracted [{name}]: {len(raw)} bytes -> {sys.argv[2]}')
        found = True
        break
    if name == '.data' and len(sys.argv) > 3:
        open(sys.argv[3], 'wb').write(raw)
        print(f'extracted [{name}]: {len(raw)} bytes -> {sys.argv[3]}')
if not found:
    print('ERROR: .text section not found')
    sys.exit(1)
