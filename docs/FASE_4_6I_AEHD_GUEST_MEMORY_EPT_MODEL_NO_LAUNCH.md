# FASE 4.6I — AEHD-Inspired Guest Memory and EPT Model (No-Launch)

## Objective

Create a static guest memory slot model and EPT plan for APPEX Hyper,
inspired by the AEHD memory architecture, with *no VMX runtime executed*.
No Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17/VMXON/VMLAUNCH/VMRESUME
is executed during any query in this phase.

## Files Created or Modified

### New Modules

| File | Description |
|------|-------------|
| `driver/appexhyper/inc/appex_guest_memory.h` | Guest memory slot descriptor struct, flags, function declarations |
| `driver/appexhyper/appex_guest_memory.c` | Static 3-slot guest memory model (low mem, test code, future Android RAM) |
| `driver/appexhyper/inc/appex_ept.h` | EPT region/plan structs, function declarations |
| `driver/appexhyper/appex_ept.c` | Static EPT plan (4-level, WB, AD bits, single 4GB region) |
| `tests/native-backend/guest_memory_ept_model_no_launch_test.cpp` | 8-IOCTL validation + buffer size audit for 0x83A |

### Modified Files

| File | Change |
|------|--------|
| `driver/appexhyper/inc/appexhyper.h` | Added IOCTL 0x83A, `APPEX_GUEST_MEMORY_EPT_QUERY` struct (264 bytes), 15 flag defines |
| `driver/appexhyper/driver.c` | Added includes, wrapper, case 0x83A using `AppexGetBufferedOutput` |
| `driver/appexhyper/build_driver.bat` | Added `appex_guest_memory.c` and `appex_ept.c` |
| `driver/appexhyper/appexhyper.vcxproj` | Added `appex_guest_memory.c/.h` and `appex_ept.c/.h` |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Added 0x83A success (264B) and failure (1B, 0B) cases |

## Design

### Guest Memory Model (`appex_guest_memory.c/.h`)

Three static memory slots describing the planned guest physical layout:

| Slot | GPA Base | Size | Pages | Permissions | Description |
|------|----------|------|-------|-------------|-------------|
| 0 | `0x00000000` | 1 MB | 256 | R+W | Low memory placeholder |
| 1 | `0x00100000` | 8 MB | 2048 | R+W+X | Guest code/test region |
| 2 | `0x80000000` | 1 GB | 262144 | R+W+Dirty | Future Android RAM placeholder |

- **Slot capacity**: 512 (AEHD-inspired max, no actual allocation)
- **Total planned memory**: 1,009 MB (0x3F100000)
- No actual memory is allocated; this is a static description model only.

### EPT Plan (`appex_ept.c/.h`)

| Parameter | Value |
|-----------|-------|
| EPT levels | 4 (PML4) |
| Page walk length | 4 |
| Memory type | WB (6) |
| AD bits | Enabled (planned) |
| Execute-only | Not supported |
| Plan ready | 1 |
| EPT active | 0 |
| Regions | 1 (full 4GB space) |
| Page sizes | 4KB (2MB/1GB planned future) |

### IOCTL: 0x83A — `IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH`

- **Method**: `METHOD_BUFFERED`, `FILE_ANY_ACCESS`
- **Control code**: `0x002220E8`
- **Output struct**: `APPEX_GUEST_MEMORY_EPT_QUERY` (264 bytes)
- **Function**: Returns the static guest memory and EPT model with validation flags.

Key return fields:
- `Size` = 264
- `RuntimeExecuted` = 0, `VmxonExecuted` = 0, `VmlaunchExecuted` = 0
- `GuestMemorySlotCount` = 3, `GuestMemorySlotCapacity` = 512
- `EptRegionCount` = 1, `EptPlanReady` = 1, `EptActive` = 0
- `TotalPlannedGuestMemory` = 0x3F100000
- 11 flag bits set confirming reimplementation and no-launch status

### AEHD Origin

AEHD's memory model was analyzed from:
- `kvm_memory_slot` / `kvm_memslots` / `kvm_userspace_memory_region`
- `construct_eptp()` / `vmx_set_cr3()` / `tdp_page_fault()`
- PML (Page Modification Logging) and dirty tracking

**No AEHD source code was compiled.** All structs and constants are
APPEX-native reimplementations inspired by the AEHD design. MSR index
constants (IA32_VMX_EPT_VPID_CAP, EPTP bits) are non-copyrightable
industry-standard values from Intel SDM Vol. 3.

## Verification

All 8 no-launch tests PASS. Service STOPPED/DEMAND_START.

1. **guest_memory_ept_model_no_launch_test.exe** — PASS
   - Validates 7 preceding IOCTLs, then 0x83A with all flags and fields
   - Validates buffer-too-small failure at 1 byte and 0 bytes
2. **ioctl_buffer_audit_test.exe** — PASS
   - 0x83A success with 264 bytes, failure with 1 and 0 bytes
3. **vcpu_state_no_launch_test.exe** — PASS
4. **vmcs_plan_no_launch_test.exe** — PASS
5. **vmexit_path_no_launch_test.exe** — PASS
6. **stage0_clean_dry_run_no_launch_test.exe** — PASS
7. **aehd_import_model_no_launch_test.exe** — PASS
8. **cpuid_msr_model_no_launch_test.exe** — PASS

## Build Artifacts

- **Unsigned SHA256**: `1A55DB81C0A5E6AF85256A389C4C605EE6FAFD17FBFFFC9B68F1E01DEFE7B380`
- **Signed SHA256**: `E9B70C151D970F82F7FB04AB9E9EF84A0B7A72726587AC0B0B731CAEDD03BA04`
- **Build size**: 92,672 bytes (unsigned `.sys`)
- **Build timestamp**: 2026-06-22 17:54
- **PDB/MAP**: Copied to `C:\APPEXTest\symbols\`

## Service Final Status

```
STOPPED / DEMAND_START (manual start)
```

## Confirmation

✅ **No VMXON executed** during any test in 4.6I.  
✅ **No VMLAUNCH executed** during any test in 4.6I.  
✅ **No VMRESUME executed** during any test in 4.6I.  
✅ **No runtime (Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17)** executed.  
✅ All 8 no-launch tests PASS.  
✅ Driver STOPPED/DEMAND_START after completion.  

## License

AEHD is GPL v2.0. See `third_party/README.md` and the AEHD source at
`third_party/android-emulator-hypervisor-driver/` (commit
`84d47bedf13301d7ed73a8e46ca2576a96f3c64e`).

SPDX-License-Identifier: GPL-2.0
