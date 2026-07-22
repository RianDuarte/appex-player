# BOOTFAST-6A: HyperPlatform Backend — Plano de Migração

## Status Atual

O HyperPlatform backend está integrado como implementação paralela.
O driver APPEX original continua intacto. O backend é selecionado
automaticamente via `AppexVmxEngineInitializeOffline()`.

## Estrutura de Arquivos

```
driver/appexhyper/backend/
├── ihypervisor_backend.h           # Interface C (vtable) para backends de hipervisor
├── hyperplatform_backend.h         # Contexto + declarações do backend HP
├── hyperplatform_backend.cpp       # Implementação do backend + factory
├── LICENSE                         # MIT License (HyperPlatform)
├── BUILD.md                        # Este arquivo
└── hyperplatform/
    ├── hp_core.cpp                 # Código HP adaptado: VMXON, VMCS, VMLAUNCH, VMEXIT
    ├── hp_ept.cpp                  # EPT identity mapping (adaptado do HP)
    ├── hp_x64.asm                  # Entry point assembly (cópia do HP)
    └── inc/
        ├── ia32_type.h             # Tipos IA32: VMCS fields, MSRs, EPT (cópia do HP)
        ├── common.h                # Macros comuns, bugcheck codes (cópia do HP)
        ├── vmm_structs.h           # ProcessorData, VmmInitialStack, GuestContext
        ├── asm.h                   # Declarações de funções assembly
        ├── log.h                   # Stub (HP logging desativado)
        └── performance.h           # Stub (HP performance desativado)
```

## IOCTLs Implementados

| IOCTL | Código | Handler | Backend Function |
|-------|--------|---------|-----------------|
| BUILD_IDENTITY | 0x900 | Existente | — |
| VMXON_OFF_ENABLED_ONCE | 0x90C | **NOVO** | BackendVMXOn + BackendVMXOff |
| VMCS_ALLOC_LOAD_ONCE | 0x90E | **NOVO** | BackendVMXOn + BackendCreateVM |
| VMCS_WRITE_HLT_STATE_ONCE | 0x90F | **NOVO** | BackendSetupVMCS |
| VMLAUNCH_HLT_ONCE | 0x910 | **NOVO** | BackendRun |
| VMCS_AUDIT_ONCE | 0x911 | Existente | — |

## Como Compilar

```powershell
# No diretório do driver:
cd driver\appexhyper
.\build_driver.bat
```

Ou abrir `appexhyper.sln` no Visual Studio 2022 e compilar.

O backend é compilado automaticamente — não requer flags especiais.

## Dependências

- Windows Driver Kit (WDK) 10.0.26100.0
- Microsoft Macro Assembler (ml64.exe) para hp_x64.asm
- Nenhuma dependência externa adicional

## Próximos Passos (Ordem Recomendada)

### 1. VMXON + VMXOFF (0x90C)
**Testar:** `IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE`
**Verificar:** `APPEXHYPER_VMXON_OFF_RESULT.VmxonSucceeded == 1`
**Risco:** Baixo — VMXON/OFF é operação simples

### 2. VMCS Alloc + Load (0x90E)
**Testar:** `IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE`
**Verificar:** `VmcsLoadedFinal == 1`
**Risco:** Baixo — alocação + VMCLEAR + VMPTRLD

### 3. VMCS Write + HLT State (0x90F)
**Testar:** `IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE`
**Verificar:** `VmlaunchAllowed == 1`
**Risco:** Médio — VMCS setup complexo, pode precisar ajustes nos controles

### 4. VMLAUNCH + HLT VMEXIT (0x910) — PRIMEIRO MARCO
**Testar:** `IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE`
**Verificar:** O entry point assembly captura o VMEXIT e chama VmmVmExitHandler
**Verificar:** DbgPrint mostra "APPEX HP: VMEXIT reason=12" (HLT)
**Risco:** Alto — é o primeiro ciclo real de VMX non-root → root
**Recuperação:** Se BSOD, o driver APPEX original ainda funciona

### 5. CPUID VMEXIT
**Ativar:** CPUID exiting no VMCS (processor-based controls bit 0)
**Adaptar:** VmmpHandleCpuid() para Android (retornar valores apropriados)
**Testar:** Guest executa CPUID → VMEXIT → handler avança RIP → VMRESUME

### 6. EPT Identity Mapping
**Ativar:** hp_ept.cpp com identity map 0-4GB
**Configurar:** EPTP no VMCS
**Testar:** Guest acessa memória mapeada via EPT

### 7. Guest RAM + Bootloader Android
**Alocar:** Região de RAM guest (ex: 0x100000-0x10000000)
**Copiar:** Bootloader/ kernel para a região mapeada
**Configurar:** Guest RIP = entry point, Guest RSP = stack
**VMLAUNCH**

### 8-10. Kernel → SurfaceFlinger → Launcher
Etapas progressivas: timer, I/O, IRQ, GPU

## Riscos Conhecidos

1. **Entry point assembly:** hp_x64.asm usa layout de stack específico. A VMM stack
   deve conter ProcessorData* no local esperado.

2. **C++ no driver kernel:** hp_core.cpp e hp_ept.cpp usam C++. `RuntimeTypeInfo` está
   desabilitado no vcxproj.

3. **MSR bitmap:** hp_core.cpp constrói MSR bitmap que intercepta MSRs específicas.
   Pode ser necessário ajustar para o Android guest.

4. **EPT identity map cobre 0-4GB:** hp_ept.cpp usa 2MB large pages. Para >4GB,
   precisará de páginas de 4KB ou 1GB.

5. **Não há suporte a hotplug/multi-CPU:** A implementação atual é single-CPU.
   Para SMP Android, será necessário executar VMPTRLD + VMLAUNCH em cada core.

## Rollback

Para desativar o backend HP e voltar ao driver APPEX original:
1. Remover `AppexBackendSelect(BackendKind_HyperPlatform)` de `appex_vmx_engine.c`
2. Recompilar sem as flags do backend
3. Ou simplesmente não enviar IOCTLs 0x90C-0x910 (o backend nunca é ativado)

O driver APPEX original permanece 100% funcional em paralelo.
