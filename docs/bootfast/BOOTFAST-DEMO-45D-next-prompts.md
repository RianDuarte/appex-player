# BOOTFAST-DEMO-45D-NEXT-PROMPTS — Next Phase Sequence

> **CORREÇÃO ESTRATÉGICA:** Este plano de prompts foi substituído.
> Consulte `BOOTFAST-ANDROID-HYPER-45D-next-prompts.md` para a sequência APPEXHyper-first.
> A sequência abaixo é histórica (scrcpy-era). Mantida como registro.
>
> A sequência vigente prioriza DEVICE-CONTRACT1 → VMX phases → DISPLAY → ANDROID.
> scrcpy não é fase principal.

## Order Of Execution (HISTORICAL)

The following phases were planned before the replan. They are superseded.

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

### 3. BOOTFAST-DEMO-VISUAL-BACKEND-CHOICE1 (CANCELLED — replaced by VMX-first path)

**Objective (historical):** Implement the chosen VisualBackend (scrcpy integration).
- Install scrcpy and ADB.
- Create VisualBackend wrapper class/module in APPEX Player.
- Embed scrcpy window inside Player.
- Test USB and TCP/IP modes.

**Proibições (historical):** Nenhum QEMU. Nenhum VMX da APPEXHyper para backend.

---

### 4. BOOTFAST-PLAYER-VISUAL-SHELL1

**Objective:** Build complete APPEX Player UI shell.
- Splash with logo + loading bar.
- Main window with toolbar (Back/Home/Recents/Fullscreen/Screenshot).
- Status bar (driver + backend).
- Presentation mode.

**Proibições:** Nenhum backend real. Pode usar mock Android.

---

### 5. BOOTFAST-DEMO-ANDROID-VISUAL-PROTOTYPE1 (CANCELLED — replaced by DISPLAY-FRAMEBUFFER1)

**Objective (historical):** Full integration of VisualBackend + Player UI.
- Android visible in Player.
- Input working.
- Toolbar buttons functional.
- Fullscreen toggle.
- Screenshot.
- Fallback video backend.

**Proibições (historical):** Nenhum VMX. Nenhum hypervisor.

---

### 6. BOOTFAST-DEMO-PRESENTATION-MODE1 (CANCELLED — superseded by Player UI phases)

**Objective (historical):** Polish presentation mode.
- Hide toolbar.
- Fullscreen Android.
- Keyboard shortcuts.
- Clean exit.
- Rehearsal script.

**Proibições (historical):** Nenhuma mudança no driver.

---

## Parallel Tracks (HISTORICAL — now part of critical path)

The following were previously "after demo" phases. In the replan, they are THE critical path and must complete BEFORE demo:

- VMX-SCAFFOLD1 → now VMX-CLEAN-VMXON-OFF1 (Phase D)
- VMCS-ALLOC1 → now VMCS-CLEAN-ALLOC1 (Phase F)
- VMCS-SETUP1 → now VMCS-CLEAN-MINIMAL-SETUP1 (Phase H)
- VMLAUNCH-HLT1 → now GUEST-CLEAN-HLT1 (Phase I)

## Priority Matrix (HISTORICAL)

| Phase | Depends On | Must Be Before Demo |
|-------|------------|---------------------|
| DEVICE-CONTRACT1 | — | Optional (nice to have) |
| PLAYER-DRIVER-STATUS1 | DEVICE-CONTRACT1 | Optional |
| VISUAL-BACKEND-CHOICE1 | — | Yes (CANCELLED) |
| PLAYER-VISUAL-SHELL1 | VISUAL-BACKEND-CHOICE1 | Yes |
| ANDROID-VISUAL-PROTOTYPE1 | PLAYER-VISUAL-SHELL1 | Yes |
| PRESENTATION-MODE1 | ANDROID-VISUAL-PROTOTYPE1 | Yes |
| VMX phases | After demo | No |

**This matrix is obsolete.** The replan requires ALL VMX phases before demo.

## Recommended Initial Focus (HISTORICAL)

Start with **BOOTFAST-DEMO-VISUAL-BACKEND-CHOICE1** and **BOOTFAST-PLAYER-VISUAL-SHELL1** in parallel, since they have no dependency on each other initially.

DEIVCE-CONTRACT1 can run in background or be deferred to after demo if time is tight.
