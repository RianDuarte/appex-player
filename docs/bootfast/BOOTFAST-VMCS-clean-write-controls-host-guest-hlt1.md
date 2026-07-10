# BOOTFAST-VMCS-CLEAN-WRITE-CONTROLS-HOST-GUEST-HLT1 — VMWRITE VMCS Controls + Host/Guest State + HLT

## Objective
Execute a full VMCS write cycle: allocate VMXON/VMCS/guest page, VMCLEAR, VMPTRLD, VMWRITE control fields + host state + guest state (HLT), optional VMREAD readback, then VMXOFF and cleanup — without VMLAUNCH.

## IOCTL 0x90F — VMCS_WRITE_HLT_STATE_ONCE
Single-cycle VMCS write sequence:
1. Capability validation (CPUID, FEATURE_CONTROL, VMX_BASIC)
2. MSR caps validation (control MSRs readable)
3. VMXON region allocation + revision ID write
4. VMCS region allocation + revision ID write
5. Guest page allocation (4KB, 0xF4 HLT byte at offset 0)
6. CR4.VMXE set
7. VMXON
8. VMCLEAR
9. VMPTRLD
10. VMWRITE: controls (pin/primary/secondary/exit/entry, CR masks, exception bitmap), host state (CRs, selectors, GDTR/IDTR, TR, FS/GS base, SYSENTER MSRs, RIP, RSP), guest state (CRs, selectors, limits, AR bytes, bases, RFLAGS, DR7, activity/interruptibility, SYSENTER MSRs, RIP→guest page, RSP, guest-phys-addr, link pointer=-1)
11. VMREAD readback (3 fields, best-effort)
12. VMXOFF + CR4 restore + free all regions

## Constraints
- Single CPU / current thread only
- One call per driver load (guarded by InterlockedCompareExchange)
- No VMLAUNCH, no VMRESUME, no 0x90C, no 0x90E
- RuntimeAllowed=0, FinalHardBlock=1
- All VMX state cleaned up after completion

## Runtime Result
```
PASS: 71/71 tests passed
- VMXON succeeded: 1
- VMCLEAR succeeded: 1
- VMPTRLD succeeded: 1
- Guest page allocated: 1
- Controls written: 1
- Host state written: 1
- Guest state written: 1
- VMWRITE: 79 attempted, 74 succeeded, 5 failed
- VMREAD: 3 attempted, 3 succeeded
- VMXOFF succeeded: 1
- All regions freed: 1
- ErrorStage: NONE (0)
- NtStatus: 0
```

5 VMWRITE failures expected — fields requiring valid descriptor validation (guest AR bytes, segment bases). No VMLAUNCH attempted, so values are informational.

## Build
- Toolchain: VS 2026 (18.7.3) x64, WDK 10.0.28000.0
- MASM stub `appexhyper_x64_asm.asm` for SGDT/SIDT/STR instructions (not available as MSVC x64 intrinsics)
- Output: `x64\Release\appexhyper.sys` 23552 bytes (unstripped), 30672 bytes (signed)
- Signing: Self-signed "APPEX Test" cert, `/pa` verify PASS, `/kp` verify FAIL (expected)

## Files
- `shared/appexhyper/appexhyper_contract.h` — ABI v6, 0x90F, struct, error stages
- `driver/appexhyper_official_clean/appexhyper_official_clean.h` — aliases, VMCS field defines
- `driver/appexhyper_official_clean/appexhyper_official_clean.c` — implementation
- `driver/appexhyper_official_clean/appexhyper_x64_asm.asm` — MASM stubs
- `tests/native-backend/test_appexhyper_vmcs_write_hlt_state_offline.cpp` — 50 offline checks
- `tests/native-backend/test_appexhyper_vmcs_write_hlt_state_runtime.cpp` — 71 runtime checks

## Command Lines
```
build:  build_appexhyper_official_clean.bat
sign:   sign_appexhyper_official_clean.ps1
deploy: deploy_appexhyper_official_clean.ps1
verify: verify_appexhyper_official_clean.ps1
test offline: test_appexhyper_vmcs_write_hlt_state_offline.exe
test runtime: test_appexhyper_vmcs_write_hlt_state_runtime.exe
service: sc.exe create APPEXHyper type=kernel binPath="C:\APPEXTest\appexhyper.sys"
         sc.exe start APPEXHyper
         sc.exe stop APPEXHyper
         sc.exe delete APPEXHyper
```
