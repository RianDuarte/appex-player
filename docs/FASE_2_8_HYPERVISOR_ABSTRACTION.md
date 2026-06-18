# APPEXPlayer — Fase 2.8: Hypervisor Abstraction Layer

## Data: 17/06/2026

---

## Resumo

Criada a **Hypervisor Abstraction Layer** que elimina a dependência obrigatória de WHPX/Hyper-V.

O `vm-manager` agora depende APENAS da interface `IHypervisorBackend`. WHPX virou um backend opcional. Um backend nativo (VT-x/AMD-V direto) foi planejado para o futuro.

---

## Nova Arquitetura

```
ANTES:  VmManager → WhpxContext (WHPX obrigatório)
DEPOIS: VmManager → IHypervisorBackend ← WhpxBackend (opcional)
                                        ← NativeBackend (futuro, sem Hyper-V)
```

### Prioridade de backends:
1. **NativeBackend** (VT-x/AMD-V direto — sem Hyper-V) → ⏳ stub
2. **WhpxBackend** (WHPX via Hyper-V) → ✅ funcional
3. **Nenhum** → erro explicativo

---

## Arquivos Criados (7)

| Arquivo | Descrição |
|---------|-----------|
| `engine-core/modules/IHypervisorBackend.hpp` | Interface abstrata do hypervisor (todos os backends implementam) |
| `hypervisor-manager/include/hypervisor-manager/HypervisorManager.hpp` | Factory + detecção automática de backends |
| `hypervisor-manager/src/HypervisorManager.cpp` | Probe: CPU, VMX/SVM, Hyper-V, WHPX; recomendação |
| `hypervisor-manager/include/hypervisor-manager/WhpxBackend.hpp` | Backend WHPX (refatorado do WhpxContext) |
| `hypervisor-manager/src/WhpxBackend.cpp` | Implementação WHPX via IHypervisorBackend |
| `hypervisor-manager/include/hypervisor-manager/NativeBackend.hpp` | Backend nativo VT-x/AMD-V (stub) |
| `hypervisor-manager/src/NativeBackend.cpp` | Stub — retorna false, preparado para driver kernel |

## Arquivos Modificados (5)

| Arquivo | Mudança |
|---------|---------|
| `vm-manager/include/vm-manager/VmManager.hpp` | Agora usa `IHypervisorBackend*` + implementa `IVmExitHandler` |
| `vm-manager/src/VmManager.cpp` | Usa `HypervisorManager::Probe()` + `CreateBest()` |
| `vm-manager/include/vm-manager/VirtualMemory.hpp` | `Allocate()` recebe `IHypervisorBackend*` |
| `vm-manager/src/VirtualMemory.cpp` | Chama `MapMemory()`/`UnmapMemory()` da interface |
| `CMakeLists.txt` (raiz) | Adicionado `add_subdirectory(hypervisor-manager)` |

## Arquivos Removidos (do vm-manager)

| Arquivo | Destino |
|---------|---------|
| `vm-manager/include/vm-manager/WhpxContext.hpp` | Substituído por `WhpxBackend.hpp` |
| `vm-manager/src/WhpxContext.cpp` | Substituído por `WhpxBackend.cpp` |

---

## Detecção Automática de Backend

O `HypervisorManager::Probe()` executa em tempo real:

```cpp
auto probe = HypervisorManager::Probe();
// Resultado:
//   probe.cpuVtxSupported   → true se CPU tem VMX
//   probe.hyperVEnabled     → true se Hyper-V está ativo
//   probe.whpxProbe.available → true se whpx.dll existe
//   probe.recommended       → melhor backend disponível
//   probe.recommendationReason → explicação legível
```

### 3 cenários de detecção:

| Cenário | CPU VMX | Hyper-V | WHPX | Recomendação |
|---------|---------|---------|------|-------------|
| **Ideal** | ✅ | ❌ | ❌ | NativeBackend (futuro) |
| **Hyper-V ativo** | ✅ | ✅ | ✅ | WhpxBackend |
| **Sem virtualização** | ❌ | ❌ | ❌ | Erro |

