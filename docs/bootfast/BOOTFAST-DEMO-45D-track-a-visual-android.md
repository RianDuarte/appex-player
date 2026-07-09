# BOOTFAST-DEMO-45D-TRACK-A — Visual Android Backend for Client Demo

> **CORREÇÃO ESTRATÉGICA:** Este documento foi substituído pelo replan.
> A rota principal oficial é APPEXHyper rodando Android diretamente, NÃO scrcpy.
> scrcpy está rebaixado para **fallback interno de emergência apenas**, nunca apresentado como hypervisor ou entrega principal.
> Consulte `BOOTFAST-ANDROID-HYPER-45D-replan1.md` e `BOOTFAST-ANDROID-HYPER-45D-critical-path.md`.
>
> Este documento é mantido como registro histórico da análise de backend visual.

## Goal (HISTORICAL — scrcpy-era plan, superseded)
Display an interactive Android environment inside the APPEX Player window WITHOUT using QEMU, without relying on APPEXHyper VMX, and with a professional appearance.

## Constraints (HISTORICAL)
- QEMU: BLOCKED (explicit project rule)
- APPEXHyper VMX: NOT ready for real Android (was true at the time; replan now targets APPEXHyper Android)
- Must run on Windows 10/11 x64
- Must be embeddable in a single custom window
- Must support input (mouse/keyboard/touch)
- Must work reliably for a 30-min demo
- Must be documentable as "VisualBackend" (not hypervisor)

## Options Evaluated

### Option 1: scrcpy (Physical Android via USB) — RELEGATED TO EMERGENCY FALLBACK ONLY

| Criteria | Assessment |
|----------|------------|
| Description | Open-source screen mirroring + control via ADB over USB |
| License | Apache 2.0 (Genymobile) |
| Platform | Windows, macOS, Linux |
| Latency | <50ms (USB), <200ms (TCP/IP) |
| Quality | 1080p+ at 30-120fps |
| Embeddable | Yes (`--window-borderless`, or wrap via libscrcpy, or capture via virtual display) |
| Input | Full: mouse, keyboard, swipe, drag |
| Fullscreen | Yes |
| Android required | Physical Android device (phone/tablet, any brand, USB debugging enabled) |
| Setup time | ~1 hour (install ADB, enable USB debugging, test connection) |
| Stability | Very high (mature project, millions of users) |
| Dependencies | ADB (part of Android SDK or standalone), USB driver |
| QEMU | No |
| Demo in 45d | Yes (but NOT as main delivery — emergency only) |
| Notes | **RELEGATED TO EMERGENCY FALLBACK.** See replan. scrcpy must never be presented as hypervisor or main delivery. |

### Option 2: WSA (Windows Subsystem for Android)

| Criteria | Assessment |
|----------|------------|
| Description | Microsoft's Android runtime for Windows 11 |
| License | Microsoft proprietary (free) |
| Platform | Windows 11 only |
| Latency | Native (Hyper-V based) |
| Embeddable | Partially (apps run in separate windows, can be captured) |
| Input | Full |
| Dependencies | Windows 11, enabled via Windows Features |
| Stability | Moderate (being deprecated, may not receive updates) |
| QEMU | No (Hyper-V based) |
| Demo in 45d | Yes, but risky due to deprecation |
| Notes | Microsoft announced deprecation. May not be available for all Windows 11 installs. Cannot easily show "Android booting" — only apps. |

### Option 3: ADB Direct (Raw Mirror)

| Criteria | Assessment |
|----------|------------|
| Description | `adb exec-out screenrecord` piped to media player |
| License | Apache 2.0 |
| Platform | Windows |
| Latency | High (200-500ms) |
| Embeddable | Yes (capture H264 stream) |
| Input | No built-in (must implement separately via ADB input commands) |
| Dependencies | ADB, FFmpeg |
| Stability | Low (no control protocol, screenrecord has overhead) |
| QEMU | No |
| Demo in 45d | Technically possible but poor UX |
| Notes | Inferior to scrcpy in every way for this purpose |

### Option 4: Physical Android via HDMI Capture Card

