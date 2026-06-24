#!/usr/bin/env python3
"""
run_audit_0x863.py - Call IOCTL 0x863 (header audit no runtime) and display result.
"""
import ctypes
import ctypes.wintypes
import struct
import sys

IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME = 0x22218C

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3
FILE_ATTRIBUTE_NORMAL = 0x80
INVALID_HANDLE_VALUE = ctypes.c_void_p(-1).value

def open_driver():
    kernel32 = ctypes.windll.kernel32
    handle = kernel32.CreateFileA(
        b"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE,
        0, None, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, None
    )
    if handle in (None, INVALID_HANDLE_VALUE):
        raise RuntimeError(f"Cannot open driver, err={ctypes.GetLastError()}")
    return handle

def call_ioctl(handle, code, in_buf, out_buf):
    kernel32 = ctypes.windll.kernel32
    bytes_ret = ctypes.wintypes.DWORD(0)
    ok = kernel32.DeviceIoControl(
        handle, code,
        in_buf, len(in_buf) if in_buf else 0,
        out_buf, len(out_buf),
        ctypes.byref(bytes_ret), None
    )
    if not ok:
        raise RuntimeError(f"IOCTL failed, err={ctypes.GetLastError()}")
    return bytes_ret.value

def main():
    handle = open_driver()
    print("Audit 0x863 - IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME")
    print()

    out_size = 128
    out_buf = (ctypes.c_ubyte * out_size)()

    try:
        ret = call_ioctl(handle, IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME, None, out_buf)
    except RuntimeError as e:
        print(f"FAIL: {e}")
        sys.exit(1)

    data = bytes(out_buf[:ret])
    if len(data) < 24:
        print(f"FAIL: short result ({len(data)} bytes)")
        sys.exit(1)

    # Parse result
    size, ver = struct.unpack_from('<II', data, 0)
    runtime, vmxon, vmlaunch, vmresume = struct.unpack_from('<QQQQ', data, 8)
    loader = struct.unpack_from('<Q', data, 40)[0]
    magic_v, ver_v, size_v = struct.unpack_from('<QQQ', data, 48)
    entry_v, layout, checksum_v = struct.unpack_from('<QQQ', data, 72)
    fr_v2, auto = struct.unpack_from('<QQ', data, 96)
    fail_mask, flags = struct.unpack_from('<QQ', data, 112)

    print(f"  Size={size} Version={ver}")
    print(f"  Runtime={runtime} VMXON={vmxon} VMLAUNCH={vmlaunch} VMRESUME={vmresume}")
    print(f"  Loader={loader} MagicV={magic_v} VerV={ver_v} SizeV={size_v}")
    print(f"  EntryV={entry_v} Layout={layout} CS={checksum_v}")
    print(f"  FRv2={fr_v2} Auto={auto}")
    print(f"  FailMask=0x{fail_mask:X} Flags=0x{flags:X}")
    print()

    if fail_mask == 0 and (flags & 8):
        print(">>> PASS <<<")
        return 0
    else:
        print(">>> FAIL <<<")
        return 1

if __name__ == "__main__":
    sys.exit(main())
