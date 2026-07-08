# BOOTFAST-DEMO-45D-RISK-REGISTER — Risk Register For 45-Day Client Demo

## Risk Table

| # | Risk | Impact | Probability | Mitigation | Plan B |
|---|------|--------|-------------|------------|--------|
| R1 | **BSOD during APPEXHyper development** | Demo failure, client confidence loss, time loss for forensics | Medium | Safe phases only (no VMX until demo freeze). Each phase build/sign/deploy/verify. 3-cycle max. | Stop driver work D-14. Focus only on visual demo. Use pre-recorded video fallback. |
| R2 | **Visual backend (scrcpy) unstable or fails** | No Android visible in demo | Medium | Test with multiple Android devices. Test USB + TCP/IP. Pre-record fallback video. | Play pre-recorded Android MP4 in window. Mark as "Demo Mode". |
| R3 | **Input latency or unreliability** | Poor demo UX | Medium | Use USB (not TCP/IP) for lowest latency. Test input thoroughly. Fall back to touch emulation. | Pre-recorded video demo without live input. |
| R4 | **Android device not available or fails during demo** | No backend for visual demo | Medium | Bring 2 Android devices (primary + backup). Have pre-recorded video ready. | Pre-recorded video loop in window. |
| R5 | **Schedule overrun (45 days insufficient)** | Incomplete demo | Medium | Strict milestone tracking. Feature freeze at D-7. Cut features if needed. | Reduce scope: remove APK install, remove screenshot, simplify toolbar. |
| R6 | **Development environment issues (WDK, signing, certs)** | Cannot build or load driver | Low | Existing validated build chain. Certs already installed. Scripts automated. | Skip driver status panel. Demo without driver loaded (show "Not Available"). |
| R7 | **Poor visual quality of backend** | Unprofessional appearance | Low | scrcpy supports 1080p+ at high bitrate. Test and tune. | Adjust bitrate, resolution. Pre-record at highest quality. |
| R8 | **Client expects hypervisor-ready Android** | Overpromise, underdeliver | Medium | Explicitly document demo scope. Demo shows Android via real device (scrcpy), not hypervisor. Architecture allows future upgrade. | Rehearse explanation: "This is the VisualBackend prototype. The real hypervisor backend will replace it in production." |
| R9 | **Network dependency for ADB TCP/IP** | Connection drops during demo | Medium | Use USB as primary. TCP/IP only as fallback. Test USB stability beforehand. | Bring short USB cable. Test ADB over USB at venue. |
| R10 | **Windows security/antivirus blocks scrcpy or ADB** | Backend fails to start | Low | Pre-configure Windows demo machine. Add exclusions. Test in clean environment. | Pre-recorded video. No live ADB. |
| R11 | **scrcpy embedding in custom window fails** | Separate window appears, breaking "single window" requirement | Low-Medium | scrcpy supports `--window-borderless` and `--window-title`. Use `SetParent()` Win32 API to embed. Test early. | Fallback: scrcpy in separate window, APPEX Player as launcher. Accept slightly lower polish. |
| R12 | **Power outage / hardware failure during demo** | Complete demo failure | Very Low | Battery backup for laptop. Pre-charged phone. | Pre-recorded video on laptop. No live demo needed. |
| R13 | **WSA deprecated completely before demo** | Reserve route unavailable | Low | WSA is reserve only (not primary). Main route is scrcpy. | scrcpy works without WSA. |
| R14 | **Physical Android device USB debugging blocked by enterprise policy** | ADB connection blocked | Low | Use personal Android device, not corporate. Test at venue beforehand. | TCP/IP ADB on same network. Or pre-recorded video. |
| R15 | **Confusion between demo visual backend and real hypervisor** | Client misinterprets demo as final product | Medium | Clear documentation, code comments, UI labels: "VisualBackend", not "Hypervisor". Presentation script explicitly states this is the VisualBackend prototype. | Include slide in demo that explains architecture: "VisualBackend (now) vs APPEXHyper (future)". |
