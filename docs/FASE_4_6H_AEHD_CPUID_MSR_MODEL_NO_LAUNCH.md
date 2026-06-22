# FASE 4.6H — AEHD-Inspired CPUID and MSR Model Modules (No-Launch)

## Objective

Implement AEHD-inspired CPUID and MSR model modules for APPEX Hyper, exposing
the combined model via a new IOCTL (0x839) with *no VMX runtime executed*.
No Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17/VMXON/VMLAUNCH/VMRESUME
is executed during any query in this phase.

## Files Created or Modified

### New Modules

| File | Description |
|------|-------------|
| `driver/appexhyper/appex_cpuid.c` | CPUID model: 64-leaf table, 5-entry feature policy, helpers |
| `driver/appexhyper/appex_msr.c` | MSR model: 6 pass-through MSRs, 31 intercept MSRs, bitmap zone descriptors, helpers |
| `driver/appexhyper/inc/appex_cpuid.h` | CPUID leaf entry struct, feature policy struct, function declarations |
| `driver/appexhyper/inc/appex_msr.h` | 40+ hardware MSR index constants, MSR entry / bitmap zone structs, function declarations |
| `tests/native-backend/cpuid_msr_model_no_launch_test.cpp` | 7-IOCTL validation + buffer size audit for 0x839 |

### Modified Files

| File | Change |
|------|--------|
| `driver/appexhyper/inc/appexhyper.h` | Added IOCTL 0x839, `APPEX_CPUID_MSR_QUERY` struct (248 bytes), 12 flag defines |
| `driver/appexhyper/driver.c` | Added includes, inline wrapper, case 0x839 using `AppexGetBufferedOutput` |
| `driver/appexhyper/build_driver.bat` | Added `appex_cpuid.c` and `appex_msr.c` |
| `driver/appexhyper/appexhyper.vcxproj` | Added `appex_cpuid.c/.h` and `appex_msr.c/.h` |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Added 0x839 success (248B) and failure (1B, 0B) cases |

## Design

### CPUID Model (`appex_cpuid.c/.h`)

- **64 maximum leaves** (`APPEX_CPUID_MAX_LEAVES = 64`).
- **5-entry feature policy table** covering:
  - Leaf 1 (Feature Information, `EAX=1`)
  - Leaf 7 Subleaf 0 (Structured Extended Feature Flags)
  - Leaf 0xD Subleaf 0 (XCR0 Feature Flags)
  - Leaf 0x80000001 (Extended Feature Information)
- Each policy masks the host CPUID bits before exposing to the guest via a
  `FeatureAllowedMask` (bits that may be set) and `FeatureDisallowedMask`
  (bits that must be cleared). Model is pre-populated; no runtime CPUID
  intercepts are configured.

### MSR Model (`appex_msr.c/.h`)

- **40+ hardware MSR index constants** from Intel SDM Vol. 4 (non-copyrightable
  industry standard values), prefixed `APPEX_MSR_*`.
- **6 pass-through MSRs**: SYSENTER_CS, SYSENTER_ESP, SYSENTER_EIP,
  FS_BASE, GS_BASE, KERNEL_GS_BASE.
- **31 intercept MSRs**: VMX controls (VMX_BASIC through VPID),
  EFER, PAT, MTRR (physbase/physmask), Feature Control, APIC Base.
- **4-zone MSR bitmap descriptors**: read-passthrough, write-passthrough,
  read-intercept, write-intercept zones, each with offset and count.
  No actual MSR bitmap is allocated (no-launch mode).
- **`MSR_BITMAP_PLAN_READY` flag** indicates the MSR bitmap plan is defined
  but not loaded.

### IOCTL: 0x839 — `IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH`

- **Method**: `METHOD_BUFFERED`, `FILE_ANY_ACCESS`
- **Control code**: `0x002220E4`
- **Output struct**: `APPEX_CPUID_MSR_QUERY` (248 bytes)
- **Function**: Returns the static CPUID and MSR model data with validation
  flags confirming no VMX runtime was executed.

