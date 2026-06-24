#!/usr/bin/env python3
"""
run_runtime_0x862.py - Load 4.8U .apxg and execute via IOCTL 0x862.
Displays runtime result and validates all fields.
"""
import ctypes
import ctypes.wintypes
import hashlib
import os
import struct
import sys

IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER = 0x222188

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3
FILE_ATTRIBUTE_NORMAL = 0x80
INVALID_HANDLE_VALUE = ctypes.c_void_p(-1).value

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
APXG_PATH = os.path.join(os.path.dirname(TOOLS_DIR), "build", "payload_48u.apxg")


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


def call_ioctl(handle, code, in_buf, out_size):
    kernel32 = ctypes.windll.kernel32
    out_buf = (ctypes.c_ubyte * out_size)()
    bytes_ret = ctypes.wintypes.DWORD(0)
    ok = kernel32.DeviceIoControl(
        handle, code,
        in_buf, len(in_buf) if in_buf else 0,
        out_buf, out_size,
        ctypes.byref(bytes_ret), None
    )
    if not ok:
        return False, bytes(out_buf[:bytes_ret.value])
    return True, bytes(out_buf[:bytes_ret.value])


def parse_result(data):
    """Parse APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT (128+ bytes)."""
    fields = {}
    if len(data) < 24:
        return fields
    fields['Size'], fields['Version'] = struct.unpack_from('<II', data, 0)
    fields['TargetCpu'] = struct.unpack_from('<Q', data, 8)[0]
    fields['HeaderValid'] = struct.unpack_from('<Q', data, 16)[0]
    fields['PayloadLoaded'] = struct.unpack_from('<Q', data, 24)[0]
    fields['PayloadSize'] = struct.unpack_from('<Q', data, 32)[0]
    fields['EntryGpa'] = struct.unpack_from('<Q', data, 40)[0]
    fields['LoadGpa'] = struct.unpack_from('<Q', data, 48)[0]
    fields['ChecksumMatches'] = struct.unpack_from('<Q', data, 56)[0]
    fields['VmlaunchExecuted'] = struct.unpack_from('<Q', data, 64)[0]
    fields['VmlaunchSucceeded'] = struct.unpack_from('<Q', data, 72)[0]
    fields['ExitCount'] = struct.unpack_from('<Q', data, 80)[0]
    fields['VmresumeCount'] = struct.unpack_from('<Q', data, 88)[0]
    fields['MaxVmresumeLimit'] = struct.unpack_from('<Q', data, 96)[0]
    fields['SerialBufferLength'] = struct.unpack_from('<Q', data, 104)[0]
    fields['SerialBuffer'] = data[112:128].split(b'\x00')[0].decode('ascii', errors='replace')
    fields['CpuidExitSeen'] = struct.unpack_from('<Q', data, 128)[0]
    fields['CpuidLeaf0Seen'] = struct.unpack_from('<Q', data, 136)[0]
    fields['RdmsrExitSeen'] = struct.unpack_from('<Q', data, 144)[0]
    fields['RdmsrIndex'] = struct.unpack_from('<Q', data, 152)[0]
    fields['RdmsrValue'] = struct.unpack_from('<Q', data, 160)[0]
    fields['WrmsrExitSeen'] = struct.unpack_from('<Q', data, 168)[0]
    fields['WrmsrIndex'] = struct.unpack_from('<Q', data, 176)[0]
    fields['WrmsrValue'] = struct.unpack_from('<Q', data, 184)[0]
    fields['PageFaultSeen'] = struct.unpack_from('<Q', data, 192)[0]
    fields['PageFaultInjected'] = struct.unpack_from('<Q', data, 200)[0]
    fields['PfLinearAddress'] = struct.unpack_from('<Q', data, 208)[0]
    fields['PfHandlerReached'] = struct.unpack_from('<Q', data, 216)[0]
    fields['HandlerMagicRax'] = struct.unpack_from('<Q', data, 224)[0]
    fields['ExpectedMagicRax'] = struct.unpack_from('<Q', data, 232)[0]
    fields['MagicMatches'] = struct.unpack_from('<Q', data, 240)[0]
    fields['FinalExitReason'] = struct.unpack_from('<Q', data, 248)[0]
    fields['FinalExitReasonBasic'] = struct.unpack_from('<Q', data, 256)[0]
    fields['FinalGuestRip'] = struct.unpack_from('<Q', data, 264)[0]
    fields['VmEntryIntrInfo'] = struct.unpack_from('<Q', data, 272)[0]
    fields['VmEntryExceptionErrorCode'] = struct.unpack_from('<Q', data, 280)[0]
    fields['VmInstructionErrorAfterLaunch'] = struct.unpack_from('<Q', data, 288)[0]
    fields['VmInstructionErrorAfterResume'] = struct.unpack_from('<Q', data, 296)[0]
    fields['VmxoffSucceeded'] = struct.unpack_from('<Q', data, 304)[0]
    fields['Cr4Original'] = struct.unpack_from('<Q', data, 312)[0]
    fields['Cr4Restored'] = struct.unpack_from('<Q', data, 320)[0]
    fields['FailureMask'] = struct.unpack_from('<Q', data, 328)[0]
    fields['Flags'] = struct.unpack_from('<Q', data, 336)[0]
    return fields


