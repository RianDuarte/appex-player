# BOOTFAST-4B: HyperPlatform Build Discovery

## Overview
This document captures the build configuration of the HyperPlatform upstream as imported. No compilation has been attempted yet. This is a pre-build survey.

## Build System
- **Solution:** `HyperPlatform.sln` (Visual Studio 2017 format, v15)
- **Project:** `HyperPlatform/HyperPlatform.vcxproj`
- **Minimum Visual Studio:** 12.0 (2013), but WDK 10.0.22621 requires VS2022

## Project Configuration
| Property | Value |
|---|---|
| Configuration type | Driver (WDM) |
| Platform | x64 (primary target), x86 also supported |
| Configurations | Debug, Release |
| Platform Toolset | WindowsKernelModeDriver10.0 |
| Target version | Windows 10 |
| Driver target platform | Desktop |
| C++ Standard | C++17 (stdcpp17) |
| Character set | Unicode |
| Spectre mitigation | **Disabled** (`Directory.build.props` sets `SpectreMitigation=false`) |
| Assembly | MASM (`.asm` files: `Arch/x64/x64.asm`, `Arch/x86/x86.asm`) |
| STL | Yes — via `kernel_stl.cpp` (kernel-mode STL polyfill) |
| Code analysis | HyperPlatform.ruleset |

## WDK/SDK Requirements (from README)
| Build target | VS Version | SDK/WDK Version |
|---|---|---|
| x64 Windows 10+ | VS 2022 Community | 10.0.22621 or later |
| x86 / Windows 7/8.1 | VS 2019 Community | 10.0.22000 |

## Dependencies
- **WDK 10.0.22621.0** (or later for x64)
- **Visual Studio 2022** with `Desktop development with C++` workload
- **WDK extension for VS2022** (Windows Driver Kit)
- **MSBuild** via VS2022 developer prompt
- **MASM** (Microsoft Assembler, included with VS)
- **No external libraries** — HyperPlatform has zero external dependencies

## Build Script (clean.bat)
The existing `clean.bat` removes build artifacts. There is no `build.bat` — building is done through Visual Studio or `MSBuild` CLI.

## Spectre Libraries
The project explicitly **disables** Spectre mitigation (`SpectreMitigation=false`) in `Directory.build.props`. This avoids the need for Spectre-mitigated libraries (MSB8040 workaround).

## Source Files (x64 build)
- **C/C++:** 11 .cpp files (driver, ept, global_object, hotplug_callback, kernel_stl, log, performance, power_callback, util, vm, vmm)
- **Headers:** 15 .h files
- **ASM (x64):** 1 .asm file (Arch/x64/x64.asm)

## Proposed Build Commands (next phase)

### Using MSBuild Command Line
```powershell
# From VS2022 x64 Native Tools Command Prompt
cd third_party/hyperplatform/upstream
msbuild HyperPlatform.sln /p:Configuration=Release /p:Platform=x64 /t:Clean,Build
```

### Using Visual Studio
1. Open `HyperPlatform.sln` in VS2022
2. Select `Release|x64`
3. Build → Build Solution

## Risks
| Risk | Impact | Mitigation |
|---|---|---|
| WDK not installed | Cannot build | Check `C:\Program Files (x86)\Windows Kits\10` |
| VS2022 not installed | Cannot build | Check `devenv` / `MSBuild` availability |
| MASM not available | ASM files fail | Install VS with "MASM" component |
| Spectre libs warning | Warning only | Already disabled in Directory.build.props |
| WDK version mismatch | Build errors | Use ≥10.0.22621 |
| Platform toolset missing | Build fails | Set `PlatformToolset` explicitly via msbuild `/p:` |

## Safety Rules
- **NO driver signing** during this phase
- **NO copying .sys** to C:\APPEXTest or any loadable location
- **NO service creation** (sc create / sc start)
- **NO execution** of compiled driver
- Build only for discovery/validation

## Status
**BUILD NOT ATTEMPTED YET** — this is a pre-build survey only. The build will be attempted in BOOTFAST-4C.
