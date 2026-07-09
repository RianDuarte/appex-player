# BOOTFAST-DEMO-45D-PLAN1 — Dual Track Delivery Plan For Client Demo

> **CORREÇÃO ESTRATÉGICA:** Este plano foi substituído pelo **BOOTFAST-ANDROID-HYPER-45D-REPLAN1**.
> O replan reposiciona APPEXHyper como rota única oficial para entrega de Android.
> scrcpy não é mais rota principal — é fallback interno de emergência, nunca apresentado como hypervisor.
> QEMU continua bloqueado.
> Consulte `BOOTFAST-ANDROID-HYPER-45D-replan1.md` para o plano vigente.
>
> Este documento é mantido como registro histórico do planejamento anterior.

## Objective (HISTORICAL)
Deliver a visually compelling APPEX Player client demo within ~45 days showing Android running inside a professional window, while safely evolving the real APPEXHyper hypervisor without risk of BSOD or regression.

## Deadline (HISTORICAL)
45 days from start. Hard freeze at D-7 for bugfix and rehearsal.

## Dual-Track Strategy

### Track A — Demo Cliente (Visual)
- APPEX Player with embedded Android display
- Professional UI: logo, loading bar, toolbar, fullscreen
- Android visible inside a single window (no external Android emulator window)
- Input: click, keyboard, back/home/recent buttons
- Screenshot capability
- APK install visual
- Presentation mode
- Uses a safe VisualBackend (NOT APPEXHyper VMX, NOT QEMU)
- Can be replaced by real APPEXHyper backend later without architecture change

### Track B — APPEXHyper Real (Safe Hypervisor)
- Continue clean core evolution
- No VMX until ABI/contract stable
- No dangerous code until RT block explicitly lifted
- RuntimeAllowed=0, FinalHardBlock=1 remain in place
- Each phase: build, sign, deploy, verify, 3-cycle runtime
- Android real only after safe VMX/VMLAUNCH proven

## What Will Be Presented To Client
- APPEX Player desktop application
- Android running inside APPEX Player window
- Loading animation and professional splash
- Toolbar with navigation and utility buttons
- Physical Android device (or reserve) as backend
- Driver status panel showing APPEXHyper health
- Backend status panel showing VisualBackend health
- Demonstration of app switching, UI interaction

## What Will NOT Be Promised
- Custom hypervisor running Android (the Android runs on real device or WSA)
- Full hardware acceleration via hypervisor
- Android gaming performance
- Multiple Android instances in production
- Linux guest support
- VMX-level security guarantees
- Production-ready hypervisor

## Definition of Success
- Track A: 30 minutes of stable demo with Android visible, interactive, and responsive
- Track B: APPEXHyper clean with safe ABI, no regressions, no BSOD
- Client can see APPEX Player as a real product
- Architecture allows future swap to real APPEXHyper backend

## Risk Freeze
- 7 days before demo: no new features, only bugfix
- 3 days before demo: no code changes, only rehearsal
- Demo day: dedicated hardware, pre-tested setup, offline fallback video

## Next Steps
1. Choose VisualBackend (see Track A doc)
2. Build APPEX Player UI shell
3. Integrate backend
4. Polish
5. Rehearse
