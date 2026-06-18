# APPEXPlayer — Roadmap

## Fase 0: Arquitetura e Tooling (Semanas 1-2)

### Objetivo
Validar arquitetura, configurar ambiente de desenvolvimento, prova de conceito WHPX.

### Tarefas
- [ ] Configurar repositório git
- [ ] Configurar CMake + vcpkg para dependências
- [ ] Configurar projeto WinUI 3 + .NET 8
- [ ] Configurar build Android (AOSP 11)
- [ ] Prova de conceito: WHPX — criar partição, alocar memória, executar kernel mínimo (hello world)
- [ ] Prova de conceito: Raw Input — capturar movimento do mouse, logar coordenadas
- [ ] Prova de conceito: Vulkan — criar instância, device, swapchain, renderizar quad colorido
- [ ] Validar compatibilidade de hardware (GPU que suporta Vulkan 1.3 + WHPX)
- [ ] Definir convenções de código e CI

### Dependências Externas
- Visual Studio 2022 (C++20, .NET 8)
- Windows SDK (10.0.20348+)
- CMake 3.28+
- Vulkan SDK 1.3+
- AOSP Android 11 source
- Python 3.11+
- vcpkg (spdlog, protobuf, nlohmann-json, glfw3 para testes)

### Marcos (Milestones)
| Marco | Data | Entregável |
|-------|------|------------|
| M0.1 | Semana 1 | Tooling configurado, build hello world |
| M0.2 | Semana 2 | PoC WHXP roda kernel mínimo |
| M0.3 | Semana 2 | PoC Raw Input + Vulkan |

---

## Fase 1: Core + VM (Semanas 3-6)

### Objetivo
Engine-core funcional com vm-manager capaz de bootar um kernel Linux mínimo.

### Tarefas
- [ ] engine-core: Estrutura base (Engine, ModuleManager, EventBus)
- [ ] engine-core: Logger estruturado (spdlog + arquivo + console)
- [ ] engine-core: ConfigManager (JSON, validação, schema)
- [ ] engine-core: IpcServer (Named Pipe server)
- [ ] vm-manager: WhpxContext (detecção, init, partition)
- [ ] vm-manager: VirtualMemory (alocação de RAM 4GB)
- [ ] vm-manager: VirtualCpu (CPUID, MSR, execução)
- [ ] vm-manager: BootManager (loader de kernel mínimo)
- [ ] vm-manager: VirtioBlock (leitura de imagem raw)
- [ ] vm-manager: VirtioSerial (comunicação host-guest)
- [ ] Teste: Boot kernel Linux "hello world" via WHPX

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M1.1 | Semana 3 | engine-core operacional com módulos carregados |
| M1.2 | Semana 4 | vm-manager cria partição WHPX |
| M1.3 | Semana 5 | VM executa kernel mínimo |
| M1.4 | Semana 6 | Comunicação serial host-guest funcional |

---

## Fase 2: Android Boot (Semanas 7-10)

### Objetivo
Boot completo do Android 11 AOSP x86_64 na VM.

### Tarefas
- [ ] android-system: Build AOSP 11 para x86_64
- [ ] android-system: Kernel custom (virtio drivers, preempt, gaming tuning)
- [ ] android-system: Imagens system.img, vendor.img, userdata.img
- [ ] android-system: Ramdisk com init personalizado
- [ ] android-system: build.prop otimizado
- [ ] vm-manager: BootManager carrega kernel + ramdisk + system
- [ ] vm-manager: VirtioBlock lê system.img + userdata.img
- [ ] vm-manager: VirtioNet (rede funcional, NAT)
- [ ] vm-manager: VirtioSound (áudio via WASAPI)
- [ ] Teste: Android boota, adb shell via virtio-serial
- [ ] Teste: Android UI renderizada (mesmo que seja via framebuffer)

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M2.1 | Semana 7 | AOSP 11 compila para x86_64 |
| M2.2 | Semana 8 | Kernel com virtio compila |
| M2.3 | Semana 9 | Android boota na VM |
| M2.4 | Semana 10 | Rede + áudio funcionando |

---

## Fase 3: Render (Semanas 11-14)

### Objetivo
Renderização da tela do Android via Vulkan/DX12 com baixa latência.

