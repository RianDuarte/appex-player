# BOOTFAST-4D: HyperPlatform Pure Build Analysis Plan

## Objective
Analyze the compiled HyperPlatform upstream to understand its entrypoints, lifecycle, and structure as a foundation for the APPEX adapter integration. Still NO driver load, NO runtime.

## Analysis Scope

### 1. DriverEntry Flow (driver.cpp)
- Map `DriverEntry` → initialization sequence
- Identify registry/config path parsing
- Identify CPU detection and feature checks
- Identify `DriverUnload` → cleanup sequence

### 2. VMX Lifecycle (vmm.cpp, vm.cpp)
- VMXON sequence
- VCPU initialization per logical processor
- VMCS initialization and field setup
- VMLAUNCH invocation path
- VM-exit handler dispatch mechanism

### 3. Key Entrypoints for Adapter
| Function | File | Role |
|---|---|---|
| `DriverEntry` | driver.cpp | Entry point |
| `DriverUnload` | driver.cpp | Unload/cleanup |
| `VmmInitialization` | vmm.cpp | VMX initialization |
| `VmxOn` | vmm.cpp | VMXON |
| `VcpuInitialization` | vmm.cpp | Per-CPU init |
| `VmcsInitialization` | vm.cpp | VMCS setup |
| `VmLaunch` | asm.h/vmm.cpp | VMLAUNCH |
| `VmExitHandler` | vmm.cpp | VM-exit dispatch |
| `VmxOff` | vmm.cpp | VMXOFF |
| `VmmTermination` | vmm.cpp | Full teardown |

### 4. APPEX Adapter Integration Points
- How APPEX will call HyperPlatform init/unload
- How APPEX will handle VM-exit events
- How memory and EPT will be shared
- Power management (S3/S4) callback integration
- CPU hotplug callback integration

### 5. What NOT to Do
- Do NOT load the compiled HyperPlatform.sys
- Do NOT create a service for HyperPlatform
- Do NOT modify upstream files
- Do NOT enable runtime
- Do NOT execute VMXON/VMLAUNCH/VMRESUME

## Output Documents
Create adapter integration plan documents:
- `BOOTFAST-5A-hyperplatform-adapter-entry-analysis.md`
- `BOOTFAST-5B-hyperplatform-vmcs-mapping.md`
- `BOOTFAST-5C-hyperplatform-vmexit-mapping.md`

## Decision Point
After analysis, decide:
1. Can HyperPlatform lifecycle be adapted cleanly? → Proceed to adapter integration
2. Are there blocking issues? → Consider Plan B (hvpp)

## Safety
Still NO runtime.
Still NO driver load.
Still NO VMXON/VMLAUNCH/VMRESUME.
