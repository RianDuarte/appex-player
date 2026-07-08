# BOOTFAST-4G: HyperPlatform Core Subset Plan

## Objective
Begin compiling a controlled subset of HyperPlatform source files within the APPEX build, without upstream changes and without runtime.

## Scope
- Add HyperPlatform include path to APPEX build
- Compile selected `.cpp` files as part of `build_driver.bat`
- Exclude all VMX instrucion files (`asm.h`, `x64.asm`, `vmm.cpp`, `driver.cpp`)
- Use upstream headers for type definitions (`ia32_type.h`, `common.h`)
- Verify no conflicts with existing APPEX symbols

## Files to Include (Phase 4G-1)

| File | Purpose | Risk |
|---|---|---|
| `util.h` / `util.cpp` | Utility functions (PaFromVa, MSR read/write, VMCS helpers) | MEDIUM — includes asm.h |
| `ia32_type.h` | MSR/VMCS field definitions | LOW — pure definitions |
| `common.h` | Macros, enums, bugcheck codes | LOW |

## Files to Exclude

| File | Why |
|---|---|
| `asm.h` | Contains `__vmx_vmlaunch`, `__vmx_on`, `__vmx_off`, `__vmx_vmread`, `__vmx_vmwrite` — VMX instructions |
| `x64.asm` | VM-entry/exit assembly — runtime only |
| `vmm.cpp` | VM-exit handler — runtime only |
| `driver.cpp` | Conflicts with APPEX DriverEntry |
| `log.cpp` | Optional; may conflict with APPEX logging |
| `kernel_stl.cpp` | Not needed if C++ STL is not used |
| `performance.cpp` | Not needed |

## Build Integration
```
# In build_driver.bat:
set HPINC=%REPO_ROOT%\third_party\hyperplatform\upstream\HyperPlatform

# Add include path for utility-only compilation:
/I"%HPINC%"

# Compile selected files:
cl.exe ... /I"%HPINC%" /Iinc ... third_party\hyperplatform\upstream\HyperPlatform\util.cpp
```

## Key Conflicts to Resolve
1. `appex_ref_vmx.h` defines `IA32_VMX_BASIC` etc. — same as `ia32_type.h`. Must use upstream or wrap.
2. `appex_ref_controls.h` defines VM-execution control names — may conflict with `ia32_type.h` enum.
3. `asm.h` inline functions — must NOT be compiled (util.cpp includes asm.h → must wrap or stub).

## Resolution Strategy
- If `util.cpp` includes `asm.h`, create a wrapper that compiles only non-VMX parts of `util.cpp`
- OR compile only `ia32_type.h` + `common.h` first (definitions only)
- In later phases, add conditional compilation guards to exclude VMX paths

## Phased Approach

| Phase | What | Status |
|---|---|---|
| **4G-1** | Add HP include path; compile `ia32_type.h` + `common.h` (definitions) | Next |
| **4G-2** | Compile `util.cpp` with stubs for VMX-related functions | Conditional |
| **4G-3** | Compile `ept.cpp` for EPT type definitions | Conditional |
| **4G-4** | Verify all tests still PASS | Required |

## Safety
- NO VMXON/VMLAUNCH/VMRESUME — excluded at compile time
- NO runtime activation
- NO driver load
- NO upstream modifications