| Criteria | Assessment |
|----------|------------|
| Description | Hardware capture card captures Android HDMI output |
| Latency | <50ms (hardware) |
| Embeddable | Yes (capture card as webcam/video source) |
| Input | Not via HDMI (must use ADB or separate input) |
| Dependencies | Capture card hardware, HDMI adapter for Android |
| Cost | $20-200 for capture card |
| Notes | Good quality, but input must go through ADB. Two cables required. Not as clean as scrcpy. |

### Option 5: Android x86 on Bare Metal (Separate Machine)

| Criteria | Assessment |
|----------|------------|
| Description | Android-x86 installed on separate PC/VM |
| Platform | Separate machine or dual-boot |
| Embeddable | Via network stream (scrcpy over TCP/IP or VNC) |
| Stability | Moderate (hardware compatibility varies) |
| Dependencies | Separate machine, network |
| Notes | Overkill for a demo. RDP/VNC latency. Not recommended. |

### Option 6: Redroid (Remote Android Docker)

| Criteria | Assessment |
|----------|------------|
| Description | Android in Docker container, displayed via network |
| Platform | Linux host (can run via WSL2 on Windows) |
| Latency | High over network |
| Embeddable | Via VNC/WebRTC |
| Dependencies | Docker, WSL2 on Windows |
| Stability | Moderate |
| QEMU | No (uses cgroups/namespaces, but Kernel same as host) |
| Notes | Complex setup for a demo. Network display adds latency. Not recommended for 45d. |

## Decision (HISTORICAL — Superseded by replan)

### Main Route (OBSOLETE): scrcpy was main — now relegated to emergency fallback
Per replan `BOOTFAST-ANDROID-HYPER-45D-REPLAN1`, the main route is now **APPEXHyper Android directly**.

scrcpy only exists as an **emergency internal fallback** if the APPEXHyper Android path fails in time for the demo. It is never to be presented as the hypervisor or main delivery.

### Emergency Fallback: scrcpy (Physical Android via USB)
- If APPEXHyper Android path fails before demo day
- Embed Android screen in APPEX Player window
- Control via ADB (click, keyboard, back/home/recent)
- USB connection for lowest latency
- TCP/IP fallback if USB unreliable
- Documented internally as "EmergencyVisualBackend" — NEVER as APPEXHyper

### Emergency Fallback Reserve: Pre-recorded Demo Video
- If APPEXHyper AND scrcpy both fail
- Record Android interaction as MP4
- Play inside APPEX Player window as seamless loop
- Documented as "DemoVideoBackend"

### WSA (if Windows 11 available — lowest priority)
- If all else fails AND system is Windows 11

## APPEX Player UI Requirements

- Main window: borderless, resizable, single window
- Loading phase: splash logo + progress bar (fake or real backend detection)
- Android view: embedded video/stream panel filling main area
- Toolbar: right side, vertical, with icons for Back/Home/Recents/Fullscreen/Screenshot
- Status bar: bottom, showing driver status and backend status
- Presentation mode: hides toolbar, fullscreen Android view

## Input Requirements

- Click on Android view → translates to touch at coordinates via ADB
- Keyboard input → sent via ADB or HID
- Back button → `adb shell input keyevent KEYCODE_BACK`
- Home button → `adb shell input keyevent KEYCODE_HOME`
- Recents button → `adb shell input keyevent KEYCODE_APP_SWITCH`

## Integration Strategy

- scrcpy process launched with `--window-borderless --window-title "APPEXPlayerAndroid"` or similar
- APPEX Player detects scrcpy window and embeds via `SetParent()` (Windows API)
- Alternatively, wrap scrcpy's server + client in a library call
- ADB commands sent via `System.Diagnostics.Process` for input
- Backend status polled via ADB `adb shell dumpsys` or connectivity checks

## PASS Criteria for Track A

- Android visible inside APPEX Player window
- Click interaction works (touch at mouse coordinates)
- Keyboard input works
- Back/Home/Recents buttons function
- Loading screen transitions smoothly
- Toolbar visible and functional
- Fullscreen mode works
- Screenshot saves PNG
- 30-minute demo stability
- No QEMU
- No APPEXHyper VMX dependency
