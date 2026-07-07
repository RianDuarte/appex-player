# BOOTFAST-4-OSS-ENGINE-GRAFT-CLOSE1

## Scope
Pre-commit closure review for BOOTFAST-4 OSS scaffold with strict safety constraints:
- DO NOT load broken APPEX runtime.
- DO NOT execute VMXON/VMLAUNCH/VMREAD/VMRESUME from current APPEX runtime path.
- DO NOT auto-commit.

## Evidence Collected

### 1) Containment State
- `sc.exe query APPEXHyper` -> 1060 (service not installed).
- `C:\APPEXTest` contains quarantined binaries (e.g. `appexhyper.sys.BROKEN_AFTER_3C_RUNTIME2_FREEZE`), no active runtime load action performed.

### 2) Dirty Working Tree Snapshot
- Modified:
  - `driver/appexhyper/build_driver.bat`
  - `driver/appexhyper/driver.c`
  - `driver/appexhyper/inc/appexhyper.h`
- Untracked (selected):
  - OSS scaffold/docs/tests:
    - `driver/appexhyper/appex_vmx_engine.c`
    - `driver/appexhyper/inc/appex_vmx_engine.h`
    - `tests/native-backend/test_appex_vmx_engine_selection_offline.cpp`
    - `third_party/hyperplatform/{LICENSE,README_APPEX_IMPORT.md,SOURCE_INFO.md}`
    - `docs/bootfast/BOOTFAST-3C-runtime2-freeze-containment.md`
    - `docs/bootfast/BOOTFAST-4-legacy-vmx-core-freeze.md`
    - `docs/bootfast/BOOTFAST-4-oss-engine-selection.md`
    - `docs/bootfast/BOOTFAST-4-hyperplatform-pure-build-plan.md`
    - `docs/bootfast/BOOTFAST-4-oss-graft-roadmap.md`
  - Legacy/runtime-risk files also present (must stay excluded):
    - `driver/appexhyper/appex_bootfast_3c_runtime_1hlt.c`
    - `driver/appexhyper/inc/appex_bootfast_3c_runtime_1hlt.h`
    - `driver/appexhyper/inc/appex_bootfast_3c_runtime_1hlt_result.h`
    - `tests/native-backend/test_bootfast3c_runtime_1hlt.cpp`

### 3) Risk Grep (requested)
Commands run over `driver/appexhyper` and `tests/native-backend`:
- Pattern set #1: `0x8F3|VmcsReadback|g_Bootfast3b2AllowVmcsReadback|g_Bootfast3b2HardBlockVmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce`
- Pattern set #2: `0x8F5|Runtime1Hlt|runtime_1hlt|g_Bootfast3cAllowRuntime1Hlt|g_Bootfast3cHardBlockRuntime1Hlt|__vmx_vmlaunch|__vmx_vmresume|__vmx_vmread`

Findings:
- Pattern #1 produced expected historical/readback references in legacy files and tests.
- Pattern #2 produced many VMX intrinsic references in existing legacy runtime/test paths.
- New/changed scaffold adapter files (`appex_vmx_engine.c/.h`) are free of forbidden VMX tokens and `0x8F3`.

## Delta Review (tracked modifications)

### A) `driver/appexhyper/build_driver.bat`
- Contains mixed content:
  - SAFE addition: compile/move/link of `appex_vmx_engine.c`.
  - UNSAFE addition in same file: compile/move/link of `appex_bootfast_3c_runtime_1hlt.c`.
- Classification: **CAUTION (mixed)**.

### B) `driver/appexhyper/driver.c`
- Contains mixed content:
  - SAFE addition: include `appex_vmx_engine.h` and `AppexVmxEngineInitializeOffline()` in `DriverEntry`.
  - UNSAFE runtime path addition: include `appex_bootfast_3c_runtime_1hlt.h` and new IOCTL dispatch case `IOCTL_APPEX_BOOTFAST_3C_RUNTIME_1HLT` calling `AppexBootfast3cRuntime1HltHandleIoctl`.
- Classification: **CAUTION (mixed, runtime-adjacent)**.

### C) `driver/appexhyper/inc/appexhyper.h`
- Adds `IOCTL_APPEX_BOOTFAST_3C_RUNTIME_1HLT` with code `0x8F5`.
- Classification: **DISALLOWED for OSS scaffold commit**.

## Commit Scope Classification (A/B/C)

### A - SAFE (scaffold-only, commit-candidate)
- `driver/appexhyper/appex_vmx_engine.c`
- `driver/appexhyper/inc/appex_vmx_engine.h`
- `tests/native-backend/test_appex_vmx_engine_selection_offline.cpp`
- `third_party/hyperplatform/LICENSE`
- `third_party/hyperplatform/README_APPEX_IMPORT.md`
- `third_party/hyperplatform/SOURCE_INFO.md`
- `docs/bootfast/BOOTFAST-3C-runtime2-freeze-containment.md`
- `docs/bootfast/BOOTFAST-4-legacy-vmx-core-freeze.md`
- `docs/bootfast/BOOTFAST-4-oss-engine-selection.md`
- `docs/bootfast/BOOTFAST-4-hyperplatform-pure-build-plan.md`
- `docs/bootfast/BOOTFAST-4-oss-graft-roadmap.md`

### B - CAUTION (mixed files, split required before any commit)
- `driver/appexhyper/build_driver.bat`
- `driver/appexhyper/driver.c`

### C - DISALLOWED (must stay out of OSS scaffold commit)
- `driver/appexhyper/inc/appexhyper.h` (contains new runtime IOCTL 0x8F5)
- `driver/appexhyper/appex_bootfast_3c_runtime_1hlt.c`
- `driver/appexhyper/inc/appex_bootfast_3c_runtime_1hlt.h`
- `driver/appexhyper/inc/appex_bootfast_3c_runtime_1hlt_result.h`
- `tests/native-backend/test_bootfast3c_runtime_1hlt.cpp`
- Any binary/runtime artifact or command that would load/start APPEXHyper.

## Verification

### Offline Build
- `driver/appexhyper/build_driver.bat` completed with warnings and produced:
  - `driver/appexhyper/build/appexhyper.sys`
- No service load/start executed.

### Offline Test
- Built `tests/native-backend/test_appex_vmx_engine_selection_offline.cpp`.
- Executed from `build/native-backend` working directory:
  - `test_appex_vmx_engine_selection_offline.exe --full`
  - Output: `PASS`

## Closure Decision
**Decisao de commit: NAO, aguardar autorizacao.**

Reason:
- Current tracked changes include mixed and disallowed runtime-adjacent deltas (`driver.c`, `build_driver.bat`, `inc/appexhyper.h`) that violate strict scaffold-only commit boundaries.
- A clean split is required before proposing any commit.
