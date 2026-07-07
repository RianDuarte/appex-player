# BOOTFAST-3C RUNTIME1 Preflight

Phase: BOOTFAST-3C-RUNTIME1-PREFLIGHT
Status: PASS
Date: 2026-07-07

## Objective

Validate real CPU VMX capabilities, fixed bits, host state, and the BOOTFAST-3C minimal VMCS plan before any 3C VMLAUNCH.

This phase deliberately avoided VMLAUNCH, VMRESUME, VMREAD, VMWRITE, VMPTRLD, VMCS setup, Android boot, and payload execution.

## Initial State

- Branch: `safety/5.4-redesign-baseline`
- HEAD: `a4c9260 BOOTFAST-3C: add offline known-good minimal VMCS plan`
- Working tree initial: clean
- `APPEXHyper` initial: 1060, not installed
- `C:\APPEXTest\appexhyper.sys` initial: absent
- Test signing: ON
- `nointegritychecks`: ON
- `hypervisorlaunchtype`: Off
- Last minidump before: `070726-7687-01.dmp`, 2026-07-07 07:30
- `C:\Windows\MEMORY.DMP` before: absent

## Implementation

Created:

- `driver/appexhyper/inc/appex_bootfast_3c_runtime_preflight_result.h`
- `driver/appexhyper/inc/appex_bootfast_3c_runtime_preflight.h`
- `driver/appexhyper/appex_bootfast_3c_runtime_preflight.c`
- `tests/native-backend/test_bootfast3c_runtime_preflight.cpp`

Added IOCTL:

- `IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT`, function `0x8F4`

Added gates:

- `g_Bootfast3cAllowRuntimePreflight = 0`
- `g_Bootfast3cHardBlockRuntimePreflight = 1`

The enabled path opens these gates only inside the single IOCTL call and restores final state to allow=0/hardblock=1 before returning.

## ABI

The shared result struct uses `pack(4)`.

- Kernel size: 372
- User size: 372
- Critical offsets validated:
  - `HostCr0`: 156
  - `GuestCr0Desired`: 196
  - `Plan3cBuilt`: 276
  - `VmlaunchAttempted`: 316
  - `GateFinal`: 340
  - `Status`: 348

`--abi`: PASS.

## Source Audit

Focused source audit for the new 3C runtime preflight path passed. The new path does not contain executable calls for VMLAUNCH, VMRESUME, VMREAD, the quarantined `0x8F3` path, readback runtime, 4HLT, or 5.4J.

The broad requested grep over all of `driver/appexhyper` still reports legacy pre-3C source names and comments containing VMLAUNCH/VMREAD/VMRESUME. Those are pre-existing and not part of the new 3C preflight path.

`--source-audit`: PASS, `passed=27 failed=0`.

## Build And Signature

- Driver build: PASS
- Signed with certificate: `AppexHyperTest`
- Signature verify: PASS
- Signed artifact hash: `114F661689152749CC825ADF56430FB608BD3C78A2A730698B5B2FEE8EEC25B9`

## Blocked Result

`--blocked`: PASS, `passed=13 failed=0`.

Important values:

- `GateInitial=0`
- `HardBlockInitial=1`
- `Status=0xC0000022`
- `VmxonAttempted=0`
- `VmlaunchAttempted=0`
- `VmresumeAttempted=0`
- `VmreadAttempted=0`
- `CleanupCompleted=1`
- `GateFinal=0`
- `HardBlockFinal=1`

The blocked path did not collect sensitive MSRs and did not execute VMX.

## Enabled-Once Result

`--enabled-once`: PASS, `passed=33 failed=0`.

Enabled was executed exactly once.

Capabilities:

- `VmxBasicValid=1`
- `TrueControlsAvailable=1`
- `SecondaryControlsAvailable=1`
- `UnrestrictedGuestAvailable=1`
- `MsrVmxBasic=0x03DA050000000013`
- `MsrVmxPinbasedCtls=0x000000FF00000016`
- `MsrVmxProcbasedCtls=0xFFFBFFFE0401E172`
- `MsrVmxExitCtls=0xF77FFFFF00036DFF`
- `MsrVmxEntryCtls=0x0076FFFF000011FF`
- `MsrVmxProcbasedCtls2=0x075D7FFF00000000`

Fixed bits:

- `Cr0Fixed0=0x80000021`
- `Cr0Fixed1=0xFFFFFFFF`
- `Cr4Fixed0=0x2000`
- `Cr4Fixed1=0x1FF2FFF`

Host state:

- `HostCr0=0x80050033`
- `HostCr3=0x306CA8000`
- `HostCr4=0xB50EF8`
- `HostEfer=0xD01`
- `HostPat=0x7010600070106`

Guest plan:

- `GuestCr0Desired=0x80000021`
- `GuestCr0Final=0x80000021`
- `GuestCr3Final=0x100000`
- `GuestCr4Desired=0x20`
- `GuestCr4Final=0x2020`
- `GuestEferFinal=0`
- `GuestPatFinal=0x7040600070406`
- `GuestCr0FixedOk=1`
- `GuestCr4FixedOk=1`
- `GuestProtectedPagingOk=1`
- `GuestSegmentsPlanOk=1`
- `GuestTssPlanOk=1`
- `GuestControlsPlanOk=1`

Plan:

- `Plan3cBuilt=1`
- `Plan3cValid=1`
- `Plan3cFieldCount=75`
- `Plan3cGuestFields=45`
- `Plan3cHostFields=21`
- `Plan3cControlFields=9`

Runtime avoided:

- `VmxonAttempted=0`
- `VmxonSucceeded=0`
- `VmxoffAttempted=0`
- `VmxoffSucceeded=0`
- `VmlaunchAttempted=0`
- `VmresumeAttempted=0`
- `VmreadAttempted=0`

Cleanup:

- `CleanupCompleted=1`
- `ResourcesFreed=1`
- `GateFinal=0`
- `HardBlockFinal=1`

VMXON was not used because all required capability/fixed-bit/host-state validation was possible through MSR/CR reads only.

## Post-State

`--post-state`: PASS, `passed=13 failed=0`.

Final containment:

- `sc.exe stop APPEXHyper`: PASS
- `sc.exe delete APPEXHyper`: PASS
- `APPEXHyper` final: 1060
- `C:\APPEXTest\appexhyper.sys` final: absent
- Last minidump after: `070726-7687-01.dmp`, unchanged
- `C:\Windows\MEMORY.DMP` after: absent
- New BSOD/freeze: no
- New minidump: no

## Risks

- This phase did not prove VMLAUNCH. It only proved that the real capability/fixed-bit/host-state inputs are coherent enough for the 3C plan.
- Unrestricted guest is available, but 3C still remains on Protected32Paging until a separate decision changes guest mode.
- The future runtime must still write a real VMCS, install actual guest memory/TSS/page tables, and launch once only behind a new blocked gate.

## Next Phase

Proceed only after review/commit authorization to `BOOTFAST-3C-RUNTIME2-VMLAUNCH-1HLT`, with blocked-first, enabled-once, no VMRESUME, no broad readback, and strict containment.

