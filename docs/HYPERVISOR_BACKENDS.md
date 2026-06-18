# APPEXPlayer — Hypervisor Abstraction Layer

## Visão Geral

O APPEXPlayer possui uma camada de abstração de hypervisor ("Hypervisor Abstraction Layer") que permite suportar múltiplos backends de virtualização sem modificar o resto do sistema.

**Princípio fundamental**: O `vm-manager` depende APENAS da interface `IHypervisorBackend`. Nenhum código além dos backends específicos conhece detalhes da plataforma (WHPX, VT-x, etc.).

---

## Arquitetura

```
vm-manager (VmManager)
    │
    │ [usa IHypervisorBackend — NUNCA WHPX diretamente]
    ▼
IHypervisorBackend (engine-core/modules/)
    │
    ├── WhpxBackend (hypervisor-manager/)
    │   ├── Usa WHPX API (WinHvPlatform.h)
    │   ├── Opcional: requer Hyper-V + WHPX
    │   └── Modo de compatibilidade
    │
    └── NativeBackend (hypervisor-manager/)
        ├── Usa VT-x / AMD-V diretamente
        ├── Backend PRINCIPAL (futuro)
        ├── Requer driver kernel (não implementado)
        └── Performance máxima, sem Hyper-V
```

### Fluxo de Detecção

```
HypervisorManager::Probe()
    │
    ├── 1. Verificar CPU: VMX (Intel) ou SVM (AMD)?
    │      ├── SIM: CPU compatível
    │      └── NÃO: Erro (virtualização necessária)
    │
    ├── 2. Hyper-V está ativo?
    │      ├── SIM: VT-x está ocupado → WHPX apenas
    │      └── NÃO: NativeBackend possível
    │
    ├── 3. WHPX disponível?
    │      ├── SIM: Adicionar como opção
    │      └── NÃO: Apenas NativeBackend
    │
    └── 4. Recomendar melhor backend:
           Priority: Native > WHPX > Erro
```

---

## Interface IHypervisorBackend

Arquivo: `engine-core/modules/IHypervisorBackend.hpp`

```cpp
class IHypervisorBackend {
    // Lifecycle
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;

    // Partition
    virtual bool CreatePartition(uint32_t cpuCount, uint64_t ramMB) = 0;
    virtual bool DestroyPartition() = 0;

    // Memory
    virtual bool MapMemory(void* hostVa, uint64_t gpa, size_t size) = 0;
    virtual bool UnmapMemory(uint64_t gpa, size_t size) = 0;

    // VCPU
    virtual bool CreateVcpu(uint32_t index) = 0;
    virtual bool DestroyVcpu(uint32_t index) = 0;
    virtual bool RunVcpu(uint32_t index) = 0;
    virtual bool RequestStopVcpu(uint32_t index) = 0;

    // Registers
    virtual bool SetRegisters(uint32_t vcpuIndex, const CpuRegisters& regs) = 0;
    virtual bool GetRegisters(uint32_t vcpuIndex, CpuRegisters& regs) = 0;
    virtual bool SetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t value) = 0;
    virtual bool GetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t& value) = 0;

    // Metadata
    virtual HypervisorBackendType GetType() const = 0;
    virtual HypervisorCapabilities GetCapabilities() const = 0;

    // Exit handler
    virtual void SetExitHandler(IVmExitHandler* handler) = 0;
};
```

---

## Backends

### 1. NativeBackend (PRINCIPAL — Futuro)

**⚠️ Status**: **STUB NÃO FUNCIONAL** — todas as operações retornam `false`.

Este backend não executa VMs. Serve apenas como placeholder arquitetural.

**Descrição**: Acesso direto a VT-x (Intel) ou AMD-V (AMD) sem dependência de Hyper-V.

**Requisitos**:
- CPU com suporte a virtualização (VMX ou SVM)
- Hyper-V desabilitado (VT-x livre)
- **Driver kernel Windows** no ring 0 (para VMX root mode)

**Este é o maior desafio técnico do projeto.**

**Arquitetura do driver** (planejamento futuro):
```
NativeBackend (user-mode)
    │
    ├── IOCTL → appexhyper.sys (kernel-mode driver)
    │       │
    │       ├── VMXON / VMXOFF
    │       ├── VM-entry / VM-exit handling
    │       ├── EPT (Extended Page Tables)
    │       ├── MSR bitmaps
    │       └── Interrupt injection (APICv)
    │
    └── Event-driven: WaitForMultipleObjects + completion events
```

**Riscos**:
- Driver kernel requer assinatura digital (WHQL)
- Desenvolvimento complexo (VMX root mode é ~10k linhas)
- Manutenção por versão do Windows
- Anticheat pode detectar driver não assinado

