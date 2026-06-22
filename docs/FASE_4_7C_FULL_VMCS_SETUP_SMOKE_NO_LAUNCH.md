# Fase 4.7C — Full VMCS Setup Smoke Test (No-Launch)

## Goal
Execute a complete, real VMCS setup with all controls, host state, and guest state fields written via VMWRITE and validated via VMREAD — without ever executing VMLAUNCH, VMRESUME, or INVEPT.

## Why This Comes After 4.7B
- **4.7A** proved VMXON/VMXOFF works with CR4 save/restore.
- **4.7B** proved VMCLEAR/VMPTRLD/VMWRITE/VMREAD work on 7 safe fields.
- **4.7C** extends to the full VMCS: all controls (7), host state (21), and guest state (45 extra) fields — written and read back.

## Implementation

### New IOCTL
- **`IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH`** (0x83E) — `METHOD_BUFFERED`, `FILE_ANY_ACCESS`.
- Wrapper `AppexFullVmcsSetupSmokeNoLaunchWrapper` queries vCPU state before/after and sets residual failure bits.

### New Output Struct
- **`APPEX_FULL_VMCS_SETUP_SMOKE_RESULT`** (288 bytes)
  - `Size`, `Version`, `TargetCpu`
  - `RuntimeExecuted`/`VmxonExecuted/Succeeded`/`VmxoffExecuted/Succeeded`
  - `VmclearExecuted/Succeeded`, `VmptrldExecuted/Succeeded`, `FinalVmclearExecuted/Succeeded`
  - `VmwriteCount`, `VmwriteSucceededCount`, `VmreadCount`, `VmreadSucceededCount`
  - `FullControlsWritten/Validated`, `FullHostStateWritten/Validated`, `FullGuestStateWritten/Validated`
  - `Cr4Original`, `Cr4WithVmxe`, `Cr4Restored`
  - `Ia32VmxBasic`, `VmcsRevisionId`, `VmxonRegionPa`, `VmcsRegionPa`, `VmInstructionError`
  - `FailureMask` (22 bits defined)
  - `Flags` (5 flags defined)

### Failure Mask Bits (22 bits)
| Bit | Mask | Description |
|-----|------|-------------|
| 0 | `0x00001` | VMXON failed |
| 1 | `0x00002` | VMCLEAR failed |
| 2 | `0x00004` | VMPTRLD failed |
| 3 | `0x00008` | Control VMWRITE failed |
| 4 | `0x00010` | Host state VMWRITE failed |
| 5 | `0x00020` | Guest state VMWRITE failed |
| 6 | `0x00040` | Control VMREAD failed |
| 7 | `0x00080` | Host state VMREAD failed |
| 8 | `0x00100` | Guest state VMREAD failed |
| 9 | `0x00200` | Value mismatch on readback |
| 10 | `0x00400` | VmInstructionError != 0 |
| 11 | `0x00800` | Final VMCLEAR failed |
| 12 | `0x01000` | VMXOFF failed |
| 13 | `0x02000` | CR4 not restored |
| 14 | `0x04000` | Residual VMXON after test |
| 15 | `0x08000` | Residual VMCS loaded after test |
| 16 | `0x10000` | Residual launched after test |
| 17 | `0x20000` | VMXON region allocation failed |
| 18 | `0x40000` | VMCS region allocation failed |
| 19 | `0x80000` | Physical address invalid |
| 20 | `0x100000` | Exception occurred |

### Flags
| Bit | Mask | Description |
|-----|------|-------------|
| 0 | `0x01` | No runtime flag (set) |
| 1 | `0x02` | No-launch flag (set) |
| 2 | `0x04` | No-resume flag (set) |
| 3 | `0x08` | No-invept flag (set) |
| 4 | `0x10` | Full setup pass (VMXON+VMXOFF+VMCLEAR+VMPTRLD+controls+host+guest validated) |

### New Source Files
- **`driver/appexhyper/inc/appex_full_vmcs_smoke.h`** — declares `AppexFullVmcsSetupSmokeNoLaunch`
- **`driver/appexhyper/appex_full_vmcs_smoke.c`** — implementation (617 lines)

### Modified Files
- **`driver/appexhyper/inc/appexhyper.h`** — added `IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH`, `APPEX_FULL_VMCS_SETUP_SMOKE_RESULT`, failure mask defines (22 bits), flag defines
- **`driver/appexhyper/driver.c`** — added include, forward declaration, wrapper function `AppexFullVmcsSetupSmokeNoLaunchWrapper`, IOCTL dispatch case for 0x83E
- **`driver/appexhyper/build_driver.bat`** — added `appex_full_vmcs_smoke.c` compilation, object move, linker input
- **`tests/native-backend/full_vmcs_setup_smoke_no_launch_test.cpp`** — new test executable
- **`tests/native-backend/ioctl_buffer_audit_test.cpp`** — added tiny/zero buffer tests for 0x83E

## VMCS Fields Written and Validated

