# FASE 4.9C-FIX3 — Differential VMLAUNCH Baseline 0x870 vs 0x875

## Status

**FIX3 COMPLETO** — BaselineOnly implementado. Diff confirma comportamento IDÊNTICO entre 0x870 e 0x875. VMLAUNCH falha em ambos — regressão na build, não no path.

## Descoberta Principal

0x870 e 0x875 produzem resultados **bit-for-bit idênticos**:

| Campo | 0x870 | 0x875 |
|---|---|---|
| DeviceIoControl | True | True |
| ret | 368 | 368 |
| HeaderValid | 1 | 1 |
| TextLoaded | 1 | 1 |
| VmlaunchExecuted | 0 | 0 |
| VmlaunchSucceeded | 0 | 0 |
| ExitCount | 0 | 0 |
| VmresumeCount | 0 | 0 |
| SerialBuffer | vazio | vazio |
| FailureMask | 0x0 | 0x0 |
| PreVmlaunchCaptured | 0 | 0 |
| GuestRflags | 0x0 | 0x0 |
| VmEntryControls | 0x0 | 0x0 |
| IDT | 0x0 | 0x0 |

**Conclusão:** O VMLAUNCH failure NÃO é específico do 4.9C. Ambos os caminhos falham da mesma forma na build atual. O path 4.9A (0x870) que foi previamente "provado" não funciona mais com a build atual do driver.

## Causa Provável

1. **Payload** passou validação (HeaderValid=1, TextLoaded=1)
2. **VMCS config** parece válida (audit open_source_guided mostra Full=1)
3. **Nenhuma exception** capturada (FailureMask=0, sem __except)
4. **VmlaunchExecuted=0**: A linha `Result->VmlaunchExecuted = 1` (loader:7940) não foi alcançada
5. **Sem FailureMask bits set**: Nenhum `__leave` com bit de erro ocorreu

**Hipóteses:**
- `Appex48cAllocatePages()` falhando silenciosamente (retorna FALSE sem __leave?)
- Stack overflow com structs expandidos (48V agora ~520 bytes, 49A agora ~368 bytes)
- Regressão introduzida por alguma mudança nos structs compartilhados

## Mudanças FIX3

### 1. 0x875 BaselineOnly — dispatch idêntico ao 0x870

O dispatch do IOCTL 0x875 agora chama `Appex49aTimerInterruptInjection` diretamente, usando `APPEX_49A_TIMER_INTERRUPT_RESULT` como output, byte-for-byte igual ao 0x870.

```c
status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
    (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
```

### 2. Novo audit 0x879

**IOCTL:** `IOCTL_APPEX_49C_FIX3_BASELINE_DIFF_AUDIT_NO_RUNTIME` (0x879)
**Struct:** `APPEX_49C_FIX3_AUDIT_RESULT`
**Resultado:** FailureMask=0, Flags=0xFF (FINAL_PASS)

## Resultados

### Audit 0x879
**PASS** — FailureMask=0, Flags=0xFF

### Diff 0x870 vs 0x875
**IDÊNTICOS** — Ambos falham VMLAUNCH com FailureMask=0, VmlaunchExecuted=0.

### Pós-Runtime
- Sem novos minidumps
- Sem eventos 41/1001/6008
- APPEXHyper STOPPED

## Arquivos Alterados

| Arquivo | Mudança |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | +IOCTL 0x879, +FIX3 audit struct/flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +FIX3 audit declaration |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +FIX3 audit implementation |
| `driver/appexhyper/driver.c` | 0x875 dispatch chama 49A diretamente (BaselineOnly); +case 0x879 |

## Próximo Passo

1. Investigar por que `Appex48vSectionedPayloadLoader` não alcança `VmlaunchExecuted=1` sem setar nenhum FailureMask
2. Verificar `Appex48cAllocatePages()` — pode estar falhando sem __leave
3. Verificar stack overflow com structs expandidos
4. Corrigir a regressão e re-testar baseline
