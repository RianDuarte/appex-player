# APPEXPlayer — Arquitetura do Sistema

## Visão Geral

Emulador Android para Windows com foco em **altíssimo desempenho para jogos competitivos** (Free Fire). Engine própria, modular, sem dependência de ADB, VNC, screencap ou soluções temporárias.

---

## Stack Tecnológica

| Camada | Tecnologia | Versão |
|--------|-----------|--------|
| Core | C++ | C++20 |
| UI | C# / WinUI 3 | .NET 8 |
| Virtualização | WHPX + Hyper-V APIs | Windows 10+ |
| Renderização | Vulkan 1.3 / DirectX 12 | Última |
| Input | Windows Raw Input | Win32 |
| Sistema Convidado | AOSP Android | 11 (API 30) |
| Agent (no Android) | Java/Kotlin | JDK 11 |
| Build | CMake + MSBuild | Última |
| Testes | Google Test / C# xUnit | — |

---

## Estrutura de Pastas

```
APPEXPlayer/
│
├── launcher-ui/                        # WinUI 3 — Interface do usuário
│   ├── AppexLauncher/                  # Projeto principal WinUI 3
│   │   ├── App.xaml / App.xaml.cs
│   │   ├── MainWindow.xaml / .cs
│   │   ├── Views/
│   │   │   ├── HomeView.xaml / .cs
│   │   │   ├── LibraryView.xaml / .cs
│   │   │   ├── SettingsView.xaml / .cs
│   │   │   ├── KeymapperView.xaml / .cs
│   │   │   ├── ProfileView.xaml / .cs
│   │   │   ├── LoadingView.xaml / .cs
│   │   │   └── OverlayView.xaml / .cs
│   │   ├── ViewModels/
│   │   │   ├── HomeViewModel.cs
│   │   │   ├── LibraryViewModel.cs
│   │   │   ├── SettingsViewModel.cs
│   │   │   ├── KeymapperViewModel.cs
│   │   │   ├── ProfileViewModel.cs
│   │   │   ├── LoadingViewModel.cs
│   │   │   └── OverlayViewModel.cs
│   │   ├── Models/
│   │   │   ├── GameModel.cs
│   │   │   ├── ProfileModel.cs
│   │   │   ├── KeymapModel.cs
│   │   │   └── SettingsModel.cs
│   │   ├── Services/
│   │   │   ├── IpcClient.cs           # IPC com engine-core
│   │   │   ├── UpdateService.cs
│   │   │   └── LibraryService.cs
│   │   ├── Controls/
│   │   │   ├── GameCard.xaml / .cs
│   │   │   ├── FpsOverlay.xaml / .cs
│   │   │   └── PerformanceWidget.xaml / .cs
│   │   └── Assets/
│   │       ├── Styles/
│   │       ├── Icons/
│   │       └── Fonts/
│   └── AppexLauncher.Tests/
│       └── ...
│
├── engine-core/                        # C++20 — Módulo central
│   ├── include/engine-core/
│   │   ├── Engine.hpp                 # Ponto de entrada
│   │   ├── ModuleManager.hpp          # Gerenciamento de módulos
│   │   ├── EventBus.hpp               # Barramento de eventos
│   │   ├── ConfigManager.hpp          # Gerenciamento de configuração
│   │   ├── Logger.hpp                 # Logging estruturado
│   │   ├── IpcServer.hpp              # IPC com launcher-ui
│   │   └── Types.hpp                  # Tipos compartilhados
│   ├── src/
│   │   ├── Engine.cpp
│   │   ├── ModuleManager.cpp
│   │   ├── EventBus.cpp
│   │   ├── ConfigManager.cpp
│   │   ├── Logger.cpp
│   │   └── IpcServer.cpp
│   ├── modules/                        # Interfaces dos módulos
│   │   ├── IVmManager.hpp
│   │   ├── IRenderBridge.hpp
│   │   ├── IInputEngine.hpp
│   │   ├── ITelemetry.hpp
│   │   ├── IProfileManager.hpp
│   │   └── IAndroidAgent.hpp
│   ├── CMakeLists.txt
│   └── tests/
│       └── ...
│
├── vm-manager/                         # C++20 — Gerenciamento da VM
│   ├── include/vm-manager/
│   │   ├── VmManager.hpp              # Interface pública
│   │   ├── WhpxContext.hpp            # Contexto WHPX
│   │   ├── VirtualCpu.hpp             # CPU virtual
│   │   ├── VirtualMemory.hpp          # Memória virtual
│   │   ├── VirtioDevice.hpp           # Base para dispositivos virtio
│   │   ├── VirtioGpu.hpp              # GPU virtual
│   │   ├── VirtioInput.hpp            # Input virtual
│   │   ├── VirtioBlock.hpp            # Disco virtual
│   │   ├── VirtioNet.hpp              # Rede virtual
│   │   ├── VirtioSerial.hpp           # Serial (agent IPC)
│   │   ├── VirtioSound.hpp            # Áudio virtual
│   │   ├── SnapshotManager.hpp        # Snapshots
│   │   └── BootManager.hpp            # Boot do Android
│   ├── src/
│   │   ├── VmManager.cpp
│   │   ├── WhpxContext.cpp
│   │   ├── VirtualCpu.cpp
│   │   ├── VirtualMemory.cpp
│   │   ├── VirtioDevice.cpp
│   │   ├── VirtioGpu.cpp
│   │   ├── VirtioInput.cpp
│   │   ├── VirtioBlock.cpp
│   │   ├── VirtioNet.cpp
│   │   ├── VirtioSerial.cpp
│   │   ├── VirtioSound.cpp
│   │   ├── SnapshotManager.cpp
│   │   └── BootManager.cpp
│   ├── CMakeLists.txt
│   └── tests/
│       └── ...
│
├── render-bridge/                      # C++20 — Renderização
│   ├── include/render-bridge/
│   │   ├── RenderBridge.hpp           # Interface pública
│   │   ├── VulkanRenderer.hpp         # Renderizador Vulkan
│   │   ├── Dx12Renderer.hpp           # Renderizador DX12
│   │   ├── FramePacer.hpp             # Frame pacing
│   │   ├── SwapChain.hpp              # Swap chain
│   │   ├── TextureShare.hpp           # Compartilhamento de textura
│   │   ├── OverlayRenderer.hpp        # Overlay
│   │   └── GpuBufferReceiver.hpp      # Recebe buffer da VM
│   ├── src/
│   │   ├── RenderBridge.cpp
│   │   ├── VulkanRenderer.cpp
│   │   ├── Dx12Renderer.cpp
│   │   ├── FramePacer.cpp
│   │   ├── SwapChain.cpp
│   │   ├── TextureShare.cpp
│   │   ├── OverlayRenderer.cpp
│   │   └── GpuBufferReceiver.cpp
│   ├── shaders/
│   │   ├── vulkan/
│   │   └── dx12/
│   ├── CMakeLists.txt
│   └── tests/
│       └── ...
│
├── input-engine/                       # C++20 — Input
│   ├── include/input-engine/
│   │   ├── InputEngine.hpp            # Interface pública
│   │   ├── RawInputHandler.hpp        # Captura Raw Input
│   │   ├── MouseProcessor.hpp         # Processamento do mouse
│   │   ├── AntiJitter.hpp             # Anti-jitter
│   │   ├── SensitivityCurve.hpp       # Curva de sensibilidade
│   │   ├── Keymapper.hpp              # Mapeamento teclas
│   │   ├── TouchConverter.hpp         # Conversão para toque Android
│   │   ├── GestureEngine.hpp          # Gestos multitoque
│   │   ├── InputProfile.hpp           # Perfil de input
│   │   └── InputSender.hpp            # Envio para VM (virtio)
│   ├── src/
│   │   ├── InputEngine.cpp
│   │   ├── RawInputHandler.cpp
│   │   ├── MouseProcessor.cpp
│   │   ├── AntiJitter.cpp
│   │   ├── SensitivityCurve.cpp
│   │   ├── Keymapper.cpp
│   │   ├── TouchConverter.cpp
│   │   ├── GestureEngine.cpp
│   │   ├── InputProfile.cpp
│   │   └── InputSender.cpp
│   ├── CMakeLists.txt
│   └── tests/
│       └── ...
│
├── android-system/                     # AOSP Android 11 custom
│   ├── build/                          # Scripts de build
│   │   ├── build_aosp.sh
│   │   ├── apply_patches.sh
│   │   └── generate_image.sh
│   ├── patches/                        # Patches para AOSP
│   │   ├── surfaceflinger/
│   │   ├── input/
│   │   ├── gralloc/
│   │   ├── kernel/
│   │   └── boot/
│   ├── config/                         # Configurações
│   │   ├── init.rc
│   │   ├── build.prop
│   │   ├── device.mk
│   │   └── fstab
│   ├── kernel/                         # Kernel Linux custom
│   │   ├── config
│   │   └── patches/
│   ├── vendor/                         # Vendor custom
│   │   ├── appex-init/
│   │   └── appex-hal/
│   └── output/                         # Imagens geradas
│       ├── system.img
│       ├── vendor.img
│       ├── kernel
│       ├── ramdisk.img
│       └── combined.img
│
├── android-agent/                      # Serviço dentro do Android
│   ├── agent/                          # Android app (Java/Kotlin)
│   │   ├── app/
│   │   │   ├── src/main/
│   │   │   │   ├── java/com/appex/agent/
│   │   │   │   │   ├── AgentService.java        # Serviço principal
│   │   │   │   │   ├── InputReceiver.java        # Recebe input da VM
│   │   │   │   │   ├── CommandHandler.java       # Manipula comandos
│   │   │   │   │   ├── TelemetryCollector.java   # Coleta métricas
│   │   │   │   │   ├── ApkInstaller.java         # Instala APKs
│   │   │   │   │   ├── DisplayControl.java       # Controle de display
│   │   │   │   │   ├── PerformanceManager.java   # Ajustes de performance
│   │   │   │   │   └── IpcChannel.java           # Canal de comunicação
│   │   │   │   ├── res/
│   │   │   │   └── AndroidManifest.xml
│   │   │   └── build.gradle
│   │   └── agent-core/                 # Native (C++) via JNI
│   │       ├── jni_bridge.cpp
│   │       ├── input_injector.cpp       # Injeção direta de input
│   │       ├── touch_simulator.cpp      # Simulação de toque
│   │       └── CMakeLists.txt
│   ├── service/                        # Serviço system-level
│   │   ├── AppexInputService.java      # Serviço de input privilegiado
│   │   └── AppexTelemetryService.java  # Serviço de telemetria
│   └── build/
│       └── ...
│
├── profile-manager/                    # C++20 — Gerenciamento de perfis
│   ├── include/profile-manager/
│   │   ├── ProfileManager.hpp
│   │   ├── GameProfile.hpp
│   │   ├── ResolutionProfile.hpp
│   │   ├── DpiProfile.hpp
│   │   ├── MouseProfile.hpp
│   │   ├── FreeFireProfile.hpp         # Perfil oficial Free Fire
│   │   └── ProfileSerializer.hpp
│   ├── src/
│   │   ├── ProfileManager.cpp
│   │   ├── GameProfile.cpp
│   │   ├── ResolutionProfile.cpp
│   │   ├── DpiProfile.cpp
│   │   ├── MouseProfile.cpp
│   │   ├── FreeFireProfile.cpp
│   │   └── ProfileSerializer.cpp
│   ├── CMakeLists.txt
│   └── tests/
│       └── ...
│
├── telemetry/                          # C++20 — Telemetria
│   ├── include/telemetry/
│   │   ├── Telemetry.hpp
│   │   ├── FpsMonitor.hpp
│   │   ├── FrametimeMonitor.hpp
│   │   ├── LatencyMonitor.hpp
│   │   ├── CpuMonitor.hpp
│   │   ├── GpuMonitor.hpp
│   │   ├── RamMonitor.hpp
│   │   ├── TemperatureMonitor.hpp
│   │   ├── VmMetricsCollector.hpp
│   │   └── MetricsExporter.hpp
│   ├── src/
│   │   ├── Telemetry.cpp
│   │   ├── FpsMonitor.cpp
│   │   ├── FrametimeMonitor.cpp
│   │   ├── LatencyMonitor.cpp
│   │   ├── CpuMonitor.cpp
│   │   ├── GpuMonitor.cpp
│   │   ├── RamMonitor.cpp
│   │   ├── TemperatureMonitor.cpp
│   │   ├── VmMetricsCollector.cpp
│   │   └── MetricsExporter.cpp
│   ├── CMakeLists.txt
│   └── tests/
│       └── ...
│
├── installer/                          # C# — Instalador
│   ├── AppexInstaller/
│   │   ├── MainWindow.xaml / .cs
│   │   ├── InstallEngine.cs
│   │   ├── DependencyChecker.cs
│   │   ├── VmSetup.cs
│   │   ├── ShortcutManager.cs
│   │   └── Uninstaller.cs
│   └── AppexInstaller.Tests/
│       └── ...
│
├── updater/                            # C# — Atualizador
│   ├── AppexUpdater/
│   │   ├── MainWindow.xaml / .cs
│   │   ├── UpdateChecker.cs
│   │   ├── DeltaDownloader.cs
│   │   └── PatchApplier.cs
│   └── AppexUpdater.Tests/
│       └── ...
│
├── docs/                               # Documentação
│   ├── ARQUITETURA.md                  # Este documento
│   ├── ROADMAP.md
│   ├── MODULOS.md
│   ├── API.md
│   ├── BUILD.md
│   ├── PERFORMANCE.md
│   └── FREE_FIRE.md
│
├── build/                              # Scripts de build
│   ├── build_all.ps1
│   ├── build_core.ps1
│   ├── build_ui.ps1
│   └── build_android.ps1
│
├── tests/                              # Testes integrados
│   ├── integration/
│   └── e2e/
│
└── CMakeLists.txt                      # CMake raiz
```

