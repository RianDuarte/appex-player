# BOOTFAST Roadmap To First Android Boot

Date: 2026-07-07

Goal: reduce the old many-phase path into a small number of blocks that produce the first Android boot signal quickly while keeping the driver safe after 5.4J.

## BOOTFAST-1: Open Source Reference Import/Audit

Status: this phase.

Outputs:

- license matrix;
- hypervisor reference audit;
- APPEX gap analysis;
- selected hypervisor base;
- Android boot audit;
- BOOTFAST-2 patch plan.

No runtime.

## BOOTFAST-2: Hypervisor Rebase 1

Scope:

- rebase VMX lifecycle around SimpleVisor-style architecture;
- implement from APPEX clean code plus MIT-compatible HyperPlatform/hvpp patterns;
- VMXON/VMXOFF first;
- VMCS setup second;
- VMLAUNCH 1 HLT only after offline validation.

Exit criteria:

- gates closed by default;
- static tests prove hardblock;
- offline VMCS builder tests pass;
- first enabled runtime, when authorized, is VMXON/VMXOFF only.

## BOOTFAST-3: First Stable Guest Payload

Scope:

- VMLAUNCH one tiny guest payload;
- exactly one HLT exit;
- capture exit reason, guest RIP/RSP/RFLAGS;
- VMXOFF and CR4 restore;
- no VMRESUME loop.

Exit criteria:

- no BSOD;
- no freeze;
- deterministic one-HLT result;
- checkpoint ring proves every transition.

## BOOTFAST-4: Boot Payload / Mini Kernel

Scope:

- load a flat blob or APX kernel payload into guest memory;
- pass control to payload;
- capture serial/log memory output;
- keep one vCPU.

Exit criteria:

- guest writes a signature/log;
- APPEX captures it;
- cleanup deterministic.

## BOOTFAST-5: Minimal Linux Kernel Boot

Scope:

- x86_64 bzImage or PVH/vmlinux loader;
- boot params / cmdline;
- initramfs;
- serial console;
- simple rootfs optional.

Exit criteria:

- Linux early boot text captured over serial;
- panic is acceptable if it proves kernel entry and log capture.

## BOOTFAST-6: Android Kernel Boot Attempt

Scope:

- Android generic/ranchu/cuttlefish-style kernel;
- Android boot image or kernel+ramdisk extraction;
- Android cmdline;
- serial log;
- no full GUI.

Exit criteria:

- Android kernel early log or initramfs handoff appears.

## BOOTFAST-7: Minimal Android Userspace

Scope:

- Android `init`;
- system/vendor/product/userdata images or equivalent minimal composition;
- logcat capture;
- no graphics acceleration.

Exit criteria:

- `init` starts or logs a clear missing-device failure.

## BOOTFAST-8: APPEX Player Integration

Scope:

- UI start/stop controls;
- CPU/RAM configuration;
- resolution/DPI settings;
- serial/log view;
- initial framebuffer/render bridge;
- input path.

Exit criteria:

- APPEX Player launches a configured Android VM attempt and displays logs/render surface.

## Strategy

No BOOTFAST phase should combine a new hypervisor primitive with a new Android device-model primitive. Stabilize VMX first, then boot loader, then kernel, then Android userspace, then UI.
