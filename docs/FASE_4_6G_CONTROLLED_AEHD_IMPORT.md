# Fase 4.6G: Controlled AEHD Import (No-Launch Model)

## Goal
Clone and adapt the Google Android Emulator Hypervisor Driver (AEHD) component model
into APPEX's no-launch architecture without importing AEHD runtime code.

## Source
- URL: `https://github.com/google/android-emulator-hypervisor-driver`
- Commit: `84d47bedf13301d7ed73a8e46ca2576a96f3c64e` (2025-11-12)
- License: GPL v2 (`third_party/README.md`)

## Architecture
- AEHD source is **frozen** in `third_party/` — no file is compiled into APPEX.
- APPEX provides an **adapted** model: structs are APPEX-native, not copied.
- The `AppexQueryAehdImportModelNoLaunch` IOCTL (0x838) reports what *would* be
  available if AEHD's KVM-like model were active under APPEX.

### Adapted AEHD Concepts
| AEHD/KVM Concept       | APPEX Adaptation                  | APPEX Equivalent                     |
|------------------------|-----------------------------------|--------------------------------------|
| `struct kvm`           | `APPEX_AEHD_VM_MODEL`             | `VmxCore` (per-CPU state array)      |
| `struct kvm_vcpu`      | `APPEX_AEHD_VCPU_MODEL`           | `APPEX_VMX_PROC_STATE` (per-CPU)     |
| `struct kvm_memory_slot`| `APPEX_AEHD_MEM_SLOT_MODEL`      | Not yet implemented                  |
| `kvm_run`              | `APPEX_AEHD_RUN_MODEL`            | `APPEX_VMLAUNCH_RESULT` (partial)    |
| `kvm_x86_ops`          | Dispatch via VMCS plan query      | `AppexVmcsQueryPlanNoLaunch`         |

### NOT Imported
- AEHD's `vmx_vmexit.c` / `vmx_entry.S` — APPEX has its own VM-exit stub.
- AEHD's EPT / nested paging — out of scope.
- AEHD's device emulation (KVM ioreq, etc.).
- AEHD's `kvm_main.c` VCPU run loop — APPEX uses `AppexVmlaunchSafe`.

## IOCTL Interface

### `IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH` (0x838)
- Method: `METHOD_BUFFERED`, output only
- Output buffer: `APPEX_AEHD_IMPORT_QUERY` (224 bytes)
- Validated fields:
  - `RuntimeExecuted == 0` (no-launch invariant)
  - `VmxonExecuted == 0`
  - `VmlaunchExecuted == 0`
  - `Flags & APPEX_AEHD_IMPORT_FLAG_NO_RUNTIME_EXECUTED`
  - `Flags & APPEX_AEHD_IMPORT_FLAG_NO_VMXON_EXECUTED`
  - `Flags & APPEX_AEHD_IMPORT_FLAG_NO_VMLAUNCH_EXECUTED`
  - `Flags & APPEX_AEHD_IMPORT_FLAG_APPEX_IS_PRIMARY`
  - `Flags & APPEX_AEHD_IMPORT_FLAG_ATTRIBUTION_PRESERVED`
  - `VmModelExists != 0`, `VcpuModelExists != 0`
  - `ReferenceCommit == "84d47bedf13301d7ed73a8e46ca2576a96f3c64e"`
  - `License == "GPL-2.0"`
  - `AehdMaxVcpus == 288`, `AehdMaxMemorySlots == 512`, `AehdMaxVcpuId == 1023`

## Files Changed/Created
| File | Action |
|------|--------|
| `third_party/android-emulator-hypervisor-driver/` | NEW (frozen AEHD repo) |
| `third_party/README.md` | NEW (license/attribution) |
| `driver/appexhyper/inc/appex_aehd_adapter.h` | NEW (adapted structs) |
| `driver/appexhyper/appex_aehd_adapter.c` | NEW (import query impl) |
| `driver/appexhyper/inc/appexhyper.h` | UPDATED (IOCTL 0x838, `APPEX_AEHD_IMPORT_QUERY`, flags) |
| `driver/appexhyper/driver.c` | UPDATED (include, wrapper, case 0x838) |
| `driver/appexhyper/build_driver.bat` | UPDATED (appex_aehd_adapter.c) |
| `driver/appexhyper/appexhyper.vcxproj` | UPDATED (appex_aehd_adapter.c/.h) |
| `tests/native-backend/aehd_import_model_no_launch_test.cpp` | NEW |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | UPDATED (0x838 audit) |
| `docs/FASE_4_6G_CONTROLLED_AEHD_IMPORT.md` | NEW (this file) |

## Test Results (2026-06-22)
6/6 no-launch tests PASS:
1. `vcpu_state_no_launch_test`     — PASS (DriverStatus=0, AnyVmxOn=0, AnyLaunched=0)
2. `vmcs_plan_no_launch_test`      — PASS (NoLaunchExecuted=1, Contro‗lsPass=1)
3. `vmexit_path_no_launch_test`    — PASS (Flags=0x1CFE)
4. `stage0_clean_dry_run_no_launch_test` — PASS (RuntimeExecuted=0, FailureMask=0x3)
5. `aehd_import_model_no_launch_test` — PASS (all invariants validated)
6. `ioctl_buffer_audit_test`       — PASS (all success/failure cases OK)

## Post-Test State
- Driver: **STOPPED** / **DEMAND_START**
- SHA256: `67594AE45CEEC00AB26874379D7216893DC3CF335252D1544DF5605747D7F723`
- No VMLAUNCH, VMRESUME, or VMXON executed in any phase.

## Audit Trail
- AEHD commit: `84d47bedf13301d7ed73a8e46ca2576a96f3c64e`
- License string embedded in query struct: `GPL-2.0`
- Attribution flag (`APPEX_AEHD_IMPORT_FLAG_ATTRIBUTION_PRESERVED`) set in every response.