---

## Diagrama de Dependências

```
launcher-ui (WinUI 3/C#)
    │
    │ [Named Pipes IPC]
    ▼
engine-core (C++20)
    │
    ├──► vm-manager ────► WHPX / Hyper-V APIs ────► android-system (AOSP VM)
    │                           │
    │                           ├── virtio-gpu ────► render-bridge
    │                           ├── virtio-input ──► input-engine
    │                           ├── virtio-serial ─► android-agent
    │                           ├── virtio-block ──► disk image
    │                           ├── virtio-net ────► network
    │                           └── virtio-sound ──► audio
    │
    ├──► render-bridge ──► Vulkan / DX12 ──► GPU
    │
    ├──► input-engine ───► Raw Input API ──► Mouse/Keyboard
    │
    ├──► profile-manager ──► JSON/YAML config files
    │
    ├──► telemetry ──────► Performance counters / ETW
    │
    └──► android-agent (via virtio-serial)
```

### Regras de Dependência

```
launcher-ui → engine-core (IPC)
engine-core → vm-manager (API direta)
engine-core → render-bridge (API direta)
engine-core → input-engine (API direta)
engine-core → profile-manager (API direta)
engine-core → telemetry (API direta)
engine-core → android-agent (via vm-manager → virtio-serial)
vm-manager → WHPX API (link)
vm-manager → render-bridge (callback de frame)
vm-manager → input-engine (callback de input)
render-bridge → Vulkan/DX12 (link)
input-engine → Raw Input (Win32)
input-engine → vm-manager (envio para virtio-input)
profile-manager → Nenhum (standalone)
telemetry → Nenhum (standalone, usa ETW)
android-agent → Android API (no guest)
```

