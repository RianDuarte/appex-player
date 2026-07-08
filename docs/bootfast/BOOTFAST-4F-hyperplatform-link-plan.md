# BOOTFAST-4F: HyperPlatform Link Plan

## Objective
Plan the controlled linking of HyperPlatform upstream components with the APPEX adapter, without loading driver and without executing runtime.

## Scope
- Study how to link necessary HyperPlatform .obj files with APPEX
- Design wrapper/bridge layer
- No VMXON, no VMLAUNCH, no VMRESUME, no runtime
- Prepare build integration for pure compilation verification only

## Proposed Approach

### Option A: Full Static Link
- Compile HyperPlatform source into .obj
- Link selected .obj files with APPEX driver
- Create wrapper functions that call upstream

**Pros:**
- Clean integration
- Upstream source unchanged

**Cons:**
- Risk of symbol conflicts (APPEX defines some IA32 MSR/VMCS constants)
- .obj size increase
- Must exclude runtime paths (VMLAUNCH, VMRESUME)

### Option B: Separate Driver
- Keep HyperPlatform as a separate .sys
- APPEX communicates via VMCALL interface

**Pros:**
- Complete isolation
- Upstream compiled unchanged

**Cons:**
- Two drivers to load/manage
- Inter-driver communication complexity
- More risk surface

### Option C: Hybrid — Selective Compilation
- Only compile selected source files from HyperPlatform
- Create APPEX wrappers on top
- Skip assembly files with VM-entry/exit code

**Pros:**
- Minimal code inclusion
- Can exclude runtime paths at compile time

**Cons:**
- Need to maintain separate build config
- Source dependency tracking

## Recommended: Option C (Hybrid)
Incrementally include HyperPlatform components:

### Phase 4F-1: Pure Static Analysis
- Identify which .obj files from the HyperPlatform build are safe to link (no VMLAUNCH/VMRESUME path)
- Map dependency chain between files

### Phase 4F-2: Non-Runtime Object Link
- Link `util.obj` (utility functions)
- Link `global_object.obj` (global management)
- Link `log.obj` (logging, optional)
- Verify no conflicts with APPEX symbols

### Phase 4F-3: VMX Lifecycle Object Link (Gated)
- Link `vm.obj` (VMXON/VMCS setup) — WITHOUT calling VmInitialization()
- Link `vmm.obj` (VMM orchestration) — WITHOUT calling VmmVmExitHandler()
- Must gate all entry points behind RuntimeEnabled check

### Phase 4F-4: Build Integration
- Add HyperPlatform include path to APPEX build
- Compile selected HyperPlatform source within APPEX build
- Verify no redefinition errors
- Still no VMXON/VMLAUNCH/VMRESUME call

## What NOT To Do
- NO linking VMLAUNCH path until Phase 5+
- NO linking assembly VM-entry/exit (x64.asm) until Phase 5+
- NO creating service
- NO loading driver
- NO executing VMXON
- NO modifying upstream files
- NO enabling RuntimeEnabled

## Risks
| Risk | Mitigation |
|---|---|
| Symbol conflicts with APPEX ref_*.h macros | Use separate include order, or wrap in namespace (C) |
| Dependency on `kernel_stl.cpp` STL | Already compiled in pure build; evaluate if needed |
| Multiple definitions of MSR/VMCS constants | APPEX must not redefine; use upstream constants |
| Linker exports DriverEntry conflict | APPEX keeps its own DriverEntry; upstream DriverEntry renamed |
