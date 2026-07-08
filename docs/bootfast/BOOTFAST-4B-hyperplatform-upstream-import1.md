# BOOTFAST-4B: HyperPlatform Upstream Import 1

## Objective
Import the real HyperPlatform upstream source code into `third_party/hyperplatform/upstream/`, preserving license, README, history, and origin. No APPEX adaptation or runtime activation.

## Origin
| Field | Value |
|---|---|
| Project | HyperPlatform |
| Author | Satoshi Tanda |
| Upstream URL | https://github.com/tandasat/HyperPlatform |
| Clone URL | https://github.com/tandasat/HyperPlatform.git |
| Imported commit | d8bbb21db3eff54c47a0e81ce74c86e9968802bb |
| Branch | master |
| Import date | 2026-07-07 |

## License
- **License:** MIT License
- **LICENSE file:** `third_party/hyperplatform/upstream/LICENSE`
- **Copyright:** Copyright (c) 2015-2022 Satoshi Tanda
- **Status:** Compatible with APPEXHyper (proprietary project). MIT is permissive.

## Files Imported
| Path | Description |
|---|---|
| `HyperPlatform/driver.cpp` | DriverEntry, DriverUnload |
| `HyperPlatform/vmm.cpp` | VMX lifecycle (VMXON, VMXOFF, VCPU) |
| `HyperPlatform/vm.cpp` | VMCS setup, controls, MSR bitmaps |
| `HyperPlatform/ept.cpp` | EPT initialization |
| `HyperPlatform/asm.h` | ASM function declarations |
| `HyperPlatform/ia32_type.h` | IA32 MSR/VMCS field encodings |
| `HyperPlatform/log.cpp/h` | Logging |
| `HyperPlatform/util.cpp/h` | Utilities |
| `HyperPlatform/x64.asm` | x64 assembly (VM-entry/exit) |
| `HyperPlatform.vcxproj` | Visual Studio project |
| `HyperPlatform.sln` | Solution file |
| `README.md` | Upstream README (preserved) |
| `LICENSE` | MIT License (preserved) |
| `Documents/UserDocument.odt` | User documentation |

Full structure: see `docs/bootfast/BOOTFAST-4B-hyperplatform-upstream-inventory.md`

## What Was Done
- Cloned from https://github.com/tandasat/HyperPlatform.git (commit d8bbb21)
- Copied verbatim to `third_party/hyperplatform/upstream/`
- Preserved LICENSE, README, .git history
- Updated `SOURCE_INFO.md` with full hash, policy, scope
- Updated `README_APPEX_IMPORT.md` with detail
- Created license audit: `docs/bootfast/BOOTFAST-4B-hyperplatform-license-audit.md`
- Created inventory: `docs/bootfast/BOOTFAST-4B-hyperplatform-upstream-inventory.md`
- Created build discovery: `docs/bootfast/BOOTFAST-4B-hyperplatform-build-discovery.md`
- Verified APPEX does not reference upstream code paths
- Built APPEX driver (offline, OK)
- Tested adapter offline (PASS)

## What Was NOT Done
- NO HyperPlatform source files modified
- NO driver compiled from upstream
- NO driver loaded or started
- NO service created
- NO VMXON, VMLAUNCH, VMRESUME, VMREAD executed
- NO runtime enabled (RuntimeEnabled=0)
- NO upstream code called from APPEX
- NO commit made

## APPEX Status After Import
- APPEX driver build: PASS (warnings only, no errors)
- Adapter offline test: PASS (selected=3 HyperPlatform, blocked=1, runtime=0)
- No runtime activation
- No new BSOD/freeze
- Working tree clean

## Next Step
See `docs/bootfast/BOOTFAST-4C-hyperplatform-pure-build-plan.md`