### Sentido das Dependências

```
UI ───Comandos───► Core ───Controle───► Módulos
UI ◀──Eventos──── Core ◀──Callbacks─── Módulos
```

**Regra fundamental**: Módulos NUNCA dependem da UI. Engine-core é o middleware obrigatório.

---

## Arquitetura de Comunicação

### 1. Launcher-UI ↔ Engine-Core (Named Pipes)

```
Launcher UI                    Engine Core
    │                              │
    │──── Pipe Connect ───────────►│
    │                              │
    │──── Command: Start VM ──────►│
    │                              │──── StartVM()
    │                              │──── ModuleManager.Init()
    │                              │
    │◀── Event: VM Started ───────│
    │◀── Event: FPS Update ───────│
    │◀── Event: Error ────────────│
    │                              │
    │──── Command: Stop VM ───────►│
    │                              │
```

Protocolo: JSON sobre Named Pipes (Windows).
Para dados volumosos: shared memory com evento de sinalização.

### 2. Engine-Core ↔ Android-Agent (virtio-serial)

```
Engine Core               vm-manager              Android (Guest)
    │                         │                         │
    │── SerialWrite() ───────►│── virtio-serial ───────►│── Agent Process
    │                         │                         │
    │◀── SerialRead() ◄───────│◄── virtio-serial ◄──────│
    │                         │                         │
```

Protocolo: Protocol Buffers sobre virtio-serial.
Comandos: inject_touch, inject_key, install_apk, get_metrics, set_config.

