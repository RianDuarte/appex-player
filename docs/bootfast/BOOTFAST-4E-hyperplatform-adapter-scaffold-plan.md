# BOOTFAST-4E: HyperPlatform Adapter Scaffold Plan

## Objective
Create the APPEX-HyperPlatform adapter scaffold files. Still NO runtime, NO driver load, NO VMXON.

## Scope
- Create adapter header and implementation files in `driver/appexhyper/`
- Compile adapter alongside APPEX (no runtime calls)
- Keep upstream intact
- Adapter reports status: "upstream present, build available, integration ready"

## What Will Be Created

### Files
```
driver/appexhyper/inc/appex_hyperplatform_adapter.h    ← Interface declarations
driver/appexhyper/appex_hyperplatform_adapter.cpp       ← Implementation
```

### Content (design only — refined in 4E)

```c
// appex_hyperplatform_adapter.h
#pragma once
#include <ntddk.h>

//
// Build-time constants from SOURCE_INFO.md
//
#define APPEX_HP_UPSTREAM_COMMIT    "d8bbb21"
#define APPEX_HP_UPSTREAM_URL       "https://github.com/tandasat/HyperPlatform"
#define APPEX_HP_EXPECTED_SHA256    "9f05c748ae4c623b57b3aeff198512f7b5e76e1964303deb18cde1497a15328c"

//
// Adapter status
//
typedef enum _APPEX_HP_ADAPTER_STATE {
    AppexHpAdapterNotPresent = 0,
    AppexHpAdapterUpstreamFound,
    AppexHpAdapterBuildAvailable,
    AppexHpAdapterVerified,
    AppexHpAdapterInitializing,
    AppexHpAdapterReady,
    AppexHpAdapterRuntimeActive,
    AppexHpAdapterRuntimeBlocked,
    AppexHpAdapterError
} APPEX_HP_ADAPTER_STATE;

//
// Status query (safe — no hardware access)
//
NTSTATUS AppexHpQueryAdapterState(APPEX_HP_ADAPTER_STATE* state);
NTSTATUS AppexHpQueryBuildInfo(PAPPEX_HP_BUILD_INFO info);

//
// Initialization (prepares data structures — NO VMXON)
//
NTSTATUS AppexHpPrepareOffline();
VOID AppexHpCleanupOffline();
```

### Change to build_driver.bat
- Add `appex_hyperplatform_adapter.c` to the compilation list (if needed)
- Add include path for HyperPlatform headers: `/I"third_party/hyperplatform/upstream/HyperPlatform"`

## What Will NOT Be Done
- NO runtime function calls
- NO VMXON/VMXOFF/VMLAUNCH/VMRESUME/VMREAD/VMWRITE
- NO upstream modifications
- NO service creation
- NO driver load

## Safety Checks
- Adapter functions that would call runtime must be marked BLOCKED
- Compile-time assertion that runtime calls are disabled via `#if 0` or `RuntimeEnabled()` gate
- Code review to ensure no VMX instructions present

## Files That Will NOT Be Modified
- `third_party/hyperplatform/upstream/` — untouched
- `driver/appexhyper/driver.c` — not yet (will add adapter calls in later phase)
- `driver/appexhyper/appex_vmx_engine.c` — may update status fields

## Dependencies
- HyperPlatform headers (`asm.h`, `common.h`, `vm.h`, `vmm.h`, `ia32_type.h`)
- APPEX `inc/appex_vmx_engine.h`

## Build Verification
After creating the adapter:
```
cd driver/appexhyper
.\build_driver.bat        → must pass
cd tests\native-backend
cl test_appex_vmx_engine_selection_offline.cpp /Fe:test.exe
test.exe --full           → must PASS
```

## Risk
- Adding HyperPlatform headers may cause macro/type conflicts with APPEX `appex_ref_*.h` headers
- APPEX already defines some IA32 MSR/VMCS constants that may collide
- Resolution: adapter includes HyperPlatform headers in a separate compilation unit, not in the main driver.c

## Next After 4E
BOOTFAST-4F: Compile adapter alongside HyperPlatform headers, verify no conflicts, still no runtime.
