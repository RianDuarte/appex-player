# BOOTFAST-4D: APPEX-HyperPlatform Adapter Map

## Objective
Define how APPEXHyper will call HyperPlatform engine functions without editing upstream files. This is a design document only — no implementation in this phase.

## Principle
- **Upstream intact**: Never modify `third_party/hyperplatform/upstream/`
- **Adapter layer**: All APPEX-specific logic in `driver/appexhyper/`
- **Static calls**: APPEX calls upstream functions through wrappers, not inline
- **Offline only**: No runtime yet

## Adapter File Location (proposed)
```
driver/appexhyper/oss/hyperplatform_adapter/
├── hyperplatform_adapter.h      # Public interface
├── hyperplatform_adapter.cpp    # Implementation
├── hyperplatform_build.h        # Build-time constants (commit hash, etc.)
└── BUILD_README.md
```

or alternatively (simpler):
```
driver/appexhyper/appex_hyperplatform_engine.c   # Already exists as appex_vmx_engine.c
```

## Proposed Interface

### Initialization
```c
// Check if HyperPlatform is built and available (no load)
NTSTATUS AppexHpEngineCheckAvailable();

// Verify the upstream .sys hash matches expected
BOOLEAN AppexHpEngineVerifyIntegrity();

// Return build status info
VOID AppexHpEngineGetBuildInfo(AppexHpBuildInfo* info);
```

### Lifecycle (blocked — no runtime)
```c
// Prepare VMXON regions without executing VMXON
NTSTATUS AppexHpEnginePrepareVmxon();

// Execute VMXON on current processor
NTSTATUS AppexHpEngineVmxOn();

// Execute VMXOFF on current processor
VOID AppexHpEngineVmxOff();

// Full initialization chain (blocked until safe)
NTSTATUS AppexHpEngineInitialize();
```

### VMCS Management (planned)
```c
// Allocate and prepare VMCS region
NTSTATUS AppexHpEngineVmcsCreate();

// Set up guest/host state
NTSTATUS AppexHpEngineVmcsSetupGuest();
NTSTATUS AppexHpEngineVmcsSetupHost();
NTSTATUS AppexHpEngineVmcsSetupControls();
```

### VM-Exit (planned — study only)
```c
// Register custom VM-exit handler
VOID AppexHpEngineRegisterExitHandler(AppexHpExitHandler handler);

// Get last VM-exit details
VOID AppexHpEngineGetLastExit(AppexHpExitInfo* info);
```

### Unload/Cleanup
```c
// Full teardown (inverse of Initialize)
VOID AppexHpEngineTerminate();
```

## Wrapper Layer

### DriverEntry → AppexHpEnginePrepare
```
APPEX DriverEntry()
  └── AppexHpEngineCheckAvailable()
        └── Check third_party/hyperplatform/upstream/ exists
        └── Check build/hyperplatform-pure/HyperPlatform.sys exists
        └── Verify SHA256 matches known hash
        └── Return status: PRESENT+BUILT+VERIFIED or error
```

### DriverUnload → AppexHpEngineCleanup (if runtime was active)
```
APPEX DriverUnload()
  └── If AppexHpEngine was initialized:
        └── AppexHpEngineTerminate()
              └── Calls VmTermination() → __vmx_off per CPU
```

## Files That Already Exist

| File | Function | Status |
|---|---|---|
| `driver/appexhyper/inc/appex_vmx_engine.h` | Engine selection enum | ✅ Already includes `AppexVmxEngineHyperPlatform = 3` |
| `driver/appexhyper/appex_vmx_engine.c` | Engine selection + status | ✅ Already sets selected engine and context |
| `driver/appexhyper/inc/appexhyper.h` | `HyperPlatformLifecycleReviewed` | ✅ Already has field |
| `driver/appexhyper/appex_bootfast_vmx.c` | OSS scaffolding | ✅ Comments about HyperPlatform |
| `tests/native-backend/test_appex_vmx_engine_selection_offline.cpp` | Validates engine selection | ✅ PASS |

## Structs That Can Continue

```c
// Already in inc/appexhyper.h
typedef struct _APPEX_VMX_ENGINE_CONTEXT {
    UINT32 SelectedEngine;          // 3 = HyperPlatform
    UINT32 Blocked;                 // 1 = runtime blocked
    UINT32 Present;                 // 1 = upstream present
    UINT32 Integrated;              // 0 = not yet integrated
    UINT32 RuntimeEnabled;          // 0 = runtime disabled
    UINT32 BuildStatus;             // Build verification result
    UINT64 HyperPlatformLifecycleReviewed; // lifecycle audit
    // Future additions:
    UINT64 HyperPlatformBuildAvailable;    // new field
} APPEX_VMX_ENGINE_CONTEXT;
```

## Function Mapping: Upstream → APPEX

| Upstream Function | File | APPEX Wrapper | Notes |
|---|---|---|---|
| `DriverEntry` | driver.cpp | — | Not called; APPEX is primary driver |
| `DriverpDriverUnload` | driver.cpp | `AppexHpEngineTerminate` | Called from APPEX unload |
| `VmInitialization` | vm.cpp | `AppexHpEngineInitialize` | Full VMX init chain |
| `VmTermination` | vm.cpp | `AppexHpEngineTerminate` | Full VMX teardown |
| `VmxOn` (via `__vmx_on` + setup) | vm.cpp | — | Called internally by VmInitialization |
| `VmcsInitialization` | vm.cpp | — | Called internally |
| `VcpuInitialization` | vm.cpp | — | Called internally |
| `VmLaunch` | vm.cpp | — | Blocked (RuntimeEnabled=0) |
| `VmmVmExitHandler` | vmm.cpp | — | Blocked; study only |
| `EptHandleEptViolation` | ept.cpp | — | Study only |
| `PowerCallbackInitialization` | power_callback.cpp | — | Reuse for S3/S4 support |
| `HotplugCallbackInitialization` | hotplug_callback.cpp | — | Reuse for CPU hotplug |

## Things to Avoid from Legacy APPEX
- `appex_48c_open_source_guided.c`: Legacy manually-written VMX code → replaced by HyperPlatform
- `appex_51k_vm_lifecycle.c` through `appex_51v_entry0.c`: Legacy BOOTFAST VMX code → superseded
- `appex_bootfast_3c_runtime_1hlt.*`: Removed runtime → not coming back
- `0x8F3` / `0x8F5` runtime paths → permanently removed
- `AppexRuntime1HltEntry` / `VmcsReadback` legacy → documented and blocked

## Adapter Integration Phases

| Phase | What | Runtime? |
|---|---|---|
| **4D** (current) | Flow analysis, adapter design | No |
| **4E** | Create adapter scaffold files | No |
| **4F** | Compile adapter alongside HyperPlatform headers | No |
| **5A** | First adapter function: verify + report status | No |
| **5B** | Link adapter with HyperPlatform .obj files | No |
| **5C** | VMXON/VMXOFF from adapter (no guest) | Yes (gated) |
| **5D** | Full lifecycle from adapter | Yes (gated) |

## Safety Rules
- NEVER edit upstream files
- NEVER call VMXON from adapter until explicitly approved
- NEVER enable RuntimeEnabled = 1
- NEVER make legacy VMX paths active again
