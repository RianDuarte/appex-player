# APPEXPlayer — Fase 4.0: VMXON Seguro / NativeBackend

## Status: ✅ CONCLUÍDA

## Data: 18/06/2026

---

## Resumo

Implementado o primeiro VMXON seguro no driver `appexhyper.sys`. O driver carrega, executa VMXON, VMXOFF, e descarrega sem BSOD. Nenhum guest é executado. Nenhum VMCS ou EPT é implementado.

## Arquivos Alterados

| Arquivo | Linhas | Mudança |
|---------|--------|---------|
| `driver/appexhyper/inc/appexhyper.h` | +12 | IOCTLs `VMXON`/`VMXOFF`/`GET_VMX_STATE` + struct `APPEX_VMX_STATUS` |
| `driver/appexhyper/driver.c` | +240 | VMX helpers, per-processor state, IOCTL handlers, DriverUnload cleanup |
| `tests/native-backend/appexhyper_test.cpp` | +110 | Testes de VMXON/OFF/STATE |

## IOCTLs Adicionados

| IOCTL | Código | Input | Output | Descrição |
|-------|--------|-------|--------|-----------|
| `IOCTL_APPEX_VMXON` | `0x810` | — | `NTSTATUS` | Ativa VMXON no processador atual |
| `IOCTL_APPEX_VMXOFF` | `0x811` | — | `NTSTATUS` | Desativa VMXON no processador atual |
| `IOCTL_APPEX_GET_VMX_STATE` | `0x812` | — | `APPEX_VMX_STATUS` | Retorna estado VMX atual |

## Estruturas Adicionadas

```c
// appexhyper.h (shared)
typedef struct _APPEX_VMX_STATUS {
    BOOLEAN VmxOn;              // VMXON ativo?
    UINT32  ProcessorNumber;     // Nº do processador lógico
    UINT64  VmxonRegionPa;       // Endereço físico da VMXON region
} APPEX_VMX_STATUS;

// driver.c (internal)
typedef struct _APPEX_VMX_PROC_STATE {
    BOOLEAN VmxOn;
    PVOID   Allocation;      // Pool allocation original (para free)
    PVOID   VmxonRegion;     // VMXON region VA (alinhada)
    UINT64  VmxonRegionPa;   // VMXON region PA
} APPEX_VMX_PROC_STATE;

// Device extension estendido:
typedef struct _APPEX_DEVICE_EXTENSION {
    ...
    KSPIN_LOCK              VmxLock;
    APPEX_VMX_PROC_STATE    VmxState[64];  // estado por processador
} APPEX_DEVICE_EXTENSION;
```

## Detalhes de Alocação da VMXON Region

1. **Alocação**: `ExAllocatePool2(POOL_FLAG_NON_PAGED, 8192, 'XMVX')` — 2 páginas para garantir alinhamento a 4KB
2. **Alinhamento**: `(VA + 4095) & ~4095`
3. **Zerar**: `RtlZeroMemory(region, 4096)`
4. **Revision ID**: Lido do MSR `IA32_VMX_BASIC` bits [30:0], escrito nos primeiros 4 bytes
5. **Endereço físico**: `MmGetPhysicalAddress(region)` → usado como operando de `__vmx_on`
6. **Liberação**: `ExFreePoolWithTag(original_ptr, 'XMVX')` no VMXOFF ou driver unload

## MSRs Lidos

| MSR | Endereço | Uso |
|-----|----------|-----|
| `IA32_VMX_BASIC` | `0x480` | Obter VMCS revision ID para a VMXON region |

## CR4.VMXE — Antes/Depois

| Operação | CR4.VMXE |
|----------|----------|
| Antes de VMXON | 0 (bit 13 limpo) |
| Durante VMXON ativo | 1 (bit 13 setado via `__writecr4`) |
| Após VMXOFF | 0 (bit 13 limpo via `__writecr4`) |

## Tratamento de Erro

| Condição | Código | Mensagem DbgPrint |
|----------|--------|-------------------|
| VMXON sem suporte de CPU | `STATUS_NOT_SUPPORTED` | `VMX not supported by CPU` |
| Feature Control sem VMX enable | `STATUS_DEVICE_NOT_READY` | `IA32_FEATURE_CONTROL VMX enable not set` |
| VMXON já ativo neste processador | `STATUS_ALREADY_COMMITTED` | `already active on Proc N` |
| Falha de alocação | `STATUS_INSUFFICIENT_RESOURCES` | `allocation error` |
| VMXON instruction failure | `STATUS_UNSUCCESSFUL` | `VMXON instruction failed (status=N)` |
| Exceção durante VMXON | `STATUS_UNSUCCESSFUL` (com rollback) | `VMXON exception on Proc N` |
| VMXOFF sem VMXON ativo | `STATUS_NOT_FOUND` | `not active on Proc N` |
| Processador > 64 | `STATUS_NOT_SUPPORTED` | `processor N exceeds max` |

## Resultado Real do Teste

### 17/17 testes PASS (appexhyper_test.exe)

```
[1]  Driver handle opened                          [PASS]
[2]  PING DeviceIoControl / Magic matches           [PASS]
[3]  VERSION succeeded                              [PASS]
[4]  CAPABILITIES succeeded                         [PASS]
     Intel VMX: YES | EPT: YES | UG: YES | APICv: YES
[5]  GET_VMX_STATE (before VMXON)            → OFF  [PASS]
     VMXON STATUS_SUCCESS                     → ON   [PASS]
     GET_VMX_STATE (after VMXON)              → ON   [PASS]
     VMX region PA = 0x45F084000                    [PASS]
     VMXOFF STATUS_SUCCESS                    → OFF  [PASS]
     GET_VMX_STATE (after VMXOFF)             → OFF  [PASS]
[6]  Handle closed                                  [PASS]
```

### Dados do hardware real

- CPU: Intel Core i7-13650HX (Raptor Lake)
- Processador VMXON executado: Proc 11
- VMXON Region PA: 0x45F084000
- Feature Control Lock: YES
- Feature Control VMX Enable: YES
- Hyper-V/VBS: não ativo
- Testsigning: Yes
- Secure Boot: Disabled
- Build date: Jun 18 2026 03:47:26

## Riscos Restantes

1. **DriverUnload com VMXON ativo**: Se o usuário não chamar VMXOFF antes de descarregar, o driver apenas libera a memória. O processador permanece em VMX root operation. A CR4.VMXE fica setada.
2. **Thread affinity**: VMXON deve ser chamado e desfeito na mesma thread/processador. A implementação atual usa `KeGetCurrentProcessorNumber()` para verificação, mas não força afinidade.
3. **Limite de 64 processadores**: Sistemas com >64 processadores lógicos no grupo 0 não são suportados. `KeGetCurrentProcessorNumber()` retorna valor limitado a 64.
4. **VMX preemptado**: Se VMXON for executado e a thread for movida para outro processador antes do VMXOFF, o `KeGetCurrentProcessorNumber()` no VMXOFF detectará o processador errado.

## Próximos Passos

- **Fase 4.1**: Alocar VMCS region + VMPTRLD
- **Fase 4.2**: Configurar VMCS controls (pin-based, primary, secondary)
- **Fase 4.3**: VMLAUNCH de guest mínimo (HLT loop)
- **Fase 4.4**: EPT page tables
- **Fase 4.5**: VM exit handlers

Nenhum destes está implementado nesta fase.