### 3. Input Engine → VM (virtio-input)

```
Input Engine              vm-manager              Android (Guest)
    │                         │                         │
    │── SendInput() ─────────►│── virtio-input ────────►│── /dev/input/event*
    │   (raw HID report)      │                         │
    │                         │                         │
```

O Android vê o mouse/teclado como dispositivo HID físico real.
Sem ADB, sem SendInput, sem delays.

### 4. VM → Render Bridge (virtio-gpu → shared texture)

```
Android (Guest)           vm-manager              Render Bridge
    │                         │                         │
    │── SurfaceFlinger ──────►│── virtio-gpu ──────────►│── Vulkan/DX12
    │   framebuffer           │   shared memory          │   textured quad
    │                         │                         │
    │                         │                         │── Present → Window
```

O Android renderiza para um buffer compartilhado via virtio-gpu.
O render-bridge mapeia esse buffer como textura Vulkan/DX12 e apresenta na tela.
Sem VNC, sem screencap, sem polling — DMA-based zero-copy.

---

## Arquitetura de Cada Módulo

### engine-core

```
Engine
│
├── ModuleManager (factory + lifecycle)
│   ├── VmManager
│   ├── RenderBridge
│   ├── InputEngine
│   ├── ProfileManager
│   └── Telemetry
│
├── EventBus (pub/sub síncrono + assíncrono)
│   ├── VM_STARTED
│   ├── VM_STOPPED
│   ├── VM_CRASH
│   ├── FPS_UPDATE
│   ├── FRAMETIME_UPDATE
│   ├── INPUT_RECEIVED
│   ├── AGENT_CONNECTED
│   ├── AGENT_DISCONNECTED
│   └── ERROR
│
├── ConfigManager (JSON, validação, defaults)
├── Logger (spdlog, sinks: console + arquivo + IPC)
└── IpcServer (Named Pipe server)
```

### vm-manager

```
VmManager
│
├── WhpxContext
│   ├── WHPX API initialization
│   ├── Partition management
│   └── Capability detection
│
├── VirtualCpu (1..n)
│   ├── CPUID customization
│   ├── MSR handling
│   ├── APIC
│   └── VM-exit handlers
│
├── VirtualMemory
│   ├── RAM mapping (4GB-16GB)
│   ├── MMIO regions
│   ├── Device memory windows
│   └── GPA ↔ HPA translation
│
├── VirtioDevice (base class)
│   ├── VirtioGpu
│   │   ├── 2D framebuffer (modo simples)
│   │   ├── 3D context (Vulkan forwarding)
│   │   └── Shared memory management
│   ├── VirtioInput
│   │   ├── Absolute touch device
│   │   ├── Relative mouse device
│   │   └── Keyboard device
│   ├── VirtioBlock
│   │   ├── Raw image file
│   │   ├── QCOW2-like snapshots
│   │   └── TRIM/discard
│   ├── VirtioNet
│   │   ├── TAP adapter
│   │   └── NAT mode
│   ├── VirtioSerial (agent IPC)
│   └── VirtioSound
│       └── WASAPI output
│
├── SnapshotManager
│   ├── Save state (CPU, RAM, devices)
│   └── Restore state
│
├── BootManager
│   ├── Kernel loading (bzImage)
│   ├── Ramdisk loading
│   ├── DTB generation
│   ├── ACPI tables
│   └── Boot sequence control
│
└── HealthMonitor
    ├── Heartbeat detection
    ├── CPU usage per vCPU
    └── Crash recovery
```

### render-bridge

```
RenderBridge
│
├── Renderer (abstract factory)
│   ├── VulkanRenderer
│   │   ├── Instance, Device, Queue
│   │   ├── Swapchain (present)
│   │   ├── Pipeline (textured quad)
│   │   ├── Sampler (nearest para pixel-perfect)
│   │   └── Semaphores/Fences
│   │
│   └── Dx12Renderer
│       ├── Device, CommandQueue, CommandList
│       ├── SwapChain
│       ├── RootSignature
│       └── PipelineState
│
├── FramePacer
│   ├── Target FPS control
│   ├── VSync control
│   ├── Adaptive frame pacing
│   └── Low latency mode
│
├── TextureShare
│   ├── Receives buffer from virtio-gpu
│   ├── Shared memory → GPU upload
│   └── Zero-copy path when possible
│
├── OverlayRenderer
│   ├── FPS counter
│   ├── Performance stats
│   └── Keymapper overlay
│
└── WindowManager
    ├── Fullscreen toggle
    ├── Borderless mode
    ├── Resize handling
    └── DPI awareness
```

### input-engine

```
InputEngine
│
├── RawInputHandler
│   ├── Register Raw Input devices (HID)
│   ├── RIDEV_INPUTSINK for background
│   ├── Polling at hardware rate (125-8000Hz)
│   └── Multi-monitor handling
│
├── MouseProcessor
│   ├── Normalize coordinates
│   ├── Apply sensitivity curve
│   ├── Apply smoothing (optional)
│   └── Apply acceleration (optional)
│
├── AntiJitter
│   ├── Moving average filter
│   ├── Median filter
│   ├── Low-pass filter
│   └── Adaptive threshold
│
├── SensitivityCurve
│   ├── Linear
│   ├── Exponential
│   ├── Custom (control points)
│   └── Free Fire optimized
│
├── Keymapper
│   ├── Key → Touch mapping
│   ├── WASD → analog stick
│   ├── Mouse → touch drag
│   ├── Profiles
│   └── UI overlay data
│
├── TouchConverter
│   ├── Mouse → single touch
│   ├── Mouse → drag
│   ├── Relative → absolute conversion
│   └── Coordinate mapping to Android display
│
├── GestureEngine
│   ├── Pinch-to-zoom
│   ├── Two-finger scroll
│   ├── Long press
│   └── Custom gestures
│
├── InputProfile
│   ├── Polling rate selection
│   ├── Sensitivity per axis
│   ├── Button mapping
│   └── Profile save/load
│
└── InputSender
    ├── Build virtio-input report
    ├── Inject via virtio-input (kernel)
    └── Inject via agent (fallback/user-space)
```