### Tarefas
- [ ] render-bridge: Vulkan inicializador (instance, device, queue)
- [ ] render-bridge: SwapChain (apresentação na janela)
- [ ] render-bridge: Pipeline gráfico (textured quad)
- [ ] render-bridge: FramePacer (target FPS, vsync, adaptive)
- [ ] render-bridge: TextureShare (shared memory da VM → GPU)
- [ ] vm-manager: VirtioGpu 2D (framebuffer linear)
- [ ] vm-manager: DMA-BUF export do framebuffer Android
- [ ] render-bridge: Overlay de performance (FPS, latência)
- [ ] render-bridge: DX12 backend (alternativa ao Vulkan)
- [ ] render-bridge: Modo fullscreen + borderless
- [ ] render-bridge: Redimensionamento de janela
- [ ] Teste: Android renderiza na janela do Windows via Vulkan
- [ ] Teste: 60 FPS estável com baixa latência
- [ ] Teste: DX12 vs Vulkan comparativo

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M3.1 | Semana 11 | Vulkan renderiza quad texturizado |
| M3.2 | Semana 12 | virtio-gpu exporta framebuffer da VM |
| M3.3 | Semana 13 | Android aparece na janela do Windows |
| M3.4 | Semana 14 | Frame pacing + DX12 backend |

---

## Fase 4: Input (Semanas 15-18)

### Objetivo
Input de mouse/teclado fluido no Android via Raw Input + virtio-input.

### Tarefas
- [ ] input-engine: RawInputHandler (registro, WM_INPUT, polling rate)
- [ ] input-engine: MouseProcessor (normalização, filtros)
- [ ] input-engine: AntiJitter (filtro adaptativo)
- [ ] input-engine: SensitivityCurve (linear, exponencial, custom)
- [ ] input-engine: TouchConverter (mouse relativo → toque absoluto)
- [ ] vm-manager: VirtioInput (touchscreen absoluto)
- [ ] vm-manager: VirtioInput (teclado)
- [ ] input-engine: InputSender (envio via virtio-input)
- [ ] input-engine: Suporte a múltiplas taxas de polling (125-8000Hz)
- [ ] input-engine: Teclado → teclas Android
- [ ] Teste: Mouse move cursor no Android com < 5ms latência
- [ ] Teste: Clique registra como toque
- [ ] Teste: Teclado digita no Android
- [ ] Teste: Latência click-to-photon < 10ms

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M4.1 | Semana 15 | Raw Input captura mouse a 1000Hz |
| M4.2 | Semana 16 | virtio-input funcional (touch + keyboard) |
| M4.3 | Semana 17 | Mouse controla Android com baixa latência |
| M4.4 | Semana 18 | Input completo (mouse + teclado, todas taxas) |

---

## Fase 5: Android Agent (Semanas 19-22)

### Objetivo
Agente rodando dentro do Android para telemetria, input avançado, instalação APK.

### Tarefas
- [ ] android-agent: Serviço Android system-level (AgentService)
- [ ] android-agent: IpcChannel (virtio-serial, protocol buffers)
- [ ] android-agent: InputReceiver (fallback via /dev/input ou AccessibilityService)
- [ ] android-agent: TelemetryCollector (FPS, frametime, CPU, RAM, GPU)
- [ ] android-agent: PerformanceManager (governor, cgroups, swappiness)
- [ ] android-agent: ApkInstaller
- [ ] android-agent: DisplayControl (resolução, DPI, refresh rate)
- [ ] android-agent: CommandHandler (executar comandos)
- [ ] engine-core: Comunicação bidirecional com agent (comandos + eventos)
- [ ] Teste: Agent conecta com engine-core via virtio-serial
- [ ] Teste: Agent Coleta FPS e envia para Windows
- [ ] Teste: Instala APK pelo agent
- [ ] Teste: Agent otimiza Android automaticamente

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M5.1 | Semana 19 | Agent service roda no Android |
| M5.2 | Semana 20 | Comunicação agent ↔ engine-core |
| M5.3 | Semana 21 | Telemetria FPS/frametime do Android |
| M5.4 | Semana 22 | Instalação APK + performance tuning |

---

## Fase 6: UI + Integração (Semanas 23-26)

### Objetivo
Interface gráfica completa integrada com core.

### Tarefas
- [ ] launcher-ui: Projeto WinUI 3 base
- [ ] launcher-ui: MainWindow + navegação
- [ ] launcher-ui: HomeView (biblioteca de jogos)
- [ ] launcher-ui: SettingsView (configurações VM, input, render)
- [ ] launcher-ui: LoadingView (boot animation + progresso)
- [ ] launcher-ui: OverlayView (FPS, performance em jogo)
- [ ] launcher-ui: IpcClient (comunicação com engine-core)
- [ ] launcher-ui: LibraryView (APK install + gerenciamento)
- [ ] engine-core: IpcServer completo (todos comandos + eventos)
- [ ] Integração: launcher-ui → engine-core → vm → render → input
- [ ] Teste: Fluxo completo UI → Start VM → Jogar → Stop VM
- [ ] Teste: FPS overlay em tempo real

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M6.1 | Semana 23 | WinUI 3 projetando |
| M6.2 | Semana 24 | Home + Settings + Loading views |
| M6.3 | Semana 25 | Overlay + IPC com engine-core |
| M6.4 | Semana 26 | Fluxo completo funcional |

