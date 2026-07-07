# BOOTFAST-1 Android Boot Reference Audit

Date: 2026-07-07

Scope: reference audit only. No Android boot attempted.

## Reference Roles

| Project | Best APPEX use | Do not use as |
| --- | --- | --- |
| AOSP Cuttlefish | Android artifact orchestration, kernel cmdline, logs, input/display service split | Final backend or bulk code source |
| ranchu/goldfish | Android-specific virtual hardware concepts and kernel expectations | Direct code source due to QEMU/GPL risk |
| crosvm | Virtio device model, Android guest support, process-per-device architecture | Windows kernel hypervisor implementation |
| Cloud Hypervisor | Direct kernel boot, command line, disk/rootfs, serial-first Linux boot | Android-specific full stack |
| Firecracker | Minimal boot API: kernel, rootfs, boot args, serial, block/net | GUI Android emulator model |
| rust-vmm | Modular virtio/VMM crates and clean userspace decomposition | Windows kernel driver code |

## Boot Flow Findings

### Cuttlefish

Cuttlefish prepares host-side utilities to boot configurable Android virtual devices. It is the best high-level reference for APPEX's eventual Android artifact model:

- kernel image or boot image;
- ramdisk/vendor ramdisk;
- system/vendor/product/userdata images;
- generated kernel command line;
- kernel log monitor;
- logcat receiver;
- console forwarder;
- input and display host services.

Useful local files:

- `references/android_boot/cuttlefish/README.md`
- `base/cvd/cuttlefish/host/libs/config/kernel_args.cpp`
- `base/cvd/cuttlefish/host/commands/run_cvd`
- `base/cvd/cuttlefish/host/commands/kernel_log_monitor`
- `base/cvd/cuttlefish/host/commands/console_forwarder`
- `base/cvd/cuttlefish/host/commands/vhost_user_input`

Cuttlefish cmdline patterns to adapt:

- serial/log first: `console=hvc0` or x86 early console on `uart8250,io,0x3f8`;
- `pnpacpi=off` for serial ownership when needed;
- ramoops memory reservation for post-crash logs.

### ranchu/goldfish

Use only as architecture notes. It teaches what Android historically expected from virtual boards:

- goldfish/ranchu console;
- goldfish battery, sensors, framebuffer, pipe, and input devices;
- Android emulator boot images and ramdisk assumptions;
- downstream QEMU board glue.

Do not copy QEMU-derived code into APPEX.

### crosvm

crosvm is the strongest Android-capable VMM reference:

- Rust VMM;
- KVM/WHPX/HAXM backend support in concept;
- virtio-net, virtio-block, virtio-gpu, virtio-snd, virtio-fs, virtio-9p, console, rng, balloon, vsock;
- process-per-device security model;
- used by Android/Cuttlefish flows.

APPEX use: model the userspace VMM/device layer after crosvm's separation, but keep APPEXHyper as a small VT-x backend.

### Cloud Hypervisor

Cloud Hypervisor's direct boot model maps well to APPEX BOOTFAST-5:

- provide firmware, or provide kernel plus cmdline plus optional initrd;
- x86_64 direct boot can use PVH/vmlinux or bzImage;
- serial console is recommended for early messages;
- disks are provided as raw images, exposed as virtio block.

APPEX use: copy the product-level boot API shape:

```text
kernel_path
initrd_path
cmdline
disk[]
cpus
memory
serial
console
```

### Firecracker

Firecracker has the cleanest minimal runtime API:

- configure vCPU count and memory;
- add block devices;
- add net devices;
- set logger/metrics;
- start a microVM from kernel image, rootfs, and boot args;
- serial console first.

APPEX use: first Linux/Android boot should look like Firecracker's minimal contract, not a full emulator UI.

## Required Layers

### Necessary For Simple Linux Boot

- guest memory allocator and loader;
- bzImage or PVH/vmlinux loader;
- boot params / zero page for x86_64 Linux;
- kernel cmdline;
- optional initramfs;
- serial console output;
- one block/rootfs path if userspace is needed;
- one stable vCPU and halt/shutdown path.

### Necessary For Android Kernel Boot

- Android-compatible kernel image or boot image extraction;
- ramdisk/vendor ramdisk loading;
- cmdline with Android boot properties;
- serial/earlycon log;
- device tree or ACPI platform description;
- block devices for system/vendor/product/userdata or equivalent composite image;
- virtio transport that Android kernel supports.

### Necessary For Android Userspace

- `init` ramdisk support;
- verified enough partitions or images: system, vendor, product, userdata;
- binder/ashmem equivalents as kernel features;
- SELinux policy-compatible boot;
- persistent userdata;
- logcat collection;
- time/rtc/rng.

### Necessary For Graphical Interface

- framebuffer or virtio-gpu/gfxstream path;
- input keyboard/mouse/touch device;
- display resize/DPI bridge;
- host render process;
- event loop integration with launcher UI.

### Can Wait

- multi-vCPU;
- snapshots;
- audio;
- network acceleration;
- virtio-fs;
- GPU acceleration;
- sensors;
- clipboard;
- adb integration;
- polished UI.

## APPEX First-Log Target

The first real product milestone should not be "full Android UI". It should be:

1. APPEXHyper launches a stable single vCPU.
2. A Linux kernel prints to COM1/serial.
3. APPEX userspace captures the serial log.
4. The same path loads an Android kernel and ramdisk.
5. The first Android `init` or kernel panic log is captured.
