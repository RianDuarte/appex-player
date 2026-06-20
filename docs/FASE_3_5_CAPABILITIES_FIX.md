# APPEXPlayer — Fase 3.5: Correção da Detecção de EPT

## Status: ✅ CONCLUÍDA

## Data: 18/06/2026

---

## Problema

O IOCTL `APPEX_GET_CAPABILITIES` retornava:

| Capability | Antes | Esperado |
|-----------|-------|----------|
| Intel VMX | YES | YES |
| Intel EPT | NO | **YES** |
| Unrestricted Guest | NO | **YES** |
| APICv | NO | **YES** |

Hardware real: Intel Core i7-13650HX (Raptor Lake), virtualization ativo no BIOS, Secure Boot desligado, testsigning On, Hyper-V/VBS não ativo.

## Causa Raiz

Em `cpuid.c:120-132`, a detecção de EPT/Unrestricted Guest/APICv era feita por **inferência do modelo do processador**:

```c
// Modelo extraído (bits [7:4] apenas):
Caps->Model = (cpuInfo[0] >> 4) & 0xF;  // → valor 7 (0x7) para i7-13650HX

// Comparação falha pois 7 < 26:
if (Caps->Model >= 26) { Caps->EptSupported = TRUE; }  // NUNCA executa
```

O i7-13650HX (Raptor Lake) tem CPUID display model `0xB7` (183), mas o campo `Model` só continha os bits [7:4] = `0x7` (7). Os bits extendidos [19:16] = `0xB` (11) eram armazenados em `ExtendedModel` mas nunca usados na comparação.

## Correção Aplicada

### 1. `cpuid.c` — MSR-based detection

Substituída a inferência por modelo por leitura direta de MSRs de capability (CPL 0, sem VMXON):

| MSR | Endereço | Uso |
|-----|----------|-----|
| `IA32_FEATURE_CONTROL` | `0x3A` | Lock bit + VMX enable |
| `IA32_VMX_EPT_VPID_CAP` | `0x48C` | Bit 0 → EPT suportado |
| `IA32_VMX_PROCBASED_CTLS` | `0x482` | Bit 63 → secondary controls disponíveis |
| `IA32_VMX_PROCBASED_CTLS2` | `0x48B` | Bit 39 → unrestricted guest; Bit 40 → APICv |

Função `AppexReadMsrSafe()` com SEH (`__try/__except`) para capturar #GP se a MSR for interceptada por hypervisor.

### 2. `appexhyper.h` — Novos campos no struct

Adicionados após `UmipSupported`:
```c
BOOLEAN FeatureControlLocked;
BOOLEAN FeatureControlVmxEnabled;
```

### 3. Sincronização dos structs

- `NativeBackend.hpp` — adicionados mesmos campos + corrigido `BrandString[48]` → `[49]`
- `appexhyper_test.cpp` — adicionados mesmos campos + corrigido `BrandString[48]` → `[49]` + prints dos novos campos

## Resultado Final

```
Intel VMX:         YES
Intel EPT:         YES
Unrestricted Guest: YES
APICv:             YES
Feature Ctrl Lock: YES
Feature Ctrl VMX:  YES
```

Todos os 6 testes passam. A detecção agora lê os MSRs reais da CPU em vez de inferir pelo modelo.

## Arquivos Modificados

| Arquivo | Mudança |
|---------|---------|
| `driver/appexhyper/cpuid.c` | MSR-based detection + `AppexReadMsrSafe()` |
| `driver/appexhyper/inc/appexhyper.h` | +`FeatureControlLocked`, `FeatureControlVmxEnabled` |
| `hypervisor-manager/include/hypervisor-manager/NativeBackend.hpp` | Sync struct + BrandString fix |
| `tests/native-backend/appexhyper_test.cpp` | Sync struct + prints |

## Artefatos

- `driver/appexhyper/build/appexhyper.sys` (14336 bytes, assinado)
- `tests/native-backend/appexhyper_test.exe` (recompilado)

## Próximos Passos (fora do escopo desta fase)

- Avançar para VMXON (Fase 4)
- VMCS setup
- EPT page tables
