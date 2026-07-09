# BOOTFAST-ANDROID-HYPER-45D-REPLAN1 — APPEXHyper-First Android Delivery Plan

## Strategic Correction

The previous plan (BOOTFAST-DEMO-45D-PLAN1) positioned scrcpy/ADB as the main visual backend for the client demo. This was corrected: the client needs to see Android running via APPEXHyper, not via mirroring.

**What changed:**
- scrcpy demoted from main route to emergency internal fallback only
- APPEXHyper promoted to the single official delivery route for Android
- Three-track structure replaces dual-track

## Objective
Deliver Android running visually through APPEXHyper within ~45 days. The APPEX Player window displays Android booted and managed by the real hypervisor — not a mirror, not an emulator, not a recording.

## What Will Be Delivered
- APPEXHyper clean core evolved through safe VMX phases
- VMXON/VMXOFF operational on the clean core
- VMCS allocation, setup, and HLT guest launch
- Android boot stage visible inside APPEX Player window
- APPEX Player showing driver status, backend status, toolbar, fullscreen
- Professional presentation: splash, loading, toolbar, status

## What Will NOT Be Delivered
- Production-ready hypervisor (performance not guaranteed)
- Multi-guest, multi-core scheduling
- Full Android GPU acceleration
- Linux guest
- HyperPlatform-based legacy code
- QEMU-based anything
- scrcpy/ADB as the presented Android source

## Deadline
45 days. Hard freeze D-7 for bugfix and rehearsal only.

## Restrictions
- QEMU: blocked entirely
- scrcpy: emergency fallback only, never presented as hypervisor
- Legacy driver: frozen, not compiled, not loaded
- VMX only through clean core phases
- RuntimeAllowed=0, FinalHardBlock=1 until explicit authorization
