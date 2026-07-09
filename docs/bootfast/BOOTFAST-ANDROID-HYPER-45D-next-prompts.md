# BOOTFAST-ANDROID-HYPER-45D-NEXT-PROMPTS — APPEXHyper-First Prompt Sequence

## Execution Order (Sequential)

Each prompt must PASS before the next starts.

---

### A. BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1

**Objective:** Create shared IOCTL header (`include/appexhyper_ioctl.h`) consumable by both kernel and user-mode. Define all structs and IOCTL codes. Add ABI validation tests.

**Input:** Clean core with 6 IOCTLs (0x900, 0x901, 0x902, 0x906, 0x907, 0x908)
**Output:** `include/appexhyper_ioctl.h`, ABI test executable, no driver binary changes
**Pass criteria:** All struct sizes and offsets verified. Kernel and user-mode compile from same header. No changes to driver .c/.h.
**Risks:** None (no VMX, no runtime, no driver load)

---

### B. BOOTFAST-PLAYER-DRIVER-STATUS1

**Objective:** APPEX Player calls GET_STATUS and GET_SAFETY_FLAGS from the driver and displays results in UI panel.

**Input:** DEVICE-CONTRACT1 complete, APPEX Player project scaffold (UI only, no backend)
**Output:** Player shows real driver state when APPEXHyper is loaded; shows "Not Available" when driver is absent
**Pass criteria:** UI compiles, runs, reads driver state correctly. Test with driver loaded and unloaded.
**Risks:** None (no VMX, no runtime change)

---

### C. BOOTFAST-VMX-CLEAN-CAPABILITY1

**Objective:** Add VMX capability detection to clean core. Read CR4.VMXE, IA32_FEATURE_CONTROL MSR, VMX basic MSRs. New IOCTL GET_VMX_CAPS (0x910). No VMXON yet.

**Input:** Clean core, no VMX code
**Output:** GET_VMX_CAPS returns MSR values, feature availability flags. Test: verify on real hardware.
**Pass criteria:** IOCTL returns valid data, no VMXON executed, no crash, 3 cycles PASS
**Risks:** None (read-only MSR access, no instruction execution)

---

### D. BOOTFAST-VMX-CLEAN-VMXON-OFF1

**Objective:** VMXON + VMXOFF cycle on clean core. Allocate VMXON region (4KB aligned, nonpaged). Execute VMXON instruction. VMXOFF on cleanup.

**Input:** VMX-CLEAN-CAPABILITY1 passed, hardware supports VMX
**Output:** VMXON succeeds, VMXOFF succeeds, region freed on unload. Per-CPU tracking.
**Pass criteria:** VMXON returns success, VMXOFF cleans up, region freed, no BSOD, 3 cycles PASS
**Risks:** R1 (BSOD), R2 (VMXON fails), R12 (platform issues)

---

### E. BOOTFAST-VMX-CLEAN-MSR-CAPS1

**Objective:** Expose VMX capability MSRs via GET_VMX_CAPS (expand to include TRUE_CTRL MSRs, VMX_MISC, etc.). Read and validate.

**Input:** VMXON-WORKING
**Output:** Full VMX MSR capability set readable from user-mode
**Pass criteria:** All MSRs readable, values match Intel SDM expected format, 3 cycles PASS
**Risks:** Low (read-only)

---

### F. BOOTFAST-VMCS-CLEAN-ALLOC1

**Objective:** VMCS region allocation (4KB aligned, nonpaged). Per-CPU VMCS pointer array. Allocation/deallocation lifecycle.

**Input:** VMXON working, caps known
**Output:** VMCS region allocated and tracked. IOCTL to allocate VMCS returns GPA/HPA.
**Pass criteria:** Allocation succeeds, deallocation frees, multiple alloc-free cycles, no leak, 3 cycles PASS
**Risks:** R1 (BSOD from memory corruption)

---

### G. BOOTFAST-VMCS-CLEAN-LOADCLEAR1

**Objective:** VMPTRLD (load VMCS as current), VMCLEAR (clear VMCS state), VMPTRST (read current pointer).

