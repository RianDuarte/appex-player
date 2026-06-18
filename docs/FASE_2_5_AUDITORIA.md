# APPEXPlayer — Fase 2.5: Auditoria Técnica Crítica

## Data: 17/06/2026

---

## Sumário Executivo

**O projeto compila, mas NÃO EXECUTA CORRETAMENTE.**

O código contém:
- **5 problemas que impedem qualquer execução** (crash garantido)
- **4 problemas que impedem o boot do Android** (VM morre antes do init)
- **3 problemas que impedem o shutdown** (deadlock garantido)
- **6 implementações falsas** (código que mente sobre seu estado)
- **4 stubs críticos** (funcionalidades que não existem)
- **70% do vm-manager precisa ser corrigido** para um boot real

---

## 1. Funcionalidades Realmente Implementadas

| Funcionalidade | Status | Evidência |
|---------------|--------|-----------|
| WHPX Initialize | ✅ Funcional | WHPXInitialize + WHPXShutdown chamados corretamente |
| Partition create | ✅ Funcional | WHpCreatePartition + WHpSetupPartition |
| Memory allocation | ✅ Funcional | VirtualAlloc + WHpMapGpaRange, R/W helpers |
| VCPU creation | ✅ Funcional | WHpCreateVirtualProcessor |
| Batch register get/set | ✅ Funcional | 40+ registers, SetRegisters/GetRegisters |
| CPUID handling (most leaves) | ✅ Funcional | 40+ leaves, hypervisor leaves hidden |
| MSR handling (basic) | ✅ Funcional | ~20 MSRs, TSC/EFER/PAT/SYSENTER |
| I/O port dispatch | ✅ Funcional | Port registration, default handlers |
| bzImage parsing | ✅ Funcional | Header validation, setup/payload extraction |
| Page tables setup | ✅ Funcional | PML4→PDPT→PD→2MB pages, identity 0-1GB |
| Ramdisk loading | ✅ Funcional | Load to GPA, update zero page |
| Virtio MMIO register protocol | ✅ Funcional | Magic, Version, DeviceID, Features, Status |
| VirtioBlock image load | ✅ Funcional | RAW image in memory |
| VirtioSerial host write | ✅ Funcional | HostWrite, queue buffering |
| VirtioNet MAC config | ✅ Funcional | MAC via config space |
| Logger (spdlog) | ✅ Funcional | File + console sinks |
| ConfigManager (JSON) | ✅ Funcional | Load/Save/Validate, all config structs |

---

## 2. Funcionalidades Parcialmente Implementadas

| Funcionalidade | % Real | Problemas |
|---------------|--------|-----------|
| Engine lifecycle | 30% | Shutdown bug impede cleanup; loop vazio; IPC handler falso |
| ModuleManager | 5% | Nenhum módulo carregado; todos getters retornam nullptr; interfaces IProfileManager/ITelemetry não existem |
| EventBus | 50% | Deadlock em reentrância; sem proteção contra dangling callbacks |
| IpcServer | 40% | Race condition crítica em Stop; params sempre vazio; sem timeout |
| VMBoot (BootManager) | 25% | Entry point incorreto (32-bit code → 64-bit exec); ACPI stub; cmdline sobrescrita |
| VirtioBlock queue processing | 40% | lastAvailIdx static (compartilhado entre instâncias); sem interrupção real |
| VirtioSerial queue processing | 40% | lastAvailIdx static; sem interrupção real |
| VirtioNet queue processing | 40% | lastAvailIdx static; ConfigRead retorna 1 byte (driver espera 4) |
| HealthMonitor | 40% | Callback de crash não conectado ao VmManager |
| VM Exit handling (general) | 35% | HLT para a VM; APIC não tratado; exceções não tratadas |

---

## 3. Funcionalidades Apenas Planejadas (Não Implementadas)

| Funcionalidade | Status | Onde deveria estar |
|---------------|--------|-------------------|
| Interrupt injection (APIC) | ❌ Não existe | VmExitHandler / novo módulo APIC |
| Timer emulation | ❌ Não existe | VmExitHandler |
| ACPI tables (RSDP, MADT, DSDT) | ❌ Stub vazio | BootManager::SetupAcpi |
| SMP boot (secondary CPUs) | ❌ Apenas HLT | VmManager::Boot / VmManager::RunVcpu |
| Kernel decompression | ❌ Não implementado | BootManager (bzImage setup code) |
| TAP network backend | ❌ Não existe | VirtioNet |
| QCOW2 image support | ❌ Não existe | VirtioBlock |
| Snapshots | ❌ Retorna false | VmManager |
| Module dynamic loading | ❌ Retorna false | ModuleManager |
| Reliable async I/O | ❌ Síncrono | VirtioBlock/Serial/Net |

