# third_party — Open Source Code Audit & Integration Planning

This directory contains source code and notes from open source hypervisor/VMM
projects audited for integration into APPEXPlayer/APPEXHyper.

## Projects

| Project | License | Status | Location |
|---------|---------|--------|----------|
| google/android-emulator-hypervisor-driver | GPL v2 | Cloned & audited | `google-android-emulator-hypervisor-driver/` |
| crosvm | BSD-3-Clause | Reference only | `crosvm-notes/` |
| Cloud Hypervisor | Apache 2.0 / BSD-3-Clause | Reference only | `cloud-hypervisor-notes/` |
| AOSP Emulator (ranchu/goldfish) | Apache 2.0 | Reference only | `aosp-emulator-notes/` |
| Android-x86 / Bliss OS | Apache 2.0 / GPL v2 | Reference only | `android-x86-notes/` |
| HyperPlatform (tandasat) | MIT | Cloned & audited | `windows-hypervisors/HyperPlatform/` |
| SimpleVisor (ionescu007) | BSD 2-Clause | Cloned & audited | `windows-hypervisors/SimpleVisor/` |
| hvpp (wbenny) | MIT | Cloned & audited | `windows-hypervisors/hvpp/` |
| gbhv (Gbps) | CC BY 4.0 | Cloned & audited | `windows-hypervisors/gbhv/` |
| hypervisor-for-beginners (rohaaan) | GPL v2 | Cloned & audited | `windows-hypervisors/hypervisor-for-beginners/` |

## Integration Policy

1. **No external code is copied into driver/appexhyper/ at this phase.**
2. Any future port must preserve original license and copyright notices.
3. GPL v2 code (AEHD, hypervisor-for-beginners) cannot be linked into a closed-source driver. Use as
   architecture reference only, or consider LGPL/BSD-compatible rewrites.
4. BSD/Apache-2.0 code (crosvm, Cloud Hypervisor concepts) can be adapted
   more freely with attribution.
5. MIT code (HyperPlatform, hvpp concepts) can be ported with attribution.
6. BSD 2-Clause code (SimpleVisor concepts) can be used with copyright notice.
7. CC BY 4.0 (gbhv) is NOT a software license — use as reference only.
8. All integration must follow the phase plan defined in
   `docs/5.4-OSSREBASE1-open-source-hypervisor-integration-audit.md` and
   `docs/5.4-OSSREBASE1B-windows-vtx-source-transplant-audit.md`.
