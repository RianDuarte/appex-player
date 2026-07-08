# BOOTFAST-4C: HyperPlatform Pure Build 1

## Objective
Compile HyperPlatform upstream pure, without modifying upstream, without loading driver.

## Environment
| Component | Value |
|---|---|
| OS | Windows 11 Pro, build 22631 |
| Visual Studio | 2026 Community 18.7.1 |
| MSBuild | 18.7.8 |
| MSVC | 19.51.36248 for x64 |
| Windows SDK | 10.0.26100.0 |
| WDK | 10.0.28000.0 |
| Platform toolset | WindowsKernelModeDriver10.0 (installed) |

## Build Discovery
- Solution: `third_party/hyperplatform/upstream/HyperPlatform.sln`
- Project: `HyperPlatform/HyperPlatform.vcxproj`
- Target: x64, Release
- Driver type: WDM kernel-mode
- C++ standard: C++17
- Assembly: MASM (Arch/x64/x64.asm)
- Files: 11 .cpp, 15 .h, 1 .asm
- No .inf, no submodules, no external dependencies

## MSBuild Attempt (BLOCKED)
The MSBuild-based build via `WindowsKernelModeDriver10.0` platform toolset failed due to:
- **SDK/WDK version mismatch**: SDK at 10.0.26100.0, WDK at 10.0.28000.0
- The WDK build system expects `TargetPlatformVersion` to match a directory under `Include\` that has both `km` (WDK) and SDK components, but the SDK and WDK versions are different
- Error: `MSB8036: Windows SDK version not found` or `WDK corresponding to target version not found`
- MSBuild cannot resolve the include paths because `WDKBuildFolder` maps to the SDK version (10.0.26100.0) while WDK files are under 10.0.28000.0

**Upstream was NOT modified** — the MSBuild approach was abandoned for a manual build with explicit paths.

## Manual Build (PASS)
Build script: `build/hyperplatform-pure/build_hyperplatform_pure.bat`

### Compilation
All 11 C++ files and 1 assembly file compiled successfully:

| File | Status |
|---|---|
| `driver.cpp` | PASS (warnings: clang pragmas, _KERNEL_MODE reserved) |
| `ept.cpp` | PASS |
| `global_object.cpp` | PASS |
| `hotplug_callback.cpp` | PASS |
| `kernel_stl.cpp` | PASS |
| `log.cpp` | PASS |
| `performance.cpp` | PASS |
| `power_callback.cpp` | PASS |
| `util.cpp` | PASS |
| `vm.cpp` | PASS (required `/DMAXULONG64=0xffffffffffffffffui64`) |
| `vmm.cpp` | PASS |

### Link
Linked with `/driver /kernel /entry:DriverEntry /nodefaultlib`, linked against `ntoskrnl.lib` and `hal.lib`.

### Output
| Artifact | Path | Size |
|---|---|---|
| `.sys` | `build/hyperplatform-pure/HyperPlatform.sys` | 47,104 bytes |
| `.pdb` | `upstream/HyperPlatform/x64/Release/vc145.pdb` | yes |
| `.obj` files | `upstream/HyperPlatform/x64/Release/` | 12 files |

### Warnings Summary
- `C4068`: Unknown pragma 'clang' — from `ia32_type.h` (clang-format annotations)
- `C4083`: Expected ')' — in `ept.cpp`, `util.cpp`, `vmm.cpp` (unusual macro usage)
- `C4117`: Macro name '_KERNEL_MODE' is reserved — defined on command line

## Upstream Preservation
- **Upstream NOT modified** — all builds use external scripts and compiler flags
- `MAXULONG64` was defined via command line (`/DMAXULONG64=0xffffffffffffffffui64`) — no source file change
- Assembly file `x64.asm` compiled as-is
- No `.vcxproj` or `.sln` files were edited

## No Driver Loaded
| Check | Result |
|---|---|
| `sc.exe query APPEXHyper` | 1060 (not found) |
| `sc.exe query HyperPlatform` | 1060 (not found) |
| `sc.exe query HyperPlatformDriver` | 1060 (not found) |
| `C:\APPEXTest\*.sys` | Only `appexhyper_probe.sys` exists |
| `C:\Windows\System32\drivers\HyperPlatform.sys` | Not found |
| Driver signed | No |
| Driver copied to C:\APPEXTest | No |

## APPEX Build/Test Regression
| Test | Result |
|---|---|
| APPEX driver build | PASS (498,176 bytes) |
| Adapter offline test | PASS (selected=3, blocked=1, runtime=0) |

## New BSOD/Freeze/Minidump
None.

## Next Phase
See `BOOTFAST-4D-hyperplatform-pure-build-analysis-plan.md`