**Input:** VMCS-ALLOC1 passed
**Output:** Load/clear cycle works. Current VMCS pointer verified.
**Pass criteria:** VMPTRLD succeeds, VMPTRST returns correct address, VMCLEAR succeeds, 3 cycles PASS
**Risks:** R1 (BSOD), R4 (VMCS corrupt state)

---

### H. BOOTFAST-VMCS-CLEAN-MINIMAL-SETUP1

**Objective:** Write minimal VMCS fields for a HLT guest: host state (segments, RIP, RSP, CR0, CR3, CR4, MSRs), guest state (HLT stub), VM-execution controls.

**Input:** VMPTRLD working
**Output:** VMCS fields written. VMREAD verifies each field. Valid=1 set.
**Pass criteria:** All fields writeable, readable, values correct, valid=1, no invalid VMCS state, 3 cycles PASS
**Risks:** R3 (VMLAUNCH error from bad VMCS state — caught here before launch)

---

### I. BOOTFAST-GUEST-CLEAN-HLT1

**Objective:** First VMLAUNCH. Guest executes HLT. VM exit occurs. Host handles exit. Only ONE enabled execution per cycle.

**Input:** MINIMAL-SETUP1 passed
**Output:** VMLAUNCH executes, exit reason captured, host resumes
**Pass criteria:** VMLAUNCH succeeds (not VMFail), exit reason=12 (HLT), exit qualification valid, host continues, no BSOD, max 1 execution per cycle
**Risks:** R3 (VMLAUNCH error), R4 (invalid VMCS), R1 (BSOD from guest state)

---

### J. BOOTFAST-GUEST-CLEAN-EXIT-TRACE1

**Objective:** Comprehensive exit tracing. Decode exit reason, exit qualification, VMCS readback after exit. Log all fields.

**Input:** HLT exit working
**Output:** Exit reason decoded to string, qualification parsed, full VMCS readback logged
**Pass criteria:** Exit reason 12 correctly decoded, qualification shows HLT, all VMCS fields readable post-exit, 3 cycles PASS
**Risks:** Low (passive reading after exit)

---

### K. BOOTFAST-DISPLAY-CLEAN-FRAMEBUFFER1

**Objective:** Set up display path. Guest writes to framebuffer in guest physical memory. Host reads via EPT mapping. APPEX Player displays.

**Input:** Exit tracing working, EPT basics understood
**Output:** Guest framebuffer visible in APPEX Player window
**Pass criteria:** Simple pattern from guest appears in Player, no corruption, acceptable framerate
**Risks:** R5 (framebuffer path not ready), R14 (EPT bugs)

---

### L. BOOTFAST-ANDROID-CLEAN-BOOT-STAGE1

**Objective:** Boot Android kernel as guest. Minimal initramfs. Kernel output visible via framebuffer or serial.

**Input:** Display path working
**Output:** Android kernel starts, boot messages/logo visible
**Pass criteria:** Kernel executes, console output or logo visible, no immediate crash within 5 seconds
**Risks:** R6 (Android doesn't boot), R9 (expectations mismatch)

---

## Priority Matrix

| Phase | Depends On | Must Complete Pre-Demo |
|-------|------------|----------------------|
| DEVICE-CONTRACT1 | — | Yes |
| PLAYER-DRIVER-STATUS1 | A | Yes |
| VMX-CAPABILITY1 | A | Yes |
| VMX-VMXON-OFF1 | C | Yes |
| VMX-MSR-CAPS1 | D | Yes |
| VMCS-ALLOC1 | E | Yes |
| VMCS-LOADCLEAR1 | F | Yes |
| VMCS-MINIMAL-SETUP1 | G | Yes |
| GUEST-HLT1 | H | Yes |
| GUEST-EXIT-TRACE1 | I | Yes |
| DISPLAY-FRAMEBUFFER1 | J | Yes |
| ANDROID-BOOT1 | K | Yes |

All 12 phases must complete for the full APPEXHyper Android demo. If time runs short, the last deliverable (Android boot) can be shown as kernel-only (no UI) and still demonstrate technical progress.