def validate(fields):
    checks = []
    checks.append(('HeaderValid=1', fields.get('HeaderValid') == 1))
    checks.append(('PayloadLoaded=1', fields.get('PayloadLoaded') == 1))
    checks.append(('PayloadSize=55', fields.get('PayloadSize') == 55))
    checks.append(('ChecksumMatches=1', fields.get('ChecksumMatches') == 1))
    checks.append(('Serial=UCMH', fields.get('SerialBuffer') == 'UCMH'))
    checks.append(('CpuidLeaf0Seen=1', fields.get('CpuidLeaf0Seen') == 1))
    checks.append(('RdmsrExitSeen=1', fields.get('RdmsrExitSeen') == 1))
    checks.append(('WrmsrExitSeen=1', fields.get('WrmsrExitSeen') == 1))
    checks.append(('PageFaultSeen=1', fields.get('PageFaultSeen') == 1))
    checks.append(('PageFaultInjected=1', fields.get('PageFaultInjected') == 1))
    checks.append(('PfHandlerReached=1', fields.get('PfHandlerReached') == 1))
    checks.append(('Magic=0x1122AA55CC33DD44', fields.get('HandlerMagicRax') == 0x1122AA55CC33DD44))
    checks.append(('MagicMatches=1', fields.get('MagicMatches') == 1))
    checks.append(('FinalExitReason=HLT(0xC)', fields.get('FinalExitReason') == 0xC))
    checks.append(('VmlaunchSucceeded=1', fields.get('VmlaunchSucceeded') == 1))
    checks.append(('VmxoffSucceeded=1', fields.get('VmxoffSucceeded') == 1))
    checks.append(('FailureMask=0', fields.get('FailureMask') == 0))
    checks.append(('CR4Restored', fields.get('Cr4Original') == fields.get('Cr4Restored')))

    all_pass = True
    print()
    print("--- Validations ---")
    for label, ok in checks:
        print(f"  {label:42s} {'PASS' if ok else 'FAIL'}")
        all_pass = all_pass and ok
    return all_pass