### 2. WhpxBackend (COMPATIBILIDADE — Atual)

**Status**: ✅ Funcional (refatorado do WhpxContext original)

**Descrição**: Usa Windows Hypervisor Platform API.

**Requisitos**:
- Windows 10 20H1+ (build 19041+)
- Hyper-V habilitado
- WHPX habilitado
- CPU com VT-x/AMD-V

**Limitações**:
- Requer Hyper-V ativo (conflita com VMWare/VirtualBox)
- Performance ligeiramente inferior ao Native (VM-exits passam pelo Hyper-V)
- API Windows, não portável

---

## HypervisorManager

Arquivo: `hypervisor-manager/include/hypervisor-manager/HypervisorManager.hpp`

```cpp
class HypervisorManager {
    // Procurar backends disponíveis
    static SystemProbeResult Probe();

    // Criar o melhor backend disponível
    static std::unique_ptr<IHypervisorBackend> CreateBest(const SystemProbeResult& probe);

    // Criar backend específico
    static std::unique_ptr<IHypervisorBackend> Create(HypervisorBackendType type);

    // Obter mensagem de erro
    static std::string GetErrorMessage(const SystemProbeResult& probe);
};
```

---

## Mudanças em Relação à Arquitetura Anterior

### Antes (Fases 0-2.7)
```
VmManager → WhpxContext (WHPX direto, sem abstração)
```

### Depois (Fase 2.8+)
```
VmManager → IHypervisorBackend ← WhpxBackend
                               ← NativeBackend (futuro)
```

### Arquivos removidos do vm-manager
- `WhpxContext.hpp` / `WhpxContext.cpp` — movido para `hypervisor-manager/WhpxBackend`

### Arquivos criados
- `engine-core/modules/IHypervisorBackend.hpp`
- `hypervisor-manager/include/hypervisor-manager/HypervisorManager.hpp`
- `hypervisor-manager/include/hypervisor-manager/WhpxBackend.hpp`
- `hypervisor-manager/include/hypervisor-manager/NativeBackend.hpp`
- `hypervisor-manager/src/HypervisorManager.cpp`
- `hypervisor-manager/src/WhpxBackend.cpp`
- `hypervisor-manager/src/NativeBackend.cpp`

### Arquivos modificados
- `vm-manager/include/vm-manager/VmManager.hpp` — usa IHypervisorBackend
- `vm-manager/src/VmManager.cpp` — usa HypervisorManager para criar backend
- `vm-manager/include/vm-manager/VirtualMemory.hpp` — usa IHypervisorBackend
- `vm-manager/src/VirtualMemory.cpp` — usa MapMemory/UnmapMemory da interface
- `CMakeLists.txt` (raiz) — adicionado hypervisor-manager
- `vm-manager/CMakeLists.txt` — depende de hypervisor-manager

---

## Impacto Real no Projeto

### O que muda de fato?

A arquitetura agora **permite** que no futuro o APPEXPlayer rode sem WHPX. Porém:

| Afirmação | É verdade? |
|-----------|------------|
| "APPEXPlayer funciona sem Hyper-V" | ❌ **Falso.** NativeBackend é stub. WHPX ainda é o único backend funcional. |
| "WHPX foi eliminado" | ❌ **Falso.** WHPX foi isolado, mas ainda é obrigatório para execução. |
| "A arquitetura está preparada" | ✅ **Verdade.** `IHypervisorBackend` permite adicionar NativeBackend sem mexer no resto. |
| "NativeBackend está em desenvolvimento" | ❌ **Falso.** É um stub vazio. O desenvolvimento não começou. |

### NativeBackend: o trabalho real

Implementar o NativeBackend requer:

1. **Driver kernel** (ring 0): ~10.000-15.000 linhas de C
   - VMXON/VMXOFF, VM entries/exits
   - EPT (Extended Page Tables)
   - MSR bitmaps, I/O bitmaps
   - Interrupt injection (APICv)
   - Driver entry/IOCTL interface
2. **Assinatura digital**: WHQL ou test signing
3. **Testes de segurança**: BSODs durante desenvolvimento
4. **Manutenção**: Compatibilidade com cada versão do Windows

**Estimativa**: comparável a todo o WHPX backend já escrito.

---

## Próximos Passos

### Curto prazo (Fase 3+)
- Finalizar validação do WhpxBackend (único backend funcional)
- RenderBridge com Vulkan/DX12
- Nenhuma dependência de WHPX no render

### Médio prazo (Fase 4-10)
- InputEngine
- Android Agent
- Free Fire

### Longo prazo (Pós-lançamento)
- Implementar NativeBackend com driver kernel **se houver demanda**
- Remover dependência de Hyper-V completamente
- KVM backend para Linux host?