### android-agent

```
Android Agent (Processo system_server)
    │
    ├── AgentService (system service)
    │   ├── bind → system_server
    │   ├── START_STICKY
    │   └── Permissão SYSTEM_ALERT_WINDOW
    │
    ├── IpcChannel (virtio-serial)
    │   ├── Protocol Buffers
    │   ├── Read loop (blocking)
    │   ├── Write com retry
    │   └── Heartbeat
    │
    ├── InputReceiver
    │   ├── Recebe TouchEvent
    │   ├── Recebe KeyEvent
    │   ├── Injects via /dev/input (root)
    │   └── Injects via AccessibilityService (fallback)
    │
    ├── CommandHandler
    │   ├── Launch app
    │   ├── Install APK
    │   ├── Set performance mode
    │   ├── Set resolution
    │   └── Execute shell
    │
    ├── TelemetryCollector
    │   ├── FPS (Choreographer)
    │   ├── Frametime
    │   ├── CPU usage
    │   ├── RAM usage
    │   ├── GPU usage
    │   └── Temperature
    │
    ├── ApkInstaller
    │   ├── pm install (privileged)
    │   └── Monitor progress
    │
    ├── PerformanceManager
    │   ├── Set governor (performance)
    │   ├── Set cgroup priorities
    │   ├── Disable unnecessary services
    │   ├── Free memory
    │   └── Set surfaceflinger properties
    │
    └── DisplayControl
        ├── Set resolution
        ├── Set DPI
        ├── Set refresh rate
        └── Set orientation
```

### profile-manager

```
ProfileManager
│
├── GameProfile
│   ├── Resolution
│   ├── DPI
│   ├── CPU cores
│   ├── RAM
│   ├── Renderer (Vulkan/DX12)
│   ├── FPS limit
│   ├── VSync
│   └── Input profile ref
│
├── ResolutionProfile
│   ├── Width x Height
│   ├── DPI
│   ├── Refresh rate
│   └── Upscale mode
│
├── MouseProfile
│   ├── Polling rate
│   ├── Sensitivity
│   ├── Smoothing
│   ├── Acceleration
│   ├── Button mapping
│   └── Anti-jitter
│
├── FreeFireProfile (hardcoded, imutável)
│   ├── Res: 1600x720
│   ├── DPI: 320
│   ├── Sens: 50 (ADS 45)
│   ├── Polling: 1000Hz
│   ├── Anti-jitter: médio
│   ├── Smoothing: desligado
│   ├── Keymap: WASD + mouse aim
│   └── FPS: 90 (desbloqueado)
│
└── Serializer (JSON)
    ├── Save
    ├── Load
    ├── Export
    ├── Import
    └── Backup
```

### telemetry

```
Telemetry
│
├── FpsMonitor (DXGI/IDXGISwapChain::GetFrameStatistics + present timing)
├── FrametimeMonitor (QueryPerformanceCounter entre presents)
├── LatencyMonitor (click-to-photon: Raw Input timestamp → present timestamp)
├── CpuMonitor (GetSystemTimes + GetProcessTimes + per-module)
├── GpuMonitor (IDXGIAdapter::QueryVideoMemoryInfo + NVAPI/ADL)
├── RamMonitor (GlobalMemoryStatusEx + Process memory counters)
├── TemperatureMonitor (WMI: Win32_TemperatureProbe, NVAPI, ADL)
├── VmMetricsCollector (agent: FPS, frametime, CPU, RAM inside Android)
└── MetricsExporter
    ├── CSV log
    ├── JSON log
    ├── Real-time via IPC
    └── Rive (in-app overlay)
```

---

## Fluxo de Inicialização

```
User abre APPEXPlayer
    │
    ▼
launcher-ui (MainWindow)
    │
    ├── Verifica engine-core.exe rodando?
    │   ├── SIM → Conecta IPC
    │   └── NÃO → Inicia engine-core.exe
    │
    ▼
engine-core (Engine::Run)
    │
    ├── ModuleManager.LoadModules()
    │   ├── Load VmManager
    │   ├── Load RenderBridge
    │   ├── Load InputEngine
    │   ├── Load ProfileManager
    │   └── Load Telemetry
    │
    ├── ConfigManager.Load() + Validate()
    ├── IpcServer.Start() ← aguarda UI
    ├── Telemetry.Start()
    │
    ▼ (UI conecta e envia "start_vm")
    │
    ├── ProfileManager.Apply(FreeFire?)
    ├── VmManager.Create()
    │   ├── WhpxContext.Initialize()
    │   ├── VirtualMemory.Allocate(4GB+)
    │   ├── VirtualCpu.Create(4)
    │   ├── VirtioDevice.CreateAll()
    │   └── BootManager.LoadKernel()
    │
    ├── VmManager.Boot()
    │   ├── Load kernel (bzImage)
    │   ├── Load ramdisk
    │   ├── Set up ACPI/DTB
    │   └── VmManager.Run() ← vCPUs entram em execução
    │
    ├── RenderBridge.Initialize()
    │   ├── CreateVulkanDevice()
    │   ├── CreateSwapChain(window handle)
    │   └── ConnectVirtioGpu()
    │
    ├── InputEngine.Initialize()
    │   ├── RegisterRawInput(mouse, keyboard)
    │   └── ConnectVirtioInput()
    │
    ├── Agent.WaitForConnection() (virtio-serial)
    │   ├── Agent receives "init" command
    │   ├── Agent starts telemetry collection
    │   └── Agent confirms ready
    │
    ├── RenderBridge.StartRendering() ← loop de render
    ├── InputEngine.StartCapture() ← loop de input
    │
    ▼ (sistema pronto)
    │
    UI mostra "Pronto" / overlay de performance
    engine-core envia eventos contínuos de FPS, frametime
```

