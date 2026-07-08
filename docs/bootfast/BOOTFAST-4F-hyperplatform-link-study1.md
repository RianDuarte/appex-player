# BOOTFAST-4F: HyperPlatform Link Study 1

## Objective
Study safe linking strategies for HyperPlatform components into APPEXHyper without runtime activation.

## Object/Symbol Analysis

### Source Files and Dependencies

| File | Key Symbols | Dependencies | Safe to Link? |
|---|---|---|---|
| `driver.cpp` | `DriverEntry`, `DriverpDriverUnload`, `DriverpIsSuppoetedOS` | `GlobalObject`, `Perf`, `Util`, `Power`, `Hotplug`, `Vm` | NO — conflicts with APPEX DriverEntry |
| `vm.cpp` | `VmInitialization`, `VmTermination`, `VmcsInitialization`, `VcpuInitialization`, `VmLaunch` | `util`, `ept`, `vmm.h`, `asm.h` | CONDITIONAL — gated |
| `vmm.cpp` | `VmmVmExitHandler`, `VmmVmCallHandler`, all exit handlers | `vm.h`, `util`, `ept`, `asm.h` | NO — VM-exit assembly path |
| `ept.cpp` | `EptInitialization`, `EptHandleEptViolation`, `EptGetEptPtEntry` | `vm.h`, `util`, `ia32_type.h` | CONDITIONAL — useful for EPT setup |
| `util.cpp` | `UtilVmRead`, `UtilVmWrite`, `UtilPaFromVa`, MSR functions | `ia32_type.h`, `common.h` | CONDITIONAL — no runtime calls needed |
| `log.cpp` | `LogInitialization`, `LogTermination`, `DbgPrint` wrappers | `common.h` | CONDITIONAL — optional |
| `global_object.cpp` | `GlobalObjectInitialization`, smart pointer management | `common.h` | CONDITIONAL |
| `kernel_stl.cpp` | Kernel STL polyfill (`new`, `delete`) | `common.h` | CONDITIONAL — if C++17 STL used |
| `hotplug_callback.cpp` | CPU hotplug registration | `common.h`, `vm.h` | CONDITIONAL |
| `power_callback.cpp` | S3/S4 power callbacks | `common.h`, `vm.h` | CONDITIONAL |
| `performance.cpp` | ETW performance counters | `common.h` | NO — unnecessary for APPEX |
| `asm.h` | `__vmx_vmlaunch`, `__vmx_on`, `__vmx_off`, `__vmx_vmread`, `__vmx_vmwrite`, `__vmx_vmresume` | Inline assembly | NO — contains executable VMX |
| `x64.asm` | `AsmVmExitHandler`, `AsmInvept`, VM-entry/exit ASM | (MASM) | NO — VMX execution path |

### Compiled .sys Analysis

**Imports (all from ntoskrnl.exe):**
- Memory: `ExAllocatePoolWithTag`, `ExFreePoolWithTag`, `MmAllocateContiguousMemory`, `MmFreeContiguousMemory`
- IRQL: `KeRaiseIrqlToDpcLevel`, `KeLowerIrql`, `KeGetCurrentIrql`, `KfRaiseIrql`
- Processor: `KeRegisterProcessorChangeCallback`, `KeDeregisterProcessorChangeCallback`, `KeGetCurrentProcessorNumberEx`
- Synchronization: spinlocks, resources
- I/O: `ZwCreateFile`, `ZwWriteFile`, `ZwClose` (logging)
- Debug: `DbgPrintEx`, `KdDebuggerNotPresent`
- Other: `KeBugCheckEx`, `RtlGetVersion`, `_vsnprintf`, `strlen`

**No exports** — HyperPlatform exposes no public symbols.

**No hal.lib imports** — linked but unused in this build.

## Link Strategies

### Strategy A — Full Static Link ⛔ HIGH RISK
Link all HyperPlatform .obj files into APPEX.
- **Problem:** `DriverEntry` and `DriverUnload` conflict with APPEX
- **Problem:** Log, perf, and global initialization duplicated
- **Problem:** ASM file with VMLAUNCH/VMRESUME paths included
- **Assessment:** Not recommended

### Strategy B — Copy Core with Credit ⚠️ MEDIUM RISK
Copy selected HyperPlatform source into APPEX tree with MIT license credit.
- **Benefit:** Full control over compilation
- **Risk:** Divergence from upstream; must track changes
- **Requirement:** LICENSE/NOTICE file with MIT copyright
- **Assessment:** Viable fallback

### Strategy C — Subset Compilation Outside Upstream ✅ RECOMMENDED
Compile selected HyperPlatform source files as part of APPEX build, keeping upstream intact.
- **Benefit:** Upstream preserved; no file copying
- **Benefit:** Selective compilation excludes VMX runtime paths
- **Requirement:** Resolve symbol conflicts (mostly `ia32_type.h` and MSR constants)
- **Assessment:** **RECOMMENDED**

### Strategy D — Separate Driver ❌ NOT RECOMMENDED
Keep HyperPlatform as standalone .sys with inter-driver communication.
- **Risk:** Two-driver management, signing, load order
- **Risk:** Complex IPC via VMCALL
- **Assessment:** Premature for current phase

## Recommended Strategy: C

### Implementation Plan

1. **Create APPEX-side include path** to `third_party/hyperplatform/upstream/HyperPlatform/`
2. **Select safe source files** for initial compilation:
   - `ia32_type.h` (definitions only — no executable code)
   - `common.h` (macros, enums)
   - `util.h` / `util.cpp` (utility functions — no VMX calls)
   - `vm.h` (interface only)
3. **Exclude from compilation:**
   - `asm.h` — contains inline VMX assembly
   - `x64.asm` / `x86.asm` — VM-entry/exit assembly
   - `vmm.cpp` — VM-exit handler
   - `driver.cpp` — conflicts with APPEX DriverEntry
4. **Resolve conflicts:**
   - APPEX already defines `IA32_VMX_*` MSR macros → must use upstream definitions
   - `ia32_type.h` uses clang pragmas → already warned but harmless in MSVC

## File Dependency Map

```
util.cpp → ia32_type.h, common.h
vm.cpp → vm.h, util.h, ia32_type.h, ept.h, asm.h (ONLY for __vmx_* calls — EXCLUDE)
vmm.cpp → vmm.h, vm.h, util.h, ept.h, asm.h → FULLY EXCLUDED
ept.cpp → ept.h, util.h, ia32_type.h
driver.cpp → all → FULLY EXCLUDED
```

## Risk Assessment

| Risk | Impact | Mitigation |
|---|---|---|
| `ia32_type.h` has clang pragmas | Low | Harmless warnings in MSVC |
| `util.cpp` includes asm.h for VMREAD | Medium | Must not call VMREAD wrappers |
| Symbol conflicts with `appex_ref_*.h` | Medium | Upstream definitions take precedence |
| Compiler includes `__vmx_*` inline functions | High | EXCLUDE `asm.h` from compilation |
| Upstream updates require re-evaluation | Low | Strategies documented for each file |
