# BOOTFAST-ANDROID-HYPER-45D-CRITICAL-PATH — Critical Path To Android Via APPEXHyper

## Overview
The critical path goes through 11 sequential phases. Each phase must PASS before the next begins. A failure in any phase blocks Android delivery and triggers fallback planning.

## Phase Sequence

```
Week 1
├── A. DEVICE-CONTRACT1  (ABI shared header) [PASS]
└── B. PLAYER-DRIVER-STATUS1  (Player reads driver status) [PASS-OFFLINE]

Week 2
├── C. VMX-CLEAN-CAPABILITY1  (CR4.VMXE, MSR caps, feature checks) [PASS]
│   └── VMX-CAPABILITY-RUNTIME1 (0x90A runtime) [PASS]
├── D. VMX-CLEAN-VMXON-OFF1  (VMXON + VMXOFF cycle) [PASS]
└── E. VMX-CLEAN-MSR-CAPS1  (VMX MSR capability IOCTL) [PASS]

Week 3
├── F. VMCS-CLEAN-ALLOC1  (VMCS region allocation)
├── G. VMCS-CLEAN-LOADCLEAR1  (VMPTRLD, VMCLEAR)
└── H. VMCS-CLEAN-MINIMAL-SETUP1  (minimal VMCS fields)

Week 4
├── I. GUEST-CLEAN-HLT1  (VMLAUNCH with HLT guest)
└── J. GUEST-CLEAN-EXIT-TRACE1  (VM exit capture, reason decode)

Week 5
├── K. DISPLAY-CLEAN-FRAMEBUFFER1  (framebuffer/display path)
└── L. ANDROID-CLEAN-BOOT-STAGE1  (Android kernel boot experiment)

Final
├── Freeze
├── Bugfix
└── Demo
```

## Phase Details

### A. BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1
**Days:** 2-3
**Input:** Current clean core with 6 safe IOCTLs
**Output:** `include/appexhyper_ioctl.h` shared header, ABI validation tests
**Pass criteria:** All struct sizes verified, kernel and user-mode compile, no driver changes
**Blocks:** All subsequent phases depend on stable ABI

### B. BOOTFAST-PLAYER-DRIVER-STATUS1
**Days:** 1-2
**Input:** DEVICE-CONTRACT1 complete, APPEX Player project scaffolded
**Output:** APPEX Player reads driver status (GET_STATUS, GET_SAFETY_FLAGS) and displays in UI
**Pass criteria:** Player shows real driver state when loaded, "Not Available" when unloaded
**Blocks:** Player integration with driver
**Status:** PASS-OFFLINE (23/23 offline PASS, runtime test skipped — TestSigning OFF, reboot required)

### C. BOOTFAST-VMX-CLEAN-CAPABILITY1
**Days:** 2-3
**Input:** Clean core, no VMX code yet
**Output:** Read CPUID, MSR IA32_FEATURE_CONTROL, IA32_VMX_BASIC. New IOCTL GET_VMX_CAPABILITY (0x90A)
**Pass criteria:** IOCTL returns valid MSR values, no VMXON executed, no crash
**Blocks:** VMXON cannot proceed without capability verification
**Status:** PASS (35/35 offline PASS + 35/35 runtime PASS via BOOTFAST-VMX-CLEAN-CAPABILITY-RUNTIME1, VmxAllowedForNextPhase=1)

### D. BOOTFAST-VMX-CLEAN-VMXON-OFF1
**Days:** 2
**Input:** VMX capability verified
**Output:** VMXON region allocation, VMXON instruction, VMXOFF, cleanup
**Pass criteria:** VMXON succeeds, VMXOFF cleans up, no BSOD, 1 cycle PASS
**Blocks:** All VMCS/VMLAUNCH phases
**Status:** PASS (46/46 runtime PASS via BOOTFAST-VMX-CLEAN-VMXON-OFF1, CR4 restored, VmxEnabledFinal=0, VmcsAllocatedFinal=0, no BSOD)

### E. BOOTFAST-VMX-CLEAN-MSR-CAPS1
**Days:** 1-2
**Input:** VMXON working
**Output:** Expose VMX capability MSRs via GET_VMX_CAPS (VMX_TRUE_CTRL MSRs, etc.)
**Pass criteria:** MSR values correct, no crash
**Blocks:** VMCS setup needs capability MSRs
**Status:** PASS (49/49 offline, 43/43 runtime, all MSRs readable, PlannedControlsValid=1, no VMXON, no VMCS, no VMLAUNCH)