---

## Fluxo de Input (Caminho Crítico)

```
Usuário move o mouse
    │
    ▼
RawInputHandler (Windows Raw Input)
    │   Recebe WM_INPUT com dados brutos do HID
    │   Timestamp: QueryPerformanceCounter
    │   Polling rate: hardware nativo (125-8000Hz)
    │
    ▼
AntiJitter
    │   Filtro adaptativo
    │   Remove ruído de alta frequência
    │   Preserva movimentos rápidos (jogos)
    │
    ▼
SensitivityCurve
    │   Aplica sensibilidade
    │   Suavização (se ativada)
    │   Aceleração (se ativada)
    │
    ▼
TouchConverter
    │   Converte movimento relativo do mouse
    │   → coordenada absoluta de toque na tela Android
    │   Mapeia proporcionalmente à resolução Android
    │
    ▼
InputSender
    │   Monta relatório HID virtio-input
    │   → ABS_X, ABS_Y, BTN_TOUCH, BTN_LEFT, etc.
    │
    ▼
virtio-input (vm-manager)
    │   Escreve no anel virtio
    │   Interrompe o guest (IPI)
    │
    ▼
Android Kernel
    │   Interrupção → handler virtio-input
    │   Gera /dev/input/event* (input_event struct)
    │   Input subsystem Android processa
    │
    ▼
Android Framework
    │   InputDispatcher
    │   → WindowManager
    │   → App (Free Fire)
    │   → Render
    │
    ▼
Renderiza frame com novo input
    │
    ▼
SurfaceFlinger → virtio-gpu → shared buffer
    │
    ▼
RenderBridge (Vulkan)
    │   Textura ← shared buffer
    │   Desenha quad texturizado
    │   FramePacer (target FPS, VSync)
    │   Present → Window
    │
    ▼
Usuário vê o resultado na tela
    │
    ▼
Tempo total: click-to-photon < 10ms (ideal)
```

---

## Estratégia de Performance

### Input Latency

| Estágio | Latência Estimada |
|---------|-------------------|
| Raw Input (1000Hz) | 0.5ms (média 0.5ms) |
| Processamento (anti-jitter, sens) | < 0.01ms |
| virtio-input (VM exit + injection) | ~0.1ms |
| Android input subsystem | ~0.5ms |
| App processing + render | ~2-4ms (90 FPS → 11ms budget) |
| virtio-gpu (framebuffer share) | < 0.1ms |
| Vulkan present | < 0.5ms |
| **Total (click-to-photon)** | **~4-6ms** |

### Render Latency (vs VNC/screencap)

| Método | Latência |
|--------|----------|
| VNC | 30-100ms |
| ADB screencap | 50-200ms |
| **APPEX (virtio-gpu shared mem)** | **< 1ms** |

### Otimizações Android

| Modificação | Benefício |
|-------------|-----------|
| Kernel pré-emptivo (CONFIG_PREEMPT) | Menor latência de scheduler |
| SurfaceFlinger sem GPU composition | Menos overhead de render |
| Governor performance fixo | Sem escalonamento de frequência |
| cgroups com prioridade de jogo | App sempre tem CPU/GPU |
| Swappiness = 0 | Sem swap |
| Serviços Google removidos | Menos background CPU |
| IO scheduler = noop | Menos overhead de disco |
| Dirty ratio baixo | Menos pausas de writeback |
| disabled vsync (Choreographer) | Input sampling mais rápido |
| GPU render sempre | Sem fallback para SW |

---

## Identificação de Riscos Técnicos

### R1: WHPX Limitations
**Risco**: WHPX tem menos recursos que KVM (ex: sem suporte a nested virtualization avançada, limitações de MMIO).
**Solução**: Usar WHPX para o core (CPU, memória) e implementar devices no espaço do usuário (virtio em user-space). WHPX lida com VM-exits, devices são emulados no host.

### R2: virtio-gpu Complexidade
**Risco**: Implementar um driver virtio-gpu que funcione com SurfaceFlinger e ofereça baixa latência é extremamente complexo.
**Solução**: Duas abordagens:
  1. **Modo 2D**: SurfaceFlinger renderiza para buffer DMA-BUF → exportado via virtio-gpu → host mapeia como textura Vulkan. Simples, funcional, 60 FPS estável.
  2. **Modo 3D (futuro)**: virtio-gpu com contexto Vulkan → comandos de GPU são encaminhados para host. Mais complexo, permite gráficos melhores.

### R3: Android x86 Compatibility
**Risco**: Muitos jogos (incluindo Free Fire) são compilados apenas para ARM. Precisam de translation layer.
**Solução**: 
  - Inicial: Usar libhoudini (ARM translation da Intel) ou alternatives como "Bluestacks compatibility layer"
  - Alternativa: Usar um Android x86 build que inclui Broadcom/libhoudini
  - Ou: Usar o Android 11 x86_64 com suporte a ARM via "libndk_translation"

### R4: Mouse Input no Android
**Risco**: Android trata mouse como "pointer" com comportamento diferente de toque. Jogos esperam toque (touchscreen) para funcionar corretamente.
**Solução**: 
  - virtio-input emula touchscreen absoluto (ABS_MT_POSITION_X/Y)
  - Android vê como tela sensível ao toque nativa
  - O input-engine converte movimento do mouse para coordenadas de toque

