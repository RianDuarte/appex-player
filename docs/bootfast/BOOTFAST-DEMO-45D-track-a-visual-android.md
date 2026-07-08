# BOOTFAST-DEMO-45D-TRACK-A — Visual Android Backend for Client Demo

## Goal
Display an interactive Android environment inside the APPEX Player window WITHOUT using QEMU, without relying on APPEXHyper VMX, and with a professional appearance.

## Constraints
- QEMU: BLOCKED (explicit project rule)
- APPEXHyper VMX: NOT ready for real Android
- Must run on Windows 10/11 x64
- Must be embeddable in a single custom window
- Must support input (mouse/keyboard/touch)
- Must work reliably for a 30-min demo
- Must be documentable as "VisualBackend" (not hypervisor)

## Options Evaluated

### Option 1: scrcpy (Physical Android via USB) — RECOMMENDED MAIN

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
| Demo in 45d | Yes |
| Notes | Industry standard for Android screen mirroring. Can be embedded via window management or by using the scrcpy library (`libscrcpy`). The ADB connection can be USB or TCP/IP. |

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

## Decision

### Main Route: scrcpy (Physical Android via USB)
- Embed Android screen in APPEX Player window
- Control via ADB (click, keyboard, back/home/recent)
- USB connection for lowest latency
- TCP/IP fallback if USB unreliable

### Reserve Route: Pre-recorded Demo Video
- If no Android device available or ADB fails
- Record Android interaction as MP4
- Play inside APPEX Player window as seamless loop
- Cannot accept interactive input, but guarantees demo works
- Documented as "DemoVideoBackend"

### Emergency Reserve: WSA (if Windows 11 available)
- If physical device fails AND system is Windows 11
- Can show Android apps running
- Not as polished as scrcpy but works without additional hardware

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