---

## 4. Stubs Encontrados

| Arquivo | Stub | Impacto |
|---------|------|---------|
| `ModuleManager.cpp` | `LoadModules()` — seta `loaded=true` sem carregar módulo algum | Engine "inicializa" sem VM, render, input, nada |
| `ModuleManager.cpp` | `ReloadModule()` — retorna `false` | Nunca implementado |
| `BootManager.cpp` | `SetupAcpi()` — retorna `true` sem criar nada | Kernel Linux não encontra dispositivos |
| `engine-core/modules/IProfileManager.hpp` | Interface declarada mas classe `ProfileManager` não a implementa | Não compilaria se usado |
| `engine-core/modules/ITelemetry.hpp` | **Não existe** no projeto | Forward-declared em ModuleManager mas nunca definido |
| `VirtioDevice.cpp` | Classe base vazia, sem métodos ou membros | Ninguém usa; código morto |
| `ConfigManager.hpp` | `Get<T>()` / `Set<T>()` — causam **linker error** se chamados | API pública quebrada |
| `Engine.cpp` | `SetupIpcHandler()` — TODOs para start_vm/stop_vm/get_telemetry | Responde "ok" mas não faz nada |

---

## 5. Mocks Encontrados

| Arquivo | Mock | Descrição |
|---------|------|-----------|
| `WhpxContext.cpp` | `ProbeCapabilities()` | Cria partição sem setup, lê valores default, retorna `available=true` mesmo sem testar nada real |
| `Engine.cpp` | `SetupIpcHandler` handlers | start_vm/stop_vm retornam `{"status":"ok"}` sem executar ação alguma |
| `ModuleManager.cpp` | Todos os `Get*()` | Retornam `nullptr` porque o módulo nunca foi carregado |

---

## 6. Riscos Críticos (IMPEDEM FUNCIONAMENTO)

### 🔴 P0 — Crash Garantido

| # | Risco | Arquivo | Detalhe |
|---|-------|---------|---------|
| **R1** | **Entry point incompatível** | `BootManager.cpp:292` + `VmManager.cpp:238` | VCPU inicia em 64-bit long mode (LME+LMA ativo) mas entry point do bzImage é código 32-bit protegido. Crash na primeira instrução. |
| **R2** | **MMIO RIP advance incorreto** | `VmExitHandler.cpp:486` | Usa `ctx.VpContext.instructionCount` (total de instruções desde último exit) em vez de `ctx.MemoryAccess.InstructionLength` (tamanho da instrução atual). Pula para endereço aleatório em qualquer MMIO. |
| **R3** | **HLT exit para a VCPU** | `VmExitHandler.cpp:92` + `VirtualCpu.cpp:253` | HandleHlt retorna `false` que sai do loop de execução. Linux usa HLT extensivamente (idle, spinlocks, boot). VM morre na primeira idle. |
| **R4** | **APIC exit sem handler** | `WhpxContext.cpp:95` + `VmExitHandler.cpp:76` | X64ApicWriteExit habilitado mas cai em HandleUnhandled que retorna `false`. Qualquer acesso ao APIC (tentativa de configurar timer) para a VCPU. |
| **R5** | **Exception exits sem handler** | `WhpxContext.cpp:118` + `VmExitHandler.cpp:76` | ExceptionExitBitmap configurado para PageFault, GP, etc., mas não há caso `WHpRunVpExitReasonException` no switch. Qualquer exceção para a VCPU. |

### 🔴 P0 — Deadlock Garantido

| # | Risco | Arquivo | Detalhe |
|---|-------|---------|---------|
| **R6** | **VCPU thread nunca para** | `VirtualCpu.cpp:232` + `VmManager.cpp:47` | `VirtualCpu::Run()` checa sua própria `m_running`. `VmManager::Shutdown()` seta `m_vcpuRunning` (OUTRA variável) e dá join. As threads rodam para sempre. **Deadlock no shutdown.** |
| **R7** | **EventBus reentrância** | `EventBus.cpp:9` | Mutex não-recursivo em Publish; callback que chama Subscribe/Unsubscribe/Publish causa deadlock imediato. |

### 🔴 P0 — Boot Android Impossível