| Field | Type | Description |
|-------|------|-------------|
| `Size` | `UINT32` | 248 |
| `RuntimeExecuted` | `UINT32` | Always 0 (no VMXON/VMLAUNCH/VMRESUME) |
| `VmxonExecuted` | `UINT32` | Always 0 |
| `VmlaunchExecuted` | `UINT32` | Always 0 |
| `Flags` | `UINT64` | 12 flag bits |
| `CpuidLeafCount` | `UINT32` | 64 |
| `CpuidFeaturePolicyVersion` | `UINT32` | 1 |
| `MsrModelCount` | `UINT32` | 37 (6 passthrough + 31 intercept) |
| `MsrBitmapPlanReady` | `UINT32` | 1 |
| `ReferenceCommit` | `char[64]` | AEHD commit `84d47bed` |
| `License` | `char[64]` | `"GPL-2.0"` |
| `Origin` | `char[64]` | `"Reimplemented from AEHD-inspired design; no code copied"` |

### Flags (`APPEX_CPUID_MSR_QUERY.Flags`)

| Flag | Bit | Meaning |
|------|-----|---------|
| `NO_RUNTIME_EXECUTED` | 0 | No VMX instructions executed |
| `NO_VMXON_EXECUTED` | 1 | No VMXON executed |
| `NO_VMLAUNCH_EXECUTED` | 2 | No VMLAUNCH executed |
| `APPEX_IS_PRIMARY` | 3 | APPEX Hyper is the primary hypervisor model |
| `ATTRIBUTION_PRESERVED` | 4 | AEHD attribution preserved in documentation |
| `REIMPLEMENTED_NOT_COPIED` | 5 | Code is reimplementation (not copied from AEHD) |
| `AEHD_INSPIRED_CPUID_MODEL` | 6 | CPUID model is AEHD-inspired |
| `AEHD_INSPIRED_MSR_MODEL` | 7 | MSR model is AEHD-inspired |
| `CPUID_MODEL_READY` | 8 | CPUID model is populated and ready |
| `MSR_MODEL_READY` | 9 | MSR model is populated and ready |
| `MSR_BITMAP_PLAN_READY` | 10 | MSR bitmap zones are defined (not loaded) |
| (reserved) | 11 | Reserved |

## Key Decisions

- **AEHD code not compiled**: CPUID/MSR models are APPEX-native reimplementations
  inspired by AEHD design. Only hardware constants (MSR indices, CPUID leaf
  numbers) are shared — these are non-copyrightable industry standards.
- **`Origin` field + `REIMPLEMENTED_NOT_COPIED` flag**: Explicit statement that
  code is reimplemented, not copied from AEHD.
- **`AppexGetBufferedOutput`**: IOCTL handler uses the standard buffer-validation
  helper (same pattern as all other no-launch IOCTLs), eliminating the
  `STATUS_BUFFER_TOO_SMALL` bug from an earlier inline version that skipped
  the helper and then zeroed the output before the wrapper's Size check.
- **No MSR bitmap allocation**: In no-launch mode, the MSR bitmap zones are
  described but no phantom/virtual/physical allocation is performed.

## Verification

All 7 no-launch tests pass with driver STOPPED/DEMAND_START after test
completion:

1. **vcpu_state_no_launch_test.exe** — PASS
2. **vmcs_plan_no_launch_test.exe** — PASS
3. **vmexit_path_no_launch_test.exe** — PASS
4. **stage0_clean_dry_run_no_launch_test.exe** — PASS
5. **aehd_import_model_no_launch_test.exe** — PASS
6. **cpuid_msr_model_no_launch_test.exe** — PASS
   - Validates GET_VERSION, CAPABILITIES, VCPU_STATE, VMCS_PLAN, VMEXIT_PATH,
     AEHD_IMPORT, then CPUID_MSR query with all 12 flags verified
   - Validates buffer-too-small failure at 1 byte and 0 bytes
7. **ioctl_buffer_audit_test.exe** — PASS
   - Success case: 0x839 with 248-byte buffer returns 248 bytes
   - Failure cases: 1-byte and 0-byte buffers return ERROR_INSUFFICIENT_BUFFER

## SHA256 Checksums

- **Unsigned build**: `2FACD19EA187E2845E45B682E0A3A4A95E826655FC09F5D008BF99F27430C69E`
- **Signed binary**:  `5816308F92806F921B875AF0A499D5B73296F038C111039EF32FD41991784B1B`
- **Build size**: 92,160 bytes (unsigned)

## License

AEHD is GPL v2.0. See `third_party/README.md` and the AEHD source at
`third_party/android-emulator-hypervisor-driver/` (commit
`84d47bedf13301d7ed73a8e46ca2576a96f3c64e`).

SPDX-License-Identifier: GPL-2.0