---

## Fase 7: Keymapper + Perfis (Semanas 27-30)

### Objetivo
Keymapper visual, gestos multitoque, sistema de perfis.

### Tarefas
- [ ] input-engine: Keymapper completo (WASD → toque analógico)
- [ ] input-engine: GestureEngine (pinch-to-zoom, scroll)
- [ ] input-engine: Multitouch (até 10 pontos simultâneos)
- [ ] launcher-ui: KeymapperView (editor WYSIWYG drag-and-drop)
- [ ] launcher-ui: Salvar/carregar keymaps
- [ ] profile-manager: GameProfile (resolução, CPU, RAM, input)
- [ ] profile-manager: MouseProfile (polling rate, sensibilidade, botões)
- [ ] profile-manager: FreeFireProfile (hardcoded otimizado)
- [ ] profile-manager: Export/Import (JSON)
- [ ] profile-manager: Backup automático
- [ ] Teste: Keymapper com Free Fire (WASD + mouse aim + atalhos)
- [ ] Teste: Perfis diferentes para jogos diferentes

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M7.1 | Semana 27 | Keymapper funcional (WASD → touch) |
| M7.2 | Semana 28 | Editor visual de keymapper |
| M7.3 | Semana 29 | Sistema de perfis completo |
| M7.4 | Semana 30 | Perfil Free Fire + export/import |

---

## Fase 8: Performance + Telemetria (Semanas 31-34)

### Objetivo
Otimização de performance, telemetria detalhada, estabilidade de frametime.

### Tarefas
- [ ] telemetry: FpsMonitor (render bridge timing)
- [ ] telemetry: FrametimeMonitor (1% low, 0.1% low)
- [ ] telemetry: LatencyMonitor (click-to-photon)
- [ ] telemetry: CpuMonitor (host + guest)
- [ ] telemetry: GpuMonitor (Vulkan/DX12 queries)
- [ ] telemetry: RamMonitor (host + guest)
- [ ] telemetry: TemperatureMonitor (WMI + NVAPI/ADL)
- [ ] telemetry: VmMetricsCollector (integração agent)
- [ ] telemetry: MetricsExporter (JSON, CSV, overlay)
- [ ] render-bridge: modo baixa latência (disable buffering)
- [ ] render-bridge: adaptive vsync (G-Sync/FreeSync)
- [ ] render-bridge: frame pacing tuning
- [ ] Teste: Frametime estável (±1ms)
- [ ] Teste: Latência input < 5ms
- [ ] Teste: Overlay de performance preciso

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M8.1 | Semana 31 | Telemetria FPS + frametime |
| M8.2 | Semana 32 | Latência click-to-photon |
| M8.3 | Semana 33 | CPU/GPU/RAM/Temp monitoring |
| M8.4 | Semana 34 | Frame pacing otimizado |

---

## Fase 9: Free Fire (Semanas 35-38)

### Objetivo
Free Fire rodando perfeitamente com perfil otimizado.

### Tarefas
- [ ] Investigar e implementar evasão de anticheat
- [ ] Ajustes de build.prop para parecer dispositivo real (Samsung Galaxy)
- [ ] CPUID customizado (VM-exit hiding)
- [ ] Remover traces de virtualização (/proc, /sys, /dev)
- [ ] Perfil Free Fire: resolução 1600x720, DPI 320
- [ ] Perfil Free Fire: sensibilidade otimizada (geral 50, ADS 45)
- [ ] Perfil Free Fire: keymap padrão (WASD, mouse, atalhos)
- [ ] Perfil Free Fire: polling rate 1000Hz
- [ ] Perfil Free Fire: FPS desbloqueado 90+ FPS
- [ ] Teste: Free Fire roda sem crash
- [ ] Teste: Free Fire não detecta emulador
- [ ] Teste: 90 FPS estável no Free Fire
- [ ] Teste: Input latency perceptível vs dispositivo real
- [ ] Ajustes finos de sensibilidade baseado em feedback

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M9.1 | Semana 35 | Free Fire abre sem bloqueio |
| M9.2 | Semana 36 | Free Fire jogável (entrada + gráficos) |
| M9.3 | Semana 37 | 90 FPS estável |
| M9.4 | Semana 38 | Perfil Free Fire validado |

