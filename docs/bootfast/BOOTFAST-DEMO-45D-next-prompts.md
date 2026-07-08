# BOOTFAST-DEMO-45D-NEXT-PROMPTS — Next Phase Sequence

## Order Of Execution

The following phases should be executed sequentially. Each phase waits for the previous to complete with PASS before starting.

---

### 1. BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1

**Objective:** Create shared IOCTL header consumable by kernel and user-mode.
Create `include/appexhyper_ioctl.h` with all struct and IOCTL definitions.
Add ABI validation tests (sizeof, offsets).
No driver changes.
No VMX.

**Proibições:** Nenhuma mudança no driver. Nenhum VMX. Nenhum runtime.

---

### 2. BOOTFAST-PLAYER-DRIVER-STATUS1

**Objective:** APPEX Player reads GET_STATUS and GET_SAFETY_FLAGS from driver.
Display driver status in UI panel.
If driver not loaded: "Driver: Not Available".
If driver loaded: show real status (DriverLoaded, DeviceReady, VmxEnabled, etc.).

**Proibições:** Nenhuma mudança no driver. Nenhum VMX. Nenhum runtime.

---

### 3. BOOTFAST-DEMO-VISUAL-BACKEND-CHOICE1

**Objective:** Implement the chosen VisualBackend (scrcpy integration).
- Install scrcpy and ADB.
- Create VisualBackend wrapper class/module in APPEX Player.
- Embed scrcpy window inside Player.
- Test USB and TCP/IP modes.

**Proibições:** Nenhum QEMU. Nenhum VMX da APPEXHyper para backend.

---

### 4. BOOTFAST-PLAYER-VISUAL-SHELL1

**Objective:** Build complete APPEX Player UI shell.
- Splash with logo + loading bar.
- Main window with toolbar (Back/Home/Recents/Fullscreen/Screenshot).
- Status bar (driver + backend).
- Presentation mode.

**Proibições:** Nenhum backend real. Pode usar mock Android.

---

### 5. BOOTFAST-DEMO-ANDROID-VISUAL-PROTOTYPE1

**Objective:** Full integration of VisualBackend + Player UI.
- Android visible in Player.
- Input working.
- Toolbar buttons functional.
- Fullscreen toggle.
- Screenshot.
- Fallback video backend.

**Proibições:** Nenhum VMX. Nenhum hypervisor.

---

### 6. BOOTFAST-DEMO-PRESENTATION-MODE1

**Objective:** Polish presentation mode.
- Hide toolbar.
- Fullscreen Android.
- Keyboard shortcuts.
- Clean exit.
- Rehearsal script.

**Proibições:** Nenhuma mudança no driver.

---

## Parallel Tracks (After Demo)

The following can start AFTER demo freeze (D-14) or after demo delivery:

### BOOTFAST-CORE-CLEAN-VMX-SCAFFOLD1

**Objective:** VMXON/VMXOFF scaffolding.
- CR4.VMXE check.
- VMXON region allocation.
- VMXON + VMXOFF cycle.
- No guest, no VMLAUNCH.

### BOOTFAST-CORE-CLEAN-VMCS-ALLOC1

**Objective:** VMCS allocation and basic VMREAD/VMWRITE.

### BOOTFAST-CORE-CLEAN-VMCS-SETUP1

**Objective:** Minimal VMCS setup with HLT guest.

### BOOTFAST-CORE-CLEAN-VMLAUNCH-HLT1

**Objective:** First VMLAUNCH with HLT instruction.

---

## Priority Matrix

| Phase | Depends On | Must Be Before Demo |
|-------|------------|---------------------|
| DEVICE-CONTRACT1 | — | Optional (nice to have) |
| PLAYER-DRIVER-STATUS1 | DEVICE-CONTRACT1 | Optional |
| VISUAL-BACKEND-CHOICE1 | — | Yes |
| PLAYER-VISUAL-SHELL1 | VISUAL-BACKEND-CHOICE1 | Yes |
| ANDROID-VISUAL-PROTOTYPE1 | PLAYER-VISUAL-SHELL1 | Yes |
| PRESENTATION-MODE1 | ANDROID-VISUAL-PROTOTYPE1 | Yes |
| VMX phases | After demo | No |

## Recommended Initial Focus

Start with **BOOTFAST-DEMO-VISUAL-BACKEND-CHOICE1** and **BOOTFAST-PLAYER-VISUAL-SHELL1** in parallel, since they have no dependency on each other initially.

DEIVCE-CONTRACT1 can run in background or be deferred to after demo if time is tight.
