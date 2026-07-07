# BOOTFAST-2 Hypervisor Rebase Patch Plan

Date: 2026-07-07

Objective: replace the unstable 5.4J runtime path with a compact, reference-guided VMX lifecycle.

No driver load, no VMX runtime, and no gate opening are part of this plan document.

## 1. Files To Replace Or Refactor

Create new files:

- `driver/appexhyper/appex_bootfast_vmx.c`
- `driver/appexhyper/inc/appex_bootfast_vmx.h`
- `driver/appexhyper/appex_bootfast_vmcs.c`
- `driver/appexhyper/inc/appex_bootfast_vmcs.h`
- `driver/appexhyper/appex_bootfast_checkpoints.c`
- `driver/appexhyper/inc/appex_bootfast_checkpoints.h`
- `driver/appexhyper/appex_bootfast_vmexit.asm`
- `tests/native-backend/test_bootfast2_gate_closed.cpp`
- `tests/native-backend/test_bootfast2_vmcs_builder_offline.cpp`

Refactor:

- `driver/appexhyper/driver.c`: add only closed-by-default BOOTFAST-2 query/blocked IOCTLs first.
- `driver/appexhyper/build_driver.bat`: compile new files but do not copy a loadable `.sys` to `C:\APPEXTest`.
- `driver/appexhyper/inc/appexhyper.h`: add BOOTFAST-2 result structs and IOCTL constants.

Quarantine:

- `driver/appexhyper/appex_54j_runtime.c`
- `driver/appexhyper/inc/appex_54j_runtime.h`
- `tests/native-backend/test_54j_enabled.cpp`

## 2. Open Source Patterns To Use

Primary architecture:

- SimpleVisor per-CPU VMX lifecycle and host stack shape.

Copyable implementation patterns:

- HyperPlatform VMX availability checks, VMCS field typing, and per-processor callbacks.
- hvpp vCPU state machine and `load_vmxon/load_vmcs/setup_host/setup_guest/vmx_leave` separation.
- Hypervisor From Scratch VMCS validation checks.

## 3. Remove From Old 5.4

- 5.4J `FIRST_SAFE_RUNTIME1` runtime entry.
- Any test named `enabled` that opens `\\.\AppexHyper` and sends runtime IOCTLs.
- Any code path that calls 5.3 VMRESUME runtime from a new recovery phase.
- Any temporary gate with default `1`.
- Any hardblock with default `0`.

## 4. Preserve From Stable 5.3

- result ABI concepts for launch/resume counts;
- two-HLT lessons as documentation;
- cleanup invariants: VMXOFF before CR4.VMXE clear and before freeing VMXON/VMCS regions;
- ASM lessons about CR8/RFLAGS restore.

Do not call the 5.3 runtime directly from BOOTFAST-2.

## 5. CLOCK_WATCHDOG_TIMEOUT Avoidance

Mandatory:

- first runtime after rebase is VMXON/VMXOFF only;
- no VMRESUME in BOOTFAST-2 first runtime;
- no unbounded loops;
- no waits in VMX root;
- no pool allocation or DbgPrint from VMX root;
- checkpoint before and after each risky instruction;
- capture CPU, IRQL, CR0, CR4, RFLAGS, HOST_RSP, HOST_RIP, guest RIP/RSP/RFLAGS before VM-entry;
- fail closed if checkpoint sequence is stale;
- one cleanup owner.

## 6. Validation Without Skipping Too Far

Offline/user-mode first:

1. gate closed test;
2. struct layout test;
3. VMCS builder input validation test;
4. host stack bounds/canary test;
5. checkpoint ring test.

Authorized runtime order later:

1. VMXON/VMXOFF only;
2. VMXON + VMCLEAR + VMPTRLD + VMXOFF;
3. VMCS setup and readback + VMXOFF;
4. VMLAUNCH 1 HLT + VMXOFF;
5. only after that, a separate VMRESUME decision.

## 7. First Runtime After Rebase

Preferred first enabled runtime:

- CPU0 only;
- PASSIVE_LEVEL entry;
- set affinity to CPU0;
- allocate VMXON region;
- apply fixed CR bits;
- set CR4.VMXE;
- execute VMXON;
- immediately execute VMXOFF;
- clear CR4.VMXE;
- restore affinity;
- return result.

This can be followed by one additional BOOTFAST-2 runtime for VMCS setup only. VMLAUNCH belongs to BOOTFAST-3 unless the offline evidence is exceptionally strong.

## Commit Decision

Do not commit until the author reviews BOOTFAST-1 outputs and explicitly authorizes BOOTFAST-2 implementation.