### F. BOOTFAST-VMCS-CLEAN-ALLOC1 (VMCS-CLEAN-ALLOC1)
**Days:** 2
**Input:** VMXON working, caps known
**Output:** VMCS region allocation + VMCLEAR + VMPTRLD + VMXOFF + cleanup
**Pass criteria:** 45/45 offline PASS, 70/70 runtime PASS, VMXON/VMCLEAR/VMPTRLD/VMXOFF succeeded, CR4 restored, regions freed, no BSOD
**Blocks:** VMPTRLD, VMCLEAR, VMCS setup
**Status:** PASS (VMCS-CLEAN-ALLOC1, 2026-07-10)

### G. BOOTFAST-VMCS-CLEAN-LOADCLEAR1
**Days:** 1-2
**Input:** VMCS allocated
**Output:** VMPTRLD (load VMCS), VMCLEAR (clear VMCS), VMPTRST (verify current)
**Pass criteria:** Load/clear cycle works, current VMCS pointer correct, no BSOD
**Blocks:** VMCS cannot be written without being loaded

### H. BOOTFAST-VMCS-CLEAN-MINIMAL-SETUP1
**Days:** 2-3
**Input:** VMPTRLD working
**Output:** Minimal VMCS fields: host state (segment selectors, RIP, RSP, CR0, CR3, CR4, MSR), guest state (HLT stub), VM-execution controls
**Pass criteria:** VMREAD/VMWRITE works, field values correct, no invalid VMCS state
**Blocks:** VMLAUNCH requires valid VMCS

### I. BOOTFAST-GUEST-CLEAN-HLT1
**Days:** 2
**Input:** Minimal VMCS setup complete
**Output:** First VMLAUNCH with HLT guest. Guest executes HLT, VM exit occurs. Host handles exit.
**Pass criteria:** VMLAUNCH succeeds, exit reason=12 (HLT), host resumes correctly, no BSOD, max 1 enabled-once execution
**Blocks:** All guest execution depends on this

### J. BOOTFAST-GUEST-CLEAN-EXIT-TRACE1
**Days:** 1-2
**Input:** HLT exit works
**Output:** Exit reason decoding, exit qualification logging, VMCS readback after exit
**Pass criteria:** Exit reason matches expected, qualification valid, VMCS fields readable after exit
**Blocks:** Understanding exits is prerequisite for any complex guest

### K. BOOTFAST-DISPLAY-CLEAN-FRAMEBUFFER1
**Days:** 3-4
**Input:** Guest execution stable
**Output:** Framebuffer/display path: guest writes to framebuffer, host reads via EPT, displays in APPEX Player
**Pass criteria:** Visual output from guest appears in Player window, even if simple pattern
**Blocks:** Android needs display

### L. BOOTFAST-ANDROID-CLEAN-BOOT-STAGE1
**Days:** 3-5
**Input:** Display path working
**Output:** Android kernel boots as guest (initramfs or minimal userspace). Visual output appears.
**Pass criteria:** Android kernel starts, boot messages or logo visible, no immediate crash
**Blocks:** This is the final technical milestone before demo

## What Blocks Android

Any of these failures blocks Android delivery:
- **BSOD** in any VMX phase → roll back, investigate, may miss demo
- **VMXON fails** (hardware doesn't support, or locked by BIOS) → cannot proceed
- **VMCS invalid state** on VMLAUNCH → requires VMCS debugging, may take extra days
- **VMLAUNCH error 0x7** (VM entry failure) → specific field error, fixable but time-consuming
- **Display path not ready** by Week 5 → Android visible but no visual output
- **Android kernel doesn't boot** → complex debug, may need kernel config changes

## Fallback If Android Blocked

If the critical path cannot deliver Android via APPEXHyper by demo day:
1. **scrcpy emergency fallback** (documented as such, not hypervisor)
2. **Pre-recorded demo video** (no interaction, but guaranteed visual)
3. Both explicitly labeled as "Emergency VisualBackend — not the final hypervisor backend"
