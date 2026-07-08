# BOOTFAST-4B: HyperPlatform Upstream Technical Inventory

## Overview
HyperPlatform is an Intel VT-x hypervisor for Windows, written in C/C++ with MASM assembly. This inventory maps the upstream source tree for the APPEX adapter layer.

## Source Tree Structure

```
upstream/
├── HyperPlatform.sln              # Visual Studio solution
├── HyperPlatform.doxyfile         # Doxygen config
├── clean.bat                      # Build cleanup script
├── LICENSE                        # MIT License
├── README.md                      # Upstream README
├── Documents/
│   └── UserDocument.odt           # User documentation
├── HyperPlatform/
│   ├── HyperPlatform.vcxproj      # Visual Studio project
│   ├── HyperPlatform.vcxproj.filters
│   ├── HyperPlatform.ruleset      # Code analysis ruleset
│   ├── Directory.build.props      # Build properties
│   ├── driver.cpp                 # Driver entry & unload
│   ├── driver.h
│   ├── vmm.cpp                    # VMX lifecycle (VMXON/VMXOFF/VCPU)
│   ├── vmm.h
│   ├── vm.cpp                     # VMCS setup/teardown
│   ├── vm.h
│   ├── ept.cpp                    # EPT (Extended Page Tables)
│   ├── ept.h
│   ├── asm.h                      # ASM wrapper declarations
│   ├── common.h                   # Common types/macros
│   ├── ia32_type.h                # IA32 MSR/VMCS definitions
│   ├── log.cpp / log.h            # Logging engine
│   ├── util.cpp / util.h          # Utilities
│   ├── util_page_constants.h      # Page constants
│   ├── kernel_stl.cpp             # Kernel STL support
│   ├── global_object.cpp / .h     # Global object management
│   ├── hotplug_callback.cpp / .h  # CPU hotplug callbacks
│   ├── power_callback.cpp / .h    # Power management callbacks
│   ├── performance.cpp / .h       # Performance counters
│   ├── perf_counter.h             # Perf counter definitions
│   ├── Arch/
│   │   ├── x64/
│   │   │   └── x64.asm            # x64 assembly (VM-entry/exit)
│   │   └── x86/
│   │       └── x86.asm            # x86 assembly
```

## File Inventory

| File | Function | Relevance for APPEX | Use Now? | Notes |
|---|---|---|---|---|
| `driver.cpp` | `DriverEntry`, `DriverUnload`, IRP handlers | HIGH - entry/exit template | Reference | WDK driver scaffold |
| `driver.h` | Driver declarations | MEDIUM | Reference | |
| `vmm.cpp` | VMXON, VMXOFF, VCPU init/teardown, VM-exit handler | HIGH - core lifecycle | Reference | Main orchestration |
| `vmm.h` | VMM declarations | HIGH | Reference | |
| `vm.cpp` | VMCS setup, VM-entry/exit controls, MSR bitmaps | HIGH - VMCS management | Reference | |
| `vm.h` | VM declarations | HIGH | Reference | |
| `ept.cpp` | EPT initialization, memory interceptor | MEDIUM - EPT patterns | Reference | EPT not needed initially |
| `ept.h` | EPT declarations | MEDIUM | Reference | |
| `asm.h` | ASM function prototypes | HIGH | Reference | VM-entry/exit wrappers |
| `common.h` | Common macros, compiler hints | LOW | Reference | |
| `ia32_type.h` | IA32 MSR/VMCS field encodings | HIGH - structural ref | Reference | Large header (64KB) |
| `log.cpp/h` | DbgPrint logging | MEDIUM | Reference | Replace with APPEX logging |
| `util.cpp/h` | Memory allocation, CPU detection, utility functions | MEDIUM | Reference | Some reusable |
| `kernel_stl.cpp` | Kernel-mode STL support | LOW | Reference | Not needed if not using STL |
| `global_object.cpp/h` | Global object lifecycle | MEDIUM | Reference | Smart pointer patterns |
| `hotplug_callback.cpp/h` | CPU hot-add/remove | HIGH | Reference | Important for stability |
| `power_callback.cpp/h` | S3/S4 power transition | HIGH | Reference | Important for stability |
| `performance.cpp/h` | Performance measurement | LOW | Skip | |
| `x64.asm` | x64 VM-entry/exit assembly, VMREAD/VMWRITE | HIGH - critical asm | Reference | Core ASM glue |
| `x86.asm` | x86 VM-entry/exit assembly | LOW | Skip | x86 not target |
| `HyperPlatform.vcxproj` | VS project file | MEDIUM | Reference | Build config |
| `HyperPlatform.sln` | VS solution | LOW | Reference | |

## Key Architecture Points

### Initialization Flow
```
DriverEntry (driver.cpp:DriverEntry)
  → VmmInitialization (vmm.cpp)
    → UtilVmXxxCheckProcessorSupport
    → VmxOn (VMXON)
    → VcpuInitialization (per CPU)
      → VmcsInitialization (vm.cpp)
      → VmptrLd (VMPTRLD)
      → VMCS fields setup
      → Vmwrite
    → VmLaunch (VMLAUNCH - last step)
```

### VM-Exit Handling
```
VmExitHandler (vmm.cpp)
  → Dispatch by exit reason
    → EptViolation (ept.cpp)
    → MsrRead/MsrWrite (vm.cpp)
    → Cpuid (vm.cpp)
    → CrAccess (vm.cpp)
    → VmcallHandler (vmm.cpp)
  → VmResume (VMRESUME) / VmLaunch
```

### Unload Flow
```
DriverUnload (driver.cpp)
  → VmmTermination (vmm.cpp)
    → VmxOff (VMXOFF per CPU)
    → VcpuDeinitialization
    → Free resources
```

## Build Dependencies (from vcxproj)
- Target: Windows kernel (x64)
- WDK: 10.0.22621.0
- Platform Toolset: Visual Studio 2022 (v143)
- Character: Unicode
- Use of STL: Yes (kernel_stl.cpp)
- Assembly: MASM (.asm files in Arch/x64/)
- C/C++ standard: C++17 (std:c++17)
