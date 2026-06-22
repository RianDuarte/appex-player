# Fase 4.7D — Controlled EPTP and INVEPT Smoke Test (No-Launch)

## Goal
Execute a real EPTP write/readback and INVEPT single-context invalidation within VMX root operation — without ever executing VMLAUNCH, VMRESUME, or guest code.

## Why This Comes After 4.7C
- **4.7A** proved VMXON/VMXOFF works with CR4 save/restore.
- **4.7B** proved VMCLEAR/VMPTRLD/VMWRITE/VMREAD on 7 safe fields.
- **4.7C** proved full VMCS setup (controls, host state, guest state) via VMWRITE/VMREAD.
- **4.7D** extends to EPTP programming and INVEPT — the last prerequisite before a real VMLAUNCH.

## Files Changed/Added

| File | Change |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | Added `IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH` (0x83F), `APPEX_EPTP_INVEPT_SMOKE_RESULT` struct, 15 failure bits, 4 flags |
| `driver/appexhyper/inc/appex_eptp_invept_smoke.h` | Declares `AppexEptpInveptSmokeNoLaunch` |
| `driver/appexhyper/appex_eptp_invept_smoke.c` | New — full implementation |
| `driver/appexhyper/vmx_helpers.asm` | Added `AppexAsmInvept` helper |
| `driver/appexhyper/driver.c` | Include, forward decl, wrapper with vCPU audit, IOCTL dispatch case |
| `driver/appexhyper/build_driver.bat` | Compile + link for `appex_eptp_invept_smoke.c` |
| `tests/native-backend/eptp_invept_smoke_no_launch_test.cpp` | New — full test with 17 subtests |

## New IOCTL
```
IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH = 0x83F
METHOD_BUFFERED, FILE_ANY_ACCESS
```

## New Struct — `APPEX_EPTP_INVEPT_SMOKE_RESULT` (240 bytes)
- Size, Version, TargetCpu
- VMXON/VMCLEAR/VMPTRLD executed/succeeded counters
- EPTP written/readback/value
- INVEPT executed/succeeded
- EptSupported, InveptSupported, Ia32VmxEptVpidCap
- CR4 original/VMXE/restored
- VMCS revision ID, physical addresses
- VM instruction error
- FailureMask (15 bits), Flags (4 bits)

## `AppexAsmInvept`
```
UCHAR AppexAsmInvept(ULONG64 Type, PVOID Descriptor);
RCX = Type (0=single-context, 1=all-contexts)
RDX = pointer to 16-byte descriptor (EPTP + reserved)
Return: 0=success, 1=VMfailValid, 2=VMfailInvalid
```

## EPTP Calculation
EPTP = PML4_paddr | (page_walk_len-1)<<3 | memory_type<<0 | AD<<6
     = PML4_paddr | (3<<3) | (6<<0) | (1<<6)
     = PML4_paddr | 0x5E

A zero-filled PML4 page is allocated (no entries) — sufficient for a no-launch smoke test.

## EPTP Readback
VMREAD of field 0x2C00 returns the value previously VMWRITTEN. Verified to match.

## IA32_VMX_EPT_VPID_CAP (MSR 0x48C)
- **0xF0106F34141** on this CPU
- Bit 0 (EPT supported): **1**
- Bit 1 (INVEPT supported): **0** — INVEPT single-context not available on this CPU

## INVEPT Behavior
Since `IA32_VMX_EPT_VPID_CAP` bit 1 is **not set**, INVEPT is **not executed**.
- `InveptExecuted=0`
- `InveptSucceeded=0`
- This is **not a failure** — INVEPT is simply unavailable on this CPU.

## FailureMask
- **0x0** — all operations succeeded

## Test Results

### 12 Regression Tests (all PASS)

| Test | Result |
|---|---|
| `ioctl_buffer_audit_test.exe` | PASS (exit 0) |
| `vcpu_state_no_launch_test.exe` | PASS (exit 0) |
| `vmcs_plan_no_launch_test.exe` | PASS (exit 0) |
| `vmexit_path_no_launch_test.exe` | PASS (exit 0) |
| `stage0_clean_dry_run_no_launch_test.exe` | PASS (exit 0) |
| `aehd_import_model_no_launch_test.exe` | PASS (exit 0) |
| `cpuid_msr_model_no_launch_test.exe` | PASS (exit 0) |
| `guest_memory_ept_model_no_launch_test.exe` | PASS (exit 0) |
| `ept_build_dry_run_no_launch_test.exe` | PASS (exit 0) |
| `vmxon_smoke_no_launch_test.exe` | PASS (exit 0) |
| `vmcs_smoke_no_launch_test.exe` | PASS (exit 0) |
| `full_vmcs_setup_smoke_no_launch_test.exe` | PASS (exit 0) |

### EPTP/INVEPT Smoke Test — **PASS** (exit 0)

| Check | Value | Status |
|---|---|---|
| VmxonExecuted | 1 | PASS |
| VmxonSucceeded | 1 | PASS |
| VmclearSucceeded | 1 | PASS |
| VmptrldSucceeded | 1 | PASS |
| EptpWritten | 1 | PASS |
| EptpReadback == EptpValue | 0x2E7DF505E == 0x2E7DF505E | PASS |
| InveptSupported | 0 (CPU feature absent) | N/A |
| InveptExecuted | 0 (correctly skipped) | PASS |
| VmxoffSucceeded | 1 | PASS |
| Cr4Restored == Cr4Original | 0xB50EF8 == 0xB50EF8 | PASS |
| VmInstructionError | 0 | PASS |
| FailureMask | 0x0 | PASS |
| Flags | 0x7 (NO_RUNTIME\|NO_LAUNCH\|EPTP_LOAD_PASS) | PASS |
| AnyVmxOnAfter | 0 | PASS |
| AnyLaunchedAfter | 0 | PASS |

### Build/Sign/Hash

- **Build size**: 106.496 bytes
- **Timestamp**: 2026-06-22 18:58
- **SHA256 (unsigned)**: `C2747072B44EAD4BC2F23085DED8D28674765E41C5E133689E18BFC811E669BA`
- **SHA256 (signed)**: `BA7D33F4DCC3E271B78DE18A2A027D053A5907911ED69D3FAF8761884B52A208`

### PDB/MAP

- `C:\APPEXTest\symbols\appexhyper.pdb` — copied
- `C:\APPEXTest\symbols\appexhyper.map` — copied

### Final Service Status

- **APPEXHyper**: STOPPED
- **StartType**: DEMAND_START
- **Binary path**: `\??\C:\APPEXTest\appexhyper.sys`

## Explicit Confirmation
- **No VMLAUNCH executed.**
- **No VMRESUME executed.**
- **No guest code executed.**
- **No Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 executed.**

## Risks and Rollback
- INVEPT is not available on this CPU (no bit 1 in IA32_VMX_EPT_VPID_CAP). This is a hardware limitation, not a regression.
- The EPTP write/readback path validates that the VMCS field 0x2C00 is programmable.
- Rollback: revert `appex_eptp_invept_smoke.c`, remove IOCTL case from `driver.c`, and revert `appexhyper.h`.

## Next Step (Safe)
**Phase 4.8**: First VMLAUNCH with EPTP loaded and INVEPT available. Requires a CPU with INVEPT support (bit 1 of IA32_VMX_EPT_VPID_CAP = 1), or proceed with EPTP-only (no INVEPT) as a degraded mode.