---

## Como WHPX Foi Isolado

1. **Interface comum**: `IHypervisorBackend` define todas as operações
2. **WhpxBackend**: Implementa a interface chamando WHPX API internamente
3. **Nenhum include de WHPX fora do WhpxBackend**: `WinHvPlatform.h` só existe em `WhpxBackend.cpp`
4. **VmManager cego para o backend**: Chama `m_hypervisor->CreateVcpu(i)`, sem saber se é WHPX ou Native
5. **VirtualMemory cego**: Chama `m_hypervisor->MapMemory()`, sem saber o backend

---

## NativeBackend — Próximos Passos

O NativeBackend não está implementado. É um stub que retorna `false` para todas as operações.

### O que falta:
1. **Driver kernel** (`appexhyper.sys`): Executa VMX root mode no ring 0
   - VMXON/VMXOFF
   - VM entries/exits
   - EPT (Extended Page Tables)
   - MSR bitmaps
   - Interrupção via APICv
2. **User-mode library** (`appexhyper.dll`): Comunicação com driver via IOCTL
3. **NativeBackend.cpp**: Chamar a DLL em vez de WHPX

### Riscos do driver kernel:
- Requer assinatura digital (WHQL) para Windows 10/11
- Desenvolvimento complexo (~10k linhas para VMX mínimo)
- Manutenção por versão do Windows
- Anticheat pode detectar driver não assinado
- Blue screens durante desenvolvimento

---

## Impacto no Roadmap

| Aspecto | Antes | Depois |
|---------|-------|--------|
| Dependência mínima | WHPX obrigatório | Nenhuma (NativeBackend) |
| Hyper-V exigido | Sim | Não |
| Portabilidade | Windows only | Windows (KVM futuro?) |
| Complexidade | Menos código | +1 módulo (hypervisor-manager) |
| Performance | Limitada pelo WHPX | Potencialmente melhor (VT-x direto) |

### Fases afetadas:
- **Fase 3+ (Render, Input, etc.)**: NENHUMA — todas dependem de `IHypervisorBackend`
- **NativeBackend**: Implementação postergada para pós-Fase 10

---

## Conclusão Honesta

**APPEXPlayer possui arquitetura preparada para funcionar sem WHPX/Hyper-V no futuro, mas atualmente ainda depende de WHPX para executar VMs.**

O NativeBackend é apenas um **stub que retorna false** — não executa nada. Sem WHPX disponível, não há execução de VM possível neste momento.

### Status real de cada componente

| Componente | Status Real | Evidência |
|-----------|-------------|-----------|
| `IHypervisorBackend` (interface) | ✅ Completa | Define todo o contrato |
| `HypervisorManager` (detecção) | ✅ Completa | Detecta CPU, VMX, Hyper-V, WHPX |
| `WhpxBackend` | ✅ Funcional | Refatorado do WhpxContext, compila |
| **`NativeBackend`** | **❌ Stub — não funcional** | **Todas as operações retornam `false`** |
| Execução de VM sem WHPX | **❌ Impossível** | NativeBackend não implementado |

### O que mudou de verdade

| Aspecto | Antes | Depois | Impacto Real |
|---------|-------|--------|-------------|
| WHPX | Obrigatório no código | Isolado em backend opcional | ✅ Arquitetura melhor, depende só da interface |
| Hyper-V | Obrigatório | Obrigatório (sem alternativa funcional) | ❌ Na prática, nada mudou |
| NativeBackend | Não existia | Stub criado | ⚠️ Arquitetura pronta, implementação zero |
| VM sem Hyper-V | Impossível | Impossível (NativeBackend é stub) | ❌ Sem mudança prática |

### Resumo

A Fase 2.8 criou a **arquitetura** para independência de WHPX, mas a **implementação** que permite rodar sem WHPX (NativeBackend + driver kernel) ainda não começou. O trabalho real estimado para o NativeBackend é comparável ao WHPX já escrito — aproximadamente 10-15 mil linhas de código de driver kernel.
