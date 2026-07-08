# BOOTFAST-4F: HyperPlatform Bridge Offline

## Objective
Create the bridge interface between APPEX and HyperPlatform with strategy documentation and offline status.

## Files Created

| File | Role |
|---|---|
| `driver/appexhyper/inc/appex_hyperplatform_bridge.h` | Bridge interface (compiled status, strategy) |
| `driver/appexhyper/oss/hyperplatform_adapter/appex_hyperplatform_bridge.c` | Bridge implementation (offline stubs) |
| `tests/native-backend/test_appex_hyperplatform_bridge_offline.cpp` | Bridge test |

## Files Modified

| File | Change |
|---|---|
| `driver/appexhyper/build_driver.bat` | Added `appex_hyperplatform_bridge.c` compilation, move, link |

## Bridge Values

| Function | Expected | Actual | Status |
|---|---|---|---|
| `AppexHyperPlatformBridgeIsCompiled()` | 1 | 1 | PASS |
| `AppexHyperPlatformBridgeRuntimeLinked()` | 0 | 0 | PASS |
| `AppexHyperPlatformBridgeCanCallVmxon()` | 0 | 0 | PASS |
| `AppexHyperPlatformBridgeCanCallVmlaunch()` | 0 | 0 | PASS |
| `AppexHyperPlatformBridgeGetPlannedStrategy()` | C (3) | 3 | PASS |

## Strategy Selection

**Recommended: Strategy C — Subset Compilation Outside Upstream**
- Keep `third_party/hyperplatform/upstream/` intact
- Selectively compile safe source files (no asm.h, no driver.cpp, no vmm.cpp, no x64.asm)
- APPEX controls compilation flags and include paths
- Runtime paths excluded at compile time

## Build/Test Results

| Test | Result |
|---|---|
| APPEX driver build | PASS (499,200 bytes) |
| Bridge test `--full` | PASS |
| Adapter test `--full` | PASS |
| Engine selection test `--full` | PASS |

## Source Audit
- Bridge files: zero executable VMX references ✅
- Adapter files: only struct field names documenting blocked state ✅
- No `0x8F3` or `0x8F5` in executable paths ✅
- No `Runtime1Hlt` or `runtime_1hlt` in executable paths ✅