### R5: Hyper-V Conflicts
**Risco**: WHPX pode conflitar com Hyper-V habilitado, VMWare, VirtualBox, ou outras soluções de virtualização.
**Solução**: 
  - Detectar conflitos na inicialização (vm-manager)
  - Guiar usuário a desabilitar Hyper-V se necessário
  - Suportar modo de compatibilidade (se WHPX falhar, fallback educado)

### R6: GPU Paravirtualização
**Risco**: Sem GPU virtualizada, jogos 3D não funcionam ou têm performance baixa.
**Solução**: 
  - virtio-gpu 3D (Vulkan forwarding): Android usa Vulkan → comandos serializados → host executa na GPU real
  - Alternativa: Mesa3D/Venus para Vulkan virtualizado
  - Alternativa 2: Angle + SwiftShader como fallback

### R7: Anticheat (Free Fire)
**Risco**: Free Fire usa anticheat que pode detectar emulador e bloquear.
**Solução**: 
  - Build fingerprint customizada (não parece ser emulador)
  - Disable debug flags
  - Kernel modifications: hide emulador traces (/proc, /sys, build.prop)
  - GPU vendor string customizada
  - CPUID customizado (VM-exit handling)
  - Atualização constante de evasão

---

## Roadmap

### Fase 0 — Arquitetura (semanas 1-2)
- [x] Documento de arquitetura (este)
- [ ] Validar requisitos técnicos (WHPX, Vulkan, Raw Input)
- [ ] Configurar tooling (CMake, VS, WinUI 3, Android build)
- [ ] Prova de conceito: WHPX "hello world" (criar partição, executar kernel mínimo)

### Fase 1 — Core + VM (semanas 3-6)
- [ ] engine-core: EventBus, ModuleManager, Logger, Config
- [ ] engine-core: IpcServer (Named Pipe)
- [ ] vm-manager: WHPX initialization + partition
- [ ] vm-manager: VirtualCPU (CPUID, MSR, APIC)
- [ ] vm-manager: VirtualMemory (4GB RAM)
- [ ] Boot minimal: kernel linux "hello world" (sem Android)

### Fase 2 — Android Boot (semanas 7-10)
- [ ] android-system: Build AOSP 11 x86_64
- [ ] android-system: Kernel custom (virtio drivers, preempt)
- [ ] android-system: Boot.img + system.img
- [ ] vm-manager: Boot Android (kernel + ramdisk + system)
- [ ] vm-manager: VirtioBlock (system.img, userdata.img)
- [ ] vm-manager: VirtioNet (rede funcional)

### Fase 3 — Render (semanas 11-14)
- [ ] render-bridge: Vulkan initializer + swapchain
- [ ] render-bridge: Texture rendering (quad)
- [ ] vm-manager: VirtioGpu 2D framebuffer
- [ ] render-bridge: Recebe buffer da VM e renderiza
- [ ] render-bridge: FramePacer
- [ ] render-bridge: DX12 backend
- [ ] Android: SurfaceFlinger → virtio-gpu (framebuffer export)

### Fase 4 — Input (semanas 15-18)
- [ ] input-engine: Raw Input capture (mouse)
- [ ] input-engine: AntiJitter + SensitivityCurve
- [ ] input-engine: TouchConverter (mouse → touch)
- [ ] vm-manager: VirtioInput (touchscreen absolute)
- [ ] input-engine: Envio via virtio-input
- [ ] input-engine: Keymapper básico (WASD → touch)
- [ ] Android: Input funcionando via /dev/input

### Fase 5 — Android Agent (semanas 19-22)
- [ ] android-agent: Serviço system
- [ ] android-agent: IPC via virtio-serial
- [ ] android-agent: InputReceiver (fallback)
- [ ] android-agent: TelemetryCollector (FPS, frametime)
- [ ] android-agent: ApkInstaller
- [ ] android-agent: PerformanceManager
- [ ] engine-core ↔ agent comunicação bidirecional

### Fase 6 — UI + Integração (semanas 23-26)
- [ ] launcher-ui: MainWindow, HomeView
- [ ] launcher-ui: SettingsView (config VM, input, render)
- [ ] launcher-ui: Configuração de perfil
- [ ] launcher-ui: LibraryView (APK list)
- [ ] launcher-ui: Overlay (FPS, performance)
- [ ] launcher-ui: LoadingView (boot animation)
- [ ] Integração launcher-ui ↔ engine-core (IPC)
- [ ] Fluxo completo: UI → Start VM → Boot → Render → Input → Jogar

### Fase 7 — Keymapper + Perfis (semanas 27-30)
- [ ] launcher-ui: KeymapperView (WYSIWYG)
- [ ] input-engine: Keymapper completo
- [ ] input-engine: GestureEngine
- [ ] input-engine: Multi-touch
- [ ] profile-manager: Game profiles
- [ ] profile-manager: Free Fire profile
- [ ] profile-manager: Import/Export

### Fase 8 — Performance + Telemetry (semanas 31-34)
- [ ] telemetry: FPS, frametime, 1%, 0.1% lows
- [ ] telemetry: Input latency (click-to-photon)
- [ ] telemetry: CPU, GPU, RAM, temperature
- [ ] telemetry: VM metrics (agent integration)
- [ ] render-bridge: Low latency mode
- [ ] render-bridge: Adaptive VSync
- [ ] Otimização geral: frametime stability

### Fase 9 — Free Fire Optimization (semanas 35-38)
- [ ] Perfil Free Fire oficial
- [ ] Evasão de anticheat
- [ ] Testes extensivos com Free Fire
- [ ] Ajustes de sensibilidade
- [ ] Keymap padrão Free Fire
- [ ] Performance tuning específico
- [ ] Validação de input latency