| # | Risco | Arquivo | Detalhe |
|---|-------|---------|---------|
| **R8** | **Sem interrupção real** | `VirtioMmioDevice.cpp:270` | SignalInterrupt só seta bit em registro MMIO. **Nunca injeta interrupção no VCPU.** Driver virtio espera notificação. I/O nunca completa do ponto de vista do guest. |
| **R9** | **IRQ mismatch** | `VmManager.cpp:387-412` vs `VmManager.cpp:210-212` | Cmdline diz `:2`, `:1`, `:3` (IRQs 2,1,3). Código cria devices com IRQs 5,6,7. Kernel registra ISR errada. |
| **R10** | **used ring sem wraparound** | `VirtioMmioDevice.cpp:257` | `usedIdx` não é módulo `q.num`. Após 256 buffers usados, escreve fora do anel, corrompendo memória do guest. |
| **R11** | **static lastAvailIdx** | `VirtioBlock.cpp:104`, `VirtioSerial.cpp:78/113`, `VirtioNet.cpp:86/120` | Variável compartilhada entre todas as instâncias da classe. Múltiplos devices do mesmo tipo se corrompem. |

---

## 7. Blockers para Primeiro Boot Android

### Ordem de Prioridade

```
P0:  R1 (entry point) + R3 (HLT) + R5 (exceptions) → VM crasha antes de qualquer código do kernel
P0:  R6 (deadlock shutdown) → Não é blocker de boot, mas impede desenvolvimento iterativo
P0:  R8 (sem interrupção) + R9 (IRQ mismatch) → virtio não funciona
P1:  R2 (MMIO RIP advance) → virtio MMIO corrompe execução
P1:  R10 (used ring) → corrompe memória após alguns IO
P2:  R4 (APIC) → Kernel não consegue configurar timer
P2:  ACPI stub → Kernel pode não detectar dispositivos corretamente
P3:  cmdline sobrescrita → BootManager permite customização mas VmManager sobrescreve
P3:  static lastAvailIdx → Problemático apenas com multi-instância
```

### Checklist para Primeiro Boot Real

- [ ] **Corrigir entry point**: Usar `code32Start` do header bzImage, ou pular direto para `startup_64`
- [ ] **Corrigir HLT handling**: Retornar `true` e permitir que a VM continue após HLT
- [ ] **Corrigir exception handling**: Adicionar caso para `WHpRunVpExitReasonException`
- [ ] **Corrigir MMIO RIP advance**: Usar `ctx.MemoryAccess.InstructionLength`
- [ ] **Implementar APIC handler**: Pelo menos aceitar writes sem crash
- [ ] **Implementar interrupção real**: Usar `WHpSetVirtualProcessorInterruptControllerState` ou `WHpSetVirtualProcessorRegisters` com APIC
- [ ] **Corrigir IRQ mismatch**: Alinhar cmdline com código (ou vice-versa)
- [ ] **Corrigir used ring wraparound**: Adicionar `% q.num`
- [ ] **Implementar ACPI mínimo**: RSDP + MADT + DSDT para Linux detectar hardware
- [ ] **Corrigir VCPU shutdown**: Adicionar método RequestStop() externo
- [ ] **Remover static lastAvailIdx**: Tornar member variable
- [ ] **Compilar kernel + ramdisk reais**

---

## 8. Porcentagem Real de Conclusão

| Módulo | Completude Real | Cobertura de Código | Funcional |
|--------|----------------|---------------------|-----------|
| **engine-core** | 15% | 70% do código existe | Logger+Config+EventBus funcionam com ressalvas |
| **vm-manager** | 10% | 80% do código existe | WHPX init/partition/memory/VCPU funcionam; TODO resto não |
| **android-system** | 20% | Configs escritas | Nenhuma imagem compilada ou testada |
| **render-bridge** | 2% | Apenas PoC | PoC Vulkan existe mas não integrado |
| **input-engine** | 2% | Apenas PoC | PoC Raw Input existe mas não integrado |
| **android-agent** | 0% | 0% | Não iniciado |
| **profile-manager** | 2% | Apenas stub | Classe vazia |
| **telemetry** | 2% | Apenas stub | Classe vazia |
| **launcher-ui** | 0% | 0% | Não iniciado |
| **installer/updater** | 0% | 0% | Não iniciado |
| **docs** | 40% | 5 documentos | ARQUITETURA, ROADMAP, API, BUILD, RISK, FASE_1, FASE_2, FASE_2_5 |

