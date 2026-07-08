# BOOTFAST-DEMO-45D-MILESTONES — 45-Day Milestone Plan

## Week 1 (D-45 to D-38): Foundation

| Day | Track A | Track B |
|-----|---------|---------|
| D-45 | Choose VisualBackend (scrcpy). Set up Android device + ADB. | BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1: shared header, ABI tests |
| D-44 | scrcpy basic test: mirror Android to PC window. | ABI validation tests. Header-only release. |
| D-43 | APPEX Player UI shell: window, splash, toolbar mockup. | BOOTFAST-PLAYER-DRIVER-STATUS1: Player reads GET_STATUS |
| D-42 | UI prototype: loading bar, basic layout. | Driver status panel in Player UI. |
| D-41 | Embed scrcpy window inside Player via SetParent(). | Integration test: driver loaded + Player sees status. |
| D-40 | Test embedding stability. Fix window management. | Review and stabilize both tracks. |
| D-39 | **Milestone 1: Android visible inside Player window.** | **Milestone 1: ABI contract + driver status in Player.** |

**Checklist:**
- [ ] scrcpy works standalone
- [ ] Android visible inside Player window
- [ ] Player UI shell compiles and runs
- [ ] Loading bar visible
- [ ] Shared ABI header published
- [ ] Player reads driver status via IOCTL
- [ ] All existing APPEXHyper tests still pass

## Week 2 (D-38 to D-31): Input + Toolbar

| Day | Track A | Track B |
|-----|---------|---------|
| D-38 | Back/Home/Recents buttons functional via ADB. | Track B on hold (focus on Track A). |
| D-37 | Click-to-touch mapping (mouse → ADB touch). | Documentation updates. |
| D-36 | Keyboard input via ADB. | Performance baseline for future VMX phases. |
| D-35 | Fullscreen toggle button. | - |
| D-34 | Screenshot button (adb screencap + save). | - |
| D-33 | APK install visual (drag-and-drop or file picker). | - |
| D-32 | **Milestone 2: Input working, toolbar complete.** | **Milestone 2: Track B documented and baselined.** |

**Checklist:**
- [ ] Back button works
- [ ] Home button works
- [ ] Recents button works
- [ ] Mouse click translates to touch
- [ ] Keyboard input works
- [ ] Fullscreen toggle works
- [ ] Screenshot saves PNG
- [ ] APK install UI works (optional)

## Week 3 (D-31 to D-24): Polish + Stability

| Day | Track A | Track B |
|-----|---------|---------|
| D-31 | Presentation mode (hides toolbar, full Android). | VMX-SCAFFOLD1 prep: study VMX MSRs, plan code. |
| D-30 | Loading animation polish (logo, progress). | Code review of DEVICE-CONTRACT1. |
| D-29 | Error handling: no device, ADB disconnect. | - |
| D-28 | Fallback: pre-recorded video backend. | - |
| D-27 | Performance: optimize embedding, reduce latency. | - |
| D-26 | Test stability: 1-hour continuous run. | - |
| D-25 | **Milestone 3: Polish complete, fallback ready.** | **Milestone 3: VMX plan ready (not yet coded).** |

**Checklist:**
- [ ] Presentation mode functional
- [ ] Loading animation professional
- [ ] Error handling works (no device → clear message)
- [ ] Pre-recorded video backup works
- [ ] 1-hour stability test passed
- [ ] VMX-SCAFFOLD1 design doc complete

## Week 4 (D-24 to D-17): Final Features + Integration

| Day | Track A | Track B |
|-----|---------|---------|
| D-24 | Integration test: full workflow end-to-end. | BOOTFAST-DEMO-45D-PLAN1 review. |
| D-23 | Bugfix week. Prioritize crash/UX bugs. | Optional: VMX-SCAFFOLD1 if ahead of schedule. |
| D-22 | Bugfix. | - |
| D-21 | Bugfix. | - |
| D-20 | Rehearsal 1: full 30-min presentation. | - |
| D-19 | Fix rehearsal issues. | - |
| D-18 | **Milestone 4: Feature freeze. No new features.** | **Feature freeze applies to both tracks.** |

**Checklist:**
- [ ] All bugs triaged
- [ ] P0 bugs fixed
- [ ] Full workflow tested
- [ ] Rehearsal 1 completed
- [ ] Rehearsal issues documented and fixed
- [ ] Feature freeze declared

## Week 5 (D-17 to D-10): Hardening

| Day | Track A | Track B |
|-----|---------|---------|
| D-17 | Rehearsal 2: full run with demo script. | Rehearsal 2: driver status works offline. |
| D-16 | Fix any remaining issues. | - |
| D-15 | Performance final tuning. | - |
| D-14 | Demo environment setup (dedicated machine). | - |
| D-13 | Install all dependencies on demo machine. | - |
| D-12 | Test on demo machine. Rehearsal 3. | - |
| D-11 | **Milestone 5: Demo-ready.** | **Milestone 5: All Track A stable.** |

**Checklist:**
- [ ] Rehearsal 2 completed
- [ ] Demo machine prepared
- [ ] Dependencies installed
- [ ] Rehearsal 3 passed
- [ ] Fallback video recorded
- [ ] Demo script written and rehearsed

## Week 5.5 (D-10 to D-1): Ensaio

| Day | Task |
|-----|------|
| D-10 | Daily rehearsal. |
| D-7 | No code changes (only bugfix if crash). |
| D-5 | Evening rehearsal with full audience (team). |
| D-3 | No code at all. Only presentation practice. |
| D-2 | Hardware check. Phone charged. All cables tested. |
| D-1 | Final rehearsal. Backup everything to USB. |

## Demo Day (D-Day)

| Time | Activity |
|------|----------|
| -60min | Setup: laptop, phone, USB, projector. |
| -30min | Boot APPEXPlayer. Verify driver status. Verify Android visible. |
| -15min | Start presentation script. Ready to present. |
| 0 | GO. |
| +30min | Demo complete. Q&A. |

**Checklist:**
- [ ] Laptop charged
- [ ] Phone charged (2 devices)
- [ ] USB cable
- [ ] ADB tested
- [ ] APPEX Player opens
- [ ] Driver status visible
- [ ] Android visible
- [ ] Input works
- [ ] Fullscreen works
- [ ] Fallback video ready on desktop
- [ ] Presentation slides ready
- [ ] Backup USB drive with everything