### Fase 10 — Instalador + Atualizador + Lançamento (semanas 39-42)
- [ ] installer: Dependências (VC++ Redist, WHPX, GPU drivers)
- [ ] installer: Instalação completa
- [ ] installer: Shortcuts + associações
- [ ] installer: Desinstalação limpa
- [ ] updater: Check version
- [ ] updater: Delta update
- [ ] Documentação completa
- [ ] Release beta

---

## Proposta de Soluções para Riscos

### R1: WHPX → User-space virtio devices
Dispositivos virtio implementados no espaço do usuário. WHPX lida com VM-exits e os encaminha para o emulador. Devices são executados em user-space (sem kernel driver), o que dá flexibilidade e facilita debug.

### R2: virtio-gpu → Abordagem em fases
- **Fase 1**: virtio-gpu 2D apenas (framebuffer). SurfaceFlinger desenha em buffer linear. Host renderiza como textura. Suficiente para 60 FPS.
- **Fase 2**: virtio-gpu 3D com Vulkan forwarding via Venus (Mesa3D) ou protocolo customizado.

### R3: ARM Translation → libndk_translation
O Google disponibilizou "libndk_translation" (antes libhoudini) para Android 11. Usar o AOSP com suporte a ARM binary translation incluso.

### R4: Mouse como Touch → virtio-input touchscreen
Emular um touchscreen absoluto via virtio-input. O sistema Android e os jogos veem como dedo na tela. Não há distinção entre mouse e toque para o app.

### R5: Hyper-V Conflicts → Detecção + Guia
No instalador e na inicialização, verificar se Hyper-V está habilitado, se VMWare/VBox estão rodando. Oferecer guia passo a passo para configurar.

### R6: GPU Virtualization → Venus (Mesa3D)
Usar o driver Venus (parte do Mesa3D) que implementa virtio-gpu 3D Vulkan. Android usa Vulkan normalmente, comandos são encaminhados para o host via virtio-gpu e executados na GPU real.

### R7: Anticheat → Stealth
- Modificar build.prop para parecer um dispositivo real (ex: Samsung Galaxy)
- Ocultar processos do emulador no /proc
- CPUID customizado no VM-exit para não expor hypervisor
- Atualizar fingerprint regularmente

---

## Princípios de Desenvolvimento

### SOLID
- **S**: Cada classe tem uma única responsabilidade
- **O**: Módulos são extensíveis por configuração, não modificação
- **L**: Interfaces garantem substituibilidade
- **I**: Interfaces pequenas e focadas
- **D**: Módulos dependem de interfaces, não implementações

### Clean Architecture
```
UI (launcher-ui) → Use Cases (engine-core) → Entities (domínio)
                                                     │
                                        ┌────────────┼────────────┐
                                        ▼            ▼            ▼
                                    vm-manager  render-bridge  input-engine
```

### Modularidade
- Cada módulo é uma biblioteca separada (DLL/shared library)
- Módulos se comunicam via interfaces (classes abstratas)
- engine-core orquestra todos os módulos
- Módulos podem ser testados isoladamente

### Naming Conventions
- C++: PascalCase para classes, camelCase para métodos, m_camelCase para membros
- C#: PascalCase (convenção .NET)
- Java: camelCase (convenção Android)
- Arquivos: snake_case.hpp, PascalCase.cs, CamelCase.java
- Pastas: kebab-case

### Logs Estruturados
```json
{"timestamp": "2026-06-17T03:00:00Z", "level": "INFO", "module": "vm-manager", "message": "VM started", "vcpu_count": 4, "ram_mb": 4096}
```

---

## Diagrama de Fluxo de Dados (Input → Render)

```
                    ┌──────────────────────┐
                    │    Windows Raw Input  │
                    │   (125Hz - 8000Hz)   │
                    └──────────┬───────────┘
                               │ WM_INPUT
                               ▼
                    ┌──────────────────────┐
                    │    Input Engine       │
                    │  AntiJitter Filter    │
                    │  Sensitivity Curve    │
                    │  Touch Converter      │
                    └──────────┬───────────┘
                               │ virtio-input report
                               ▼
                    ┌──────────────────────┐
                    │   vm-manager          │
                    │   virtio-input device │
                    └──────────┬───────────┘
                               │ VM-exit → virtio ring
                               ▼
                    ┌──────────────────────┐
                    │   Android Guest       │
                    │  /dev/input/event*    │
                    │  InputDispatcher      │
                    │  App (Free Fire)      │
                    │  SurfaceFlinger       │
                    └──────────┬───────────┘
                               │ framebuffer DMA-BUF
                               ▼
                    ┌──────────────────────┐
                    │   vm-manager          │
                    │   virtio-gpu device   │
                    └──────────┬───────────┘
                               │ shared memory (zero-copy)
                               ▼
                    ┌──────────────────────┐
                    │   Render Bridge       │
                    │  Vulkan/DX12 texture  │
                    │  FramePacer           │
                    │  Present → Window     │
                    └──────────┬───────────┘
                               │
                               ▼
                    ┌──────────────────────┐
                    │      Monitor          │
                    │  (usuário vê o jogo)  │
                    └──────────────────────┘
```

---

## Conclusão

A arquitetura do APPEXPlayer foi projetada para:

1. **Mínima latência de input** (~4-6ms click-to-photon)
2. **Zero copy no pipeline de render** (shared memory DMA)
3. **Sem dependência de ADB, VNC, screencap** (tudo via virtio devices)
4. **Modularidade total** (cada módulo é independente, testável, substituível)
5. **Engine própria** (sem emulador de código aberto como base)
6. **Foco em Free Fire** (perfil oficial, otimizações específicas, evasão de anticheat)
7. **Escalabilidade** (arquitetura permite adicionar features sem reescrever)
8. **Baixo acoplamento** (módulos dependem de interfaces, engine-core orquestra)

Próximo passo: Validar esta arquitetura e iniciar a **Fase 0** (tooling + prova de conceito WHPX).
