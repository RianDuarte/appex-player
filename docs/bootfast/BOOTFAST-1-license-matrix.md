# BOOTFAST-1 License Matrix

Date: 2026-07-07

Scope: open source reference import/audit only. No APPEX runtime code was copied in this phase.

This is an engineering license triage, not legal advice. Before direct code import, re-check the exact file license and preserve required notices.

## Hypervisor References

| Project | Local path | URL | License observed | Can copy code? | Can adapt architecture? | APPEX compatibility | Risk |
| --- | --- | --- | --- | --- | --- | --- | --- |
| SimpleVisor | `references/hypervisors/SimpleVisor` | https://github.com/ionescu007/SimpleVisor | README says copyright 2016 Alex Ionescu, all rights reserved | No, unless explicit permission is obtained | Yes, concepts only | Excellent architecture reference for minimal Windows VT-x lifecycle | High legal risk for copying; use clean-room notes only |
| HyperPlatform | `references/hypervisors/HyperPlatform` | https://github.com/tandasat/HyperPlatform | MIT | Yes, with MIT notice | Yes | Strong Windows kernel VT-x implementation reference | Archived project; verify modern Windows assumptions |
| hvpp | `references/hypervisors/hvpp` | https://github.com/wbenny/hvpp | MIT; bundled Detours MIT; bundled udis86 BSD-2 | Yes, with notices | Yes | Strong C++ Windows VT-x architecture and vCPU object model | More complex than APPEX needs now |
| gbhv | `references/hypervisors/gbhv` | https://github.com/Gbps/gbhv | CC BY 4.0 | Technically yes with attribution, but avoid direct code in driver | Yes | Good readable Windows VT-x educational reference | CC BY is not ideal for software code; no patent grant |
| jonomango/hv | `references/hypervisors/jonomango-hv` | https://github.com/jonomango/hv | MIT | Yes, with MIT notice | Yes | Useful minimal VT-x reference and exit handler examples | Security-evasion focus; avoid stealth-oriented parts |
| Hypervisor From Scratch | `references/hypervisors/hypervisor-for-beginners` | https://github.com/SinaKarvandi/Hypervisor-From-Scratch | MIT | Yes, with MIT notice | Yes | Good educational VMCS validation reference | Tutorial code, not production shape |

## Android / VMM / Device Model References

| Project | Local path | URL | License observed | Can copy code? | Can adapt architecture? | APPEX compatibility | Risk |
| --- | --- | --- | --- | --- | --- | --- | --- |
| AOSP Cuttlefish host utilities | `references/android_boot/cuttlefish` | https://github.com/google/android-cuttlefish | Mixed permissive top-level text: MIT, Apache-2.0, BSD-2; vendored components include GPL/LGPL | Per-file only after license check | Yes | Best Android boot orchestration reference | Mixed tree; do not bulk copy |
| Android Emulator ranchu/goldfish | `references/android_boot/ranchu-goldfish-notes` | https://android.googlesource.com/platform/external/qemu-android/ | QEMU-derived GPLv2-or-later in ranchu board code | No for APPEX proprietary/permissive driver path | Yes, architecture only | Best historical Android virtual hardware reference | GPL contamination risk |
| crosvm | `references/android_boot/crosvm` | https://github.com/google/crosvm | BSD-3-Clause | Yes, with BSD notice | Yes | Best virtio/Android-guest VMM model reference | Linux/ChromeOS bias; not a Windows kernel VT-x driver |
| Cloud Hypervisor | `references/android_boot/cloud-hypervisor` | https://github.com/cloud-hypervisor/cloud-hypervisor | REUSE style: Apache-2.0, BSD-3-Clause, CC-BY-4.0 for some material | Per-file yes for Apache/BSD files | Yes | Excellent direct-kernel-boot and minimal cloud VMM reference | KVM/MSHV userspace design, not APPEX kernel driver |
| Firecracker | `references/android_boot/firecracker` | https://github.com/firecracker-microvm/firecracker | Apache-2.0; portions from crosvm under BSD-style notices | Yes, with Apache/BSD notices | Yes | Excellent minimal boot API and virtio block/net/serial model | Linux/KVM only; no graphics/input focus |
| rust-vmm | `references/android_boot/rust-vmm-notes` | https://github.com/rust-vmm | Suggested Apache-2.0 OR BSD-3-Clause per crate | Per-crate only after check | Yes | Best modular userspace VMM component model | Crate-by-crate licensing and Rust integration cost |

## Immediate License Decision

- Do not copy SimpleVisor code. Use it as the dominant architecture reference only.
- Prefer HyperPlatform and hvpp for direct Windows VT-x implementation patterns because MIT is compatible and the code is close to APPEXHyper's domain.
- Do not copy ranchu/goldfish QEMU-derived code. Extract boot/device-model ideas only.
- Prefer crosvm, Firecracker, Cloud Hypervisor, and rust-vmm for APPEX userspace VMM/device architecture.
- Preserve every imported reference under `references/`; do not mix code into `driver/` until BOOTFAST-2 has a file-by-file license plan.