### Controls (7 fields, all written and read back)
Control | Encoding | Value
---------|----------|-------
Pin-based controls | `0x00004000` | `0x00000009` (ext int + NMI)
Primary proc controls | `0x00004002` | `0x000000C0` (HLT exiting + INVLPG)
Secondary proc controls | `0x0000401E` | `0x0`
VM-exit controls | `0x0000400C` | `0x00000200` (host addr space size)
VM-entry controls | `0x00004012` | `0x00000200` (IA-32e mode guest)
Exception bitmap | `0x00004004` | `0x0`
VMCS link pointer | `0x00002800` | `0xFFFFFFFFFFFFFFFF` (no shadow)

### Host State (21 fields, all written and read back)
CR0/CR3/CR4, CS/SS/DS/ES/FS/GS/TR selectors, FS/GS/TR bases, GDTR/IDTR bases, SYSENTER CS/ESP/EIP, EFER, RSP, RIP — all captured from current CPU state via `__readcr0/3/4`, `__readmsr`, `AppexAsmRead*` helpers.

### Guest State (45 fields, all written and read back)
- CR0/CR3/CR4 (same as host; CR4 without VMXE for guest)
- Segment selectors: CS/SS/DS/ES/FS/GS/TR (from host values)
- Segment bases: CS/SS/DS/ES = 0, FS/GS = host values, TR = actual TSS base
- Segment limits: CS/SS/DS/ES/FS/GS = 0xFFFFFFFF, TR = 0x206B
- Segment access rights: CS = 0xA09B (64-bit code), SS/DS/ES/FS/GS = 0xC093, TR = 0x008B
- GDTR base/limit, IDTR base/limit
- RSP/RIP (current stack address), RFLAGS = 0x2
- EFER = host EFER
- Interruptibility = 0, Activity = 0
- SYSENTER CS/ESP/EIP, Pending debug = 0

**Total: 73 VMWRITEs + 69 VMREADs** (control + host + guest + extra guest fields; no VMREAD for extra guest fields that were just 0-set).

## Test Results

```
=== FULL VMCS SETUP SMOKE NO-LAUNCH PASS ===
```

### Full VMCS Setup Smoke Test Details
- **Size=288 Ver=1 TargetCpu=10**
- **VmxonEx=1 Ok=1 VmxoffEx=1 Ok=1**
- **VmclearEx=1 Ok=1 VmptrldEx=1 Ok=1**
- **VmwriteCount=73 Ok=73** — 73 VMWRITEs, all succeeded
- **VmreadCount=69 Ok=69** — 69 VMREADs, all succeeded
- **FullCtrlsW=1 V=1 HostW=1 V=1 GuestW=1 V=1** — all controls/host/guest written and validated
- **Cr4Orig=0xB50EF8 Cr4Rest=0xB50EF8** — CR4 restored
- **VmInstErr=0** — no VM instruction errors
- **FailMask=0x0** — no failures
- **Flags=0x1F** — NO_RUNTIME + NO_LAUNCH + NO_RESUME + NO_INVEPT + FULL_SETUP_PASS

### All 11 Old Regression Tests PASS
| Test | Result |
|------|--------|
| VMXON smoke (4.7A) | PASS |
| VMCS smoke (4.7B) | PASS |
| EPT build dry-run (4.6J) | PASS |
| Guest memory + EPT model (4.6I) | PASS |
| CPUID + MSR model (4.6H) | PASS |
| AEHD import model (4.6G) | PASS |
| Stage0 clean dry-run (4.6F) | PASS |
| VMEXIT path plan (4.6E) | PASS |
| VMCS plan (4.6D) | PASS |
| VCPU state (4.6C) | PASS |
| IOCTL buffer audit | PASS |

## Build Results

### 4.7C Binary
- **Build size (unsigned)**: 103,424 bytes
- **SHA256 (signed)**: `FC78065C60CAFF85F748DB3BC77F3294CE3E533C0EDE9CCE383307E291EE86C3`
- **Signed binary size**: 104,864 bytes
- **Service state**: STOPPED / DEMAND_START
- **Timestamp**: 2026-06-22 18:38 (build), 18:39 (sign)

### Symbols
- PDB: `C:\APPEXTest\symbols\appexhyper.pdb`
- MAP: `C:\APPEXTest\symbols\appexhyper.map`

## Verification
- **73 VMWRITEs**, all succeeded → every VMCS field accepted the value
- **69 VMREADs**, all succeeded → all values readable back
- **No VmInstructionError** → no VMX instruction failures
- **FailureMask = 0** → no allocation, execution, or validation failures
- **FullControls/FullHostState/FullGuestState = 1** for both written and validated
- **CR4 restored** to original value
- **No residual VMXON** or **launched** state after cleanup
- **Not a single VMLAUNCH, VMRESUME, or INVEPT** executed
- **No BSOD**, no freeze, no crash

## Security / Safety
- No VMLAUNCH, VMRESUME, or INVEPT executed
- All VMX instructions wrapped in `__try/__except`
- CR4 saved before setting VMXE; restored on all cleanup paths
- Both VMXON and VMCS region allocations freed on all paths
- Final VMCLEAR executed before VMXOFF
- Wrapper queries vCPU state before and after to detect any residual VMXON or launch state
- Buffer audit: only tiny/zero-size tests in `ioctl_buffer_audit_test`; actual smoke IOCTL called only by dedicated test executable

## Next Step (Safe)
- **4.7D**: Controlled EPTP loading + INVEPT smoke test (no VMLAUNCH/VMRESUME)
