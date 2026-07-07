# BOOTFAST-3C Known-Good Minimal VMCS1

Phase: BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1
Status: offline implementation

## Objective

Create a new 3C path with a known-good minimal VMCS plan, using established HyperPlatform/hvpp-style architecture without executing VMX.

## Why 3C Exists

3B2 reached VM-entry error 7 and the readback investigation caused a hard freeze that required a forced reboot. The 3B2 readback path was quarantined. 3C is the clean replacement path: smaller field set, offline validation first, and no runtime side effects in this phase.

## Implementation

Created:

- `driver/appexhyper/inc/appex_bootfast_3c_minimal_vmcs.h`
- `driver/appexhyper/appex_bootfast_3c_minimal_vmcs.c`
- `tests/native-backend/test_bootfast3c_minimal_vmcs_offline.cpp`

The module exposes only offline functions:

- `AppexBootfast3cBuildKnownGoodMinimalVmcsPlan`
- `AppexBootfast3cValidateKnownGoodMinimalVmcsPlan`
- `AppexBootfast3cAuditAgainstKnownGoodReferences`

No IOCTL was added.

## Guest Mode

Selected: `Protected32Paging`.

Reason: unrestricted guest is attractive but not safely provable in this phase without runtime capability reads. The 3C plan therefore uses protected 32-bit paging with explicit CR0/CR4/EFER/segment/TSS validation.

## Minimal Fields

The offline plan contains 75 fields:

- Guest fields: 45
- Control fields: 9
- Host fields: 21

The field table is documented in `BOOTFAST-3C-minimal-vmcs-field-plan.md`.

## Reference Comparison

The HyperPlatform/hvpp comparison is documented in `BOOTFAST-3C-known-good-reference-comparison.md`.

The reused architecture is the pattern, not copied code: capability/fixed-bit discipline, explicit VMCS field setup, controlled launch, and strict cleanup.

## Tests

Offline test modes:

- `--build-plan`
- `--validate-plan`
- `--reference-audit`
- `--reject-bad-cr0`
- `--reject-bad-cr4`
- `--reject-bad-segments`
- `--reject-bad-tr`
- `--reject-bad-efer`
- `--reject-bad-controls`
- `--source-audit`
- `--full`

The source audit checks the new 3C header/source for VMX instructions, service start text, driver IOCTL runtime text, and quarantined readback tokens.

Verification result for this phase:

- 3C compile: PASS.
- 3C `--full`: PASS, `passed=42 failed=0`.
- 3B2 ABI layout offline: PASS, `passed=14 failed=0`.
- 3B2 VMCS audit offline: PASS, `passed=30 failed=0`.
- Source audit for the new 3C path: PASS.
- Focused grep for the quarantined 3B2 readback path and 0x8F3 in driver/tests: PASS, zero matches.
- Broad legacy `VmcsReadback` names still exist in committed 51x-era files; they are pre-existing and not part of the new 3C path.

## Build

`build_driver.bat` now compiles and links `appex_bootfast_3c_minimal_vmcs.c` into the local offline driver artifact.

No signing, deployment, service creation, or driver load is part of this phase.

Build result for this phase: PASS. The local offline artifact was generated at `driver/appexhyper/build/appexhyper.sys` with size 495104 bytes. It was not copied to `C:\APPEXTest`.

Safety state after verification:

- `APPEXHyper`: 1060, service not installed.
- `C:\APPEXTest\appexhyper.sys`: absent.
- Latest minidump remains `070726-7687-01.dmp` from 2026-07-07 07:30.
- `C:\Windows\MEMORY.DMP`: absent.

## Risks

- Host state values are placeholders and must be replaced with real current-CPU values in a future runtime phase.
- Control values still need real allowed-mask adjustment before launch.
- Protected32Paging is intentionally conservative; it may still need guest paging/TSS refinement before a runtime attempt.
- Unrestricted guest remains pending until capabilities are safely proven.

## Next Phase

BOOTFAST-3C-RUNTIME1 should be a separate future phase with a blocked enabled-once gate and one launch attempt only after offline review.