---

## Fase 10: Instalador + Atualizador + Lançamento (Semanas 39-42)

### Objetivo
Produto finalizado com instalador, atualizador e documentação.

### Tarefas
- [ ] installer: Verificação de dependências (VC++ Redist, WHPX, GPU drivers)
- [ ] installer: Instalação engine-core + android-system + agent
- [ ] installer: Criação de atalhos + associações de arquivo
- [ ] installer: Configuração inicial (wizard)
- [ ] installer: Desinstalação limpa (remove tudo)
- [ ] updater: Verificação de versão (GitHub releases)
- [ ] updater: Download delta updates
- [ ] updater: Aplicação de patches
- [ ] updater: Rollback em caso de falha
- [ ] Documentação do usuário (instalação, configuração, perfis)
- [ ] Documentação técnica (API, arquitetura, building)
- [ ] Testes E2E completos
- [ ] Release beta público

### Marcos
| Marco | Data | Entregável |
|-------|------|------------|
| M10.1 | Semana 39 | Instalador funcional |
| M10.2 | Semana 40 | Atualizador funcional |
| M10.3 | Semana 41 | Documentação completa |
| M10.4 | Semana 42 | Release beta |

---

## Resumo do Cronograma

```
Fase 0:  Semanas  1-2   (Arquitetura + Tooling)
Fase 1:  Semanas  3-6   (Core + VM)
Fase 2:  Semanas  7-10  (Android Boot)
Fase 3:  Semanas 11-14  (Render)
Fase 4:  Semanas 15-18  (Input)
Fase 5:  Semanas 19-22  (Android Agent)
Fase 6:  Semanas 23-26  (UI + Integração)
Fase 7:  Semanas 27-30  (Keymapper + Perfis)
Fase 8:  Semanas 31-34  (Performance + Telemetria)
Fase 9:  Semanas 35-38  (Free Fire)
Fase 10: Semanas 39-42  (Instalador + Release)
```

**Total estimado: ~42 semanas (~10 meses)**

### Dependências entre fases
```
Fase 0 (Tooling)
   │
   ▼
Fase 1 (Core + VM) ◄─────── Fase 0
   │
   ▼
Fase 2 (Android Boot) ◄──── Fase 1
   │
   ├───────────────────────────┐
   ▼                           ▼
Fase 3 (Render) ◄─ Fase 1   Fase 4 (Input) ◄─ Fase 1
   │                           │
   ▼                           ▼
Fase 5 (Android Agent) ◄──── Fase 2, 3, 4
   │
   ▼
Fase 6 (UI + Integração) ◄── Fase 1, 2, 3, 4, 5
   │
   ▼
Fase 7 (Keymapper + Perfis) ◄ Fase 4, 6
   │
   ▼
Fase 8 (Performance) ◄────── Fase 3, 4, 5, 6, 7
   │
   ▼
Fase 9 (Free Fire) ◄──────── Fase 2, 3, 4, 5, 7, 8
   │
   ▼
Fase 10 (Release) ◄───────── Fase 6, 7, 8, 9
```

---

## Pós-Lançamento (Futuro)

### V1.1 — Melhorias
- Suporte a mais jogos (perfis otimizados)
- Melhorias de estabilidade
- Feedback dos usuários

### V1.2 — Gamepad
- Suporte a controle Xbox/PlayStation
- Mapeamento gamepad → touch

### V1.3 — Streaming
- Gravação de gameplay
- Streaming para Twitch/YouTube

### V2.0 — Multi-instância
- Múltiplas VMs simultâneas
- Sincronização de contas
- Instance manager

### V3.0 — NativeBackend (Driver Kernel)
- Implementar driver kernel VT-x/AMD-V
- Execução sem Hyper-V/WHPX
- Performance máxima (VM-exits sem mediação do Hyper-V)
- Assinatura WHQL para Windows
- Testes de segurança e estabilidade

---

## Nota sobre dependência de WHPX/Hyper-V

**Status atual**: A Fase 2.8 criou a abstração `IHypervisorBackend` e isolou o WHPX como backend opcional. Porém, o backend nativo (`NativeBackend`) é apenas um **stub não funcional**. Isso significa que **na prática, WHPX/Hyper-V ainda são obrigatórios para executar VMs**.

O NativeBackend requer um driver kernel Windows, cujo desenvolvimento está estimado para V3.0 (pós-lançamento). Até lá, todo o desenvolvimento e uso do APPEXPlayer depende de Hyper-V habilitado.