### Projeto Total: ~5%

### vm-manager (mais crítico): ~10%

### Android Boot Readiness: 0% (bloqueado pelos 11 problemas P0)

---

## 9. Próximos Passos Obrigatórios Antes da Fase 3

### Fase 2.6 — Correção de Bugs (prioridade máxima)

1. **Corrigir entry point do kernel** (BootManager + VmManager)
   - Usar `startup_64` entry point (kernel 64-bit direto) ou
   - Configurar VCPU em modo protegido 32-bit

2. **Corrigir HLT handling** (VmExitHandler)
   - HandleHlt retorna `true` (não para a VM)
   - Permitir que o kernel continue após HLT

3. **Corrigir exception handling** (VmExitHandler)
   - Adicionar caso `WHpRunVpExitReasonException`
   - Tratar PageFault, GP, InvalidOpcode

4. **Corrigir MMIO RIP advance** (VmExitHandler)
   - Usar `InstructionLength` do exit context

5. **Implementar APIC handler mínimo** (VmExitHandler/novo)
   - Aceitar writes no APIC sem crash

6. **Corrigir shutdown/VCPU stop** (VirtualCpu + VmManager)
   - Adicionar mecanismo de parada externa (flag atômica)

7. **Corrigir used ring wraparound** (VirtioMmioDevice)
   - `usedIdx % q.num`

8. **Remover static lastAvailIdx** (VirtioBlock, Serial, Net)
   - Tornar member variables

9. **Corrigir IRQ mismatch** (VmManager)
   - Alinhar cmdline com código

### Fase 2.7 — Boot Real (validação)

10. **Compilar kernel Linux 5.10 com virtio** (via WSL2 ou Docker)
11. **Criar initramfs mínimo** com shell
12. **Testar boot do kernel** na VM via WHPX
13. **Validar console serial** funcionando
14. **Validar virtio-blk** com disco root

### Somente então: Fase 3 (Render)

---

## 10. Resumo de Correções por Arquivo

| Arquivo | Correções Necessárias |
|---------|----------------------|
| `BootManager.cpp:292` | Entry point: usar `code32Start * 16` ou `startup_64` offset |
| `VmExitHandler.cpp:92` | HLT: retornar `true` |
| `VmExitHandler.cpp:76` | Adicionar switch case para Exception exit |
| `VmExitHandler.cpp:486` | RIP = ctx.VpContext.rip + ctx.MemoryAccess.InstructionLength |
| `VmExitHandler.cpp` | Adicionar APIC handler (registrar MMIO range ou I/O ports) |
| `WhpxContext.cpp:95` | Remover X64ApicWriteExit até ter APIC handler, ou adicionar handler |
| `VirtualCpu.cpp:232-263` | Adicionar `RequestStop()` + verificar flag externa no loop |
| `VmManager.cpp:47-51` | Chamar `cpu->RequestStop()` antes de join |
| `VmManager.cpp:210-212` | Corrigir IRQs na cmdline (5,6,7 em vez de 2,1,3) |
| `VmManager.cpp:238` | Se entry 32-bit: EFER LME/LMA = 0, CR4 PAE e CR3 = 0 |
| `VmManager.cpp:177` | Adicionar `TransitionTo(VmState::RUNNING)` após boot |
| `VmManager.cpp:118` | Remover `|| true` |
| `VirtioMmioDevice.cpp:257` | `usedIdx = (usedIdx + 1) % q.num` |
| `VirtioMmioDevice.cpp:270` | Implementar injeção de IRQ real (WHPX APIC ou sintético) |
| `VirtioBlock.cpp:104` | Remover `static`, usar member |
| `VirtioSerial.cpp:78,113` | Remover `static`, usar member |
| `VirtioNet.cpp:86,120` | Remover `static`, usar member |
| `VirtioNet.cpp:57-65` | ConfigRead retornar 4 bytes quando apropriado |
| `EventBus.cpp:9` | Usar mutex recursivo ou fila de eventos diferidos |
| `Engine.cpp:67` | Remover `if (!running) return;` de Shutdown() |
| `ModuleManager.cpp:16-23` | Implementar carregamento real de módulos |
| `IpcServer.cpp:78-88` | Usar overlapped I/O ou evento de cancelamento |
| `ConfigManager.cpp:160-172` | Salvar anti_jitter e raw_input_sink |
| `ConfigManager.cpp:149-157` | Salvar window_mode |

**Total estimado de correções: ~30 alterações em ~15 arquivos**