def main():
    if not os.path.exists(APXG_PATH):
        print(f"FAIL: .apxg not found: {APXG_PATH}")
        return 1

    with open(APXG_PATH, 'rb') as f:
        apxg_data = f.read()

    print(f"Loaded .apxg: {len(apxg_data)} bytes")
    apxg_sha256 = hashlib.sha256(apxg_data).hexdigest().upper()
    print(f"SHA256 (.apxg): {apxg_sha256}")

    handle = open_driver()
    print("Driver opened.")

    # 1: GET_VERSION
    ok, ver_data = call_ioctl(handle, 0x222180, b'', 64)
    print(f"  GET_VERSION: {'OK' if ok else 'FAIL'}")

    # 2: GET_CAPABILITIES
    ok, cap_data = call_ioctl(handle, 0x222184, b'', 128)
    print(f"  GET_CAPABILITIES: {'OK' if ok else 'FAIL'}")

    # 3: vCPU state before
    ok, vcpu_data = call_ioctl(handle, 0x2220A4, b'', 64)
    print(f"  QUERY_VCPU_STATE_BEFORE: {'OK' if ok else 'FAIL'}")

    # 4: Runtime 0x862
    print()
    print("--- Runtime 0x862 ---")
    ok, result_data = call_ioctl(handle, IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER,
                                  apxg_data, 512)
    print(f"  DeviceIoControl: {'OK' if ok else 'FAIL'} (ret={len(result_data)} bytes)")

    if not ok or len(result_data) < 24:
        print("  FAIL: IOCTL returned error")
        return 1

    fields = parse_result(result_data)
    hv = fields.get('HeaderValid', 0)
    pl = fields.get('PayloadLoaded', 0)
    ps = fields.get('PayloadSize', 0)
    print(f"  HeaderValid={hv} PayloadLoaded={pl} PayloadSize={ps}")
    print(f"  EntryGpa=0x{fields.get('EntryGpa', 0):X} LoadGpa=0x{fields.get('LoadGpa', 0):X}")
    print(f"  ChecksumMatches={fields.get('ChecksumMatches', 0)}")
    print(f"  VmlaunchExecuted={fields.get('VmlaunchExecuted', 0)} VmlaunchSucceeded={fields.get('VmlaunchSucceeded', 0)}")
    print(f"  ExitCount={fields.get('ExitCount', 0)} VmresumeCount={fields.get('VmresumeCount', 0)} MaxVmresumeLimit={fields.get('MaxVmresumeLimit', 0)}")

    serial = fields.get('SerialBuffer', '')
    serial_len = fields.get('SerialBufferLength', 0)
    print(f"  SerialBuffer='{serial}' (len={serial_len})")

    print(f"  CpuidExitSeen={fields.get('CpuidExitSeen', 0)} CpuidLeaf0Seen={fields.get('CpuidLeaf0Seen', 0)}")
    print(f"  RdmsrExitSeen={fields.get('RdmsrExitSeen', 0)} RdmsrIndex=0x{fields.get('RdmsrIndex', 0):X} RdmsrValue=0x{fields.get('RdmsrValue', 0):X}")
    print(f"  WrmsrExitSeen={fields.get('WrmsrExitSeen', 0)} WrmsrIndex=0x{fields.get('WrmsrIndex', 0):X} WrmsrValue=0x{fields.get('WrmsrValue', 0):X}")
    print(f"  PageFaultSeen={fields.get('PageFaultSeen', 0)} PageFaultInjected={fields.get('PageFaultInjected', 0)} PfLinearAddress=0x{fields.get('PfLinearAddress', 0):X}")
    print(f"  PfHandlerReached={fields.get('PfHandlerReached', 0)} HandlerMagicRax=0x{fields.get('HandlerMagicRax', 0):X} MagicMatches={fields.get('MagicMatches', 0)}")
    print(f"  FinalExitReason=0x{fields.get('FinalExitReason', 0):X} (basic={fields.get('FinalExitReasonBasic', 0)}) FinalGuestRip=0x{fields.get('FinalGuestRip', 0):X}")
    print(f"  VmEntryIntrInfo=0x{fields.get('VmEntryIntrInfo', 0):X} VmEntryExceptionErrorCode=0x{fields.get('VmEntryExceptionErrorCode', 0):X}")
    print(f"  VmxoffSucceeded={fields.get('VmxoffSucceeded', 0)}")
    print(f"  Cr4Original=0x{fields.get('Cr4Original', 0):X} Cr4Restored=0x{fields.get('Cr4Restored', 0):X}")
    print(f"  FailureMask=0x{fields.get('FailureMask', 0):X} Flags=0x{fields.get('Flags', 0):X}")

    # Validate
    all_pass = validate(fields)

    # vCPU after
    ok_after, vcpu_after = call_ioctl(handle, 0x2220A4, b'', 64)
    print()
    print(f"  QUERY_VCPU_STATE_AFTER: {'OK' if ok_after else 'FAIL'}")
    if ok_after and len(vcpu_after) >= 16:
        any_vmx_on = struct.unpack_from('<I', vcpu_after, 8)[0]
        any_launched = struct.unpack_from('<I', vcpu_after, 12)[0]
        print(f"  AnyVmxOn={any_vmx_on} AnyLaunched={any_launched}")
        stopped = (any_vmx_on == 0 and any_launched == 0)
        print(f"  APPEXHyper {'STOPPED' if stopped else 'RUNNING'}")
        all_pass = all_pass and stopped

    print()
    print("=== 4.8U GUEST PAYLOAD TOOLCHAIN %s ===" % ('PASS' if all_pass else 'FAIL'))
    return 0 if all_pass else 7


if __name__ == "__main__":
    sys.exit(main())
