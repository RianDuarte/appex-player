# BOOTFAST-ANDROID-HYPER-45D-RISK-REGISTER — APPEXHyper-First Risk Register

## Risk Table

| # | Risk | Impact | Probability | Mitigation | Containment |
|---|------|--------|-------------|------------|-------------|
| R1 | **BSOD during VMX phase** (stack overflow, page fault, VMX crash) | Time lost, demo risk, client confidence shaken | Medium-High | Each VMX phase builds/signs/deploys/verifies. Max 3 cycles. PDB/MAP preserved. Stack guard. | Stop immediately. Preserve dump. Roll back to last known good. Fall back to scrcpy emergency. |
| R2 | **VMXON fails** (hardware unsupported, locked by BIOS, CR4.VMXE blocked) | Entire hypervisor path blocked | Low-Medium | Verify capability early (Week 2). Check MSR IA32_FEATURE_CONTROL. Test on target hardware. | If locked: check BIOS settings. If unsupported: use fallback. |
| R3 | **VMLAUNCH error 0x7** (VM entry failure with invalid guest/host state) | Guest launch blocked, debug cycle needed | Medium | Minimal VMCS setup. Validate each field. Use VMREAD to verify. Check Intel SDM for error codes. | Read VM-instruction error field. Fix specific field. Re-verify VMCS. |
| R4 | **VMCS invalid state on VMLAUNCH** (valid=0 in VMCS) | Guest cannot execute | Medium | Clear VMCS before first launch. Set valid=1. Verify with VMPTRST. | Re-allocate VMCS. Start fresh with verified fields. |
| R5 | **Display/framebuffer path not ready by Week 5** | Android visible but no visual output | Medium | Start framebuffer planning early. EPT setup for guest physical memory. Simple pattern test first. | Show boot log/serial output instead of framebuffer. Client can see Android boot progress textually. |
| R6 | **Android kernel does not boot as guest** (crash at paging, timer, interrupt, GIC) | No Android to show | High | Start with minimal kernel config. Disable unnecessary drivers. Use initramfs. Test in QEMU first for kernel config (NOT as runtime, only for config). | Strip kernel config to minimal. Use Android bootimage without Android framework. Show kernel booting, not full UI. |
| R7 | **Schedule overrun** (45 days insufficient) | Incomplete demo | High | Strict milestone tracking. Feature freeze D-7. Cut features (screenshot, APK install, polish). | Present what's ready. Show kernel boot with textual output. Full Android UI can be deferred. |
| R8 | **Hardware insufficient for VMX** (older CPU, no VT-x) | APPEXHyper cannot run | Low | Verify on demo machine early. Most modern x64 CPUs support VT-x. | Fallback: demo on dev machine. Bring own laptop for demo. |
| R9 | **Client expects polished Android UI, not kernel boot** | Mismatched expectations | Medium | Set expectations early: "Android booting via hypervisor — the UI layer will follow." Show roadmap. | Prepare explanation of hypervisor-first approach. Show kernel boot as technical achievement. |
| R10 | **scrcpy documented as primary in old docs** (confusion) | Internal confusion about delivery route | Low | Update all docs explicitly. Replan1 supersedes Plan1. | Clear deprecation notice in old docs. |
| R11 | **PDB/MAP not preserved during rushed VMX phase** | No debug info for BSOD | Low | Build script enforces PDB/MAP preservation. | If lost: rebuild from same source with same hash. |
| R12 | **ACPI/power management issues on VMXON** (platforms with unknown MSRs) | VMXON fails on specific hardware | Low | Use standard MSR save/restore. Test on multiple machines. | Document known-good platforms. Test demo machine early. |
| R13 | **Toolchain/Signing issues block deployment** | Cannot test on real hardware | Low | Existing certs and scripts validated. WDK version pinned. | Use last known good build chain. |
| R14 | **EPT configuration bugs cause guest memory issues** | Guest crashes on memory access | Medium | Use identity mapping first. Validate with simple memory test guest. | Debug EPT violation exits. Read exit qualification. |
| R15 | **Interrupt injection into guest causes hang** | Guest stuck, no progress | Medium | Block external interrupts initially. Use HLT loop. | Mask interrupts in VM-entry controls. Only unmask when ready. |
