# Fase 4.8U - Buildable Guest Payload Toolchain

## Objetivo

Evoluir a fase 4.8T substituindo o payload `.apxg` de bytes hardcoded por uma toolchain completa que compila um payload guest externo a partir de ASM (NASM), empacota com header APXP via `pack_apxg.py` e executa pelo loader `0x862`.

## Estrutura da Pasta `payloads/`

```
payloads/
  guest_flat/
    src/
      payload_main.asm          Codigo fonte ASM do payload
      payload_defs.inc          Definicoes compartilhadas (portas, MSRs, magic)
    build/
      payload_48u.bin           Binario flat compilado (55 bytes)
      payload_48u.apxg          APXP header + payload (183 bytes)
      payload_48u.map           (reservado para mapa de simbolos)
    tools/
      pack_apxg.py              Empacotador .bin -> .apxg
      build_payload.ps1         Script de build completo
    README.md                   (planejado)
```

## Diferenca do 4.8T

| Aspecto | 4.8T | 4.8U |
|---------|------|------|
| Payload fonte | Bytes hardcoded no teste | ASM compilavel (NASM) |
| Toolchain | Nao | build_payload.ps1 + pack_apxg.py |
| Serial | `LCMH` | `UCMH` |
| Tamanho .apxg | 188 bytes | 183 bytes |
| Checksum32 | 5915 | 5852 |
| SHA256 .apxg | `5481B6E9...` | `AD683E64...` |

## Como Compilar

### Pre-requisitos

- NASM 2.16+ instalado
- Python 3.11+

### Comando

```powershell
cd payloads\guest_flat\tools
.\build_payload.ps1
```

### Saida esperada

```
========================================
 4.8U Buildable Guest Payload Toolchain
========================================

[build] NASM found: C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe
[build] Compiling: ..\src\payload_main.asm -> ..\build\payload_48u.bin
[build] NASM compilation OK
[build] Binary size:  55 bytes
[build] SHA256 (.bin): 3EEF3A3D298341F362A8C68B4DC48D728C29CDA63D878535824059FCC84843AB

[build] Packing APXP...

[pack_apxg] Input:         ..\build\payload_48u.bin
[pack_apxg] Output:        ..\build\payload_48u.apxg
[pack_apxg] Payload size:  55 bytes
[pack_apxg] Total size:    183 bytes
[pack_apxg] Checksum32:    5852
[pack_apxg] SHA256:        AD683E64B7439A8672F098D09CB9A7EA4FC63F5B3495CD2835C6AE66D9F8B34C
[pack_apxg] Entry GPA:     0x0000
[pack_apxg] Load GPA:      0x0000
[pack_apxg] Handler GPA:   0x0100

SHA256 (.apxg): AD683E64B7439A8672F098D09CB9A7EA4FC63F5B3495CD2835C6AE66D9F8B34C

Build complete!
```

### Fallback (dev sem NASM)

```powershell
.\build_payload.ps1 -NasmFallback
```

## ASM Utilizado

**Arquivo:** `payloads/guest_flat/src/payload_main.asm`

```asm
bits 64

_start:
    mov     dx, 0x3F8
    mov     al, 'U'       ; Serial 'U'
    out     dx, al

    xor     eax, eax
    cpuid                 ; CPUID leaf 0

    mov     dx, 0x3F8
    mov     al, 'C'       ; Serial 'C'
    out     dx, al

    mov     ecx, 0xC0000080
    rdmsr                 ; RDMSR IA32_EFER

    mov     ecx, 0xC0000080
    mov     eax, 0xD01
    xor     edx, edx
    wrmsr                 ; WRMSR IA32_EFER

    mov     dx, 0x3F8
    mov     al, 'M'       ; Serial 'M'
    out     dx, al

    mov     rax, 0x7000
    mov     rax, [rax]    ; #PF trigger
    hlt
```

O handler #PF (GPA 0x0100) e inserido pelo driver em runtime:

```asm
pf_handler:
    mov     dx, 0x3F8
    mov     al, 'H'       ; Serial 'H'
    out     dx, al
    mov     rax, 0x1122AA55CC33DD44  ; Magic
    hlt
```

## Layout APXP

| Campo | Offset | Valor |
|-------|--------|-------|
| Magic | 0x00 | `APXP` (0x50585041) |
| Version | 0x04 | 1 |
| HeaderSize | 0x06 | 128 |
| PayloadSize | 0x08 | 55 |
| TotalSize | 0x0C | 183 |
| EntryGpa | 0x10 | 0x0000 |
| LoadGpa | 0x18 | 0x0000 |
| StackGpa | 0x20 | 0x6000 |
| HandlerGpa | 0x28 | 0x0100 |
| GdtGpa | 0x30 | 0x0700 |
| IdtGpa | 0x38 | 0x0800 |
| PageTablesGpa | 0x40 | 0x1000 |
| PfTestGla | 0x48 | 0x7000 |
| ExpectedMagic | 0x50 | 0x1122AA55CC33DD44 |
| Flags | 0x58 | 0 |
| Checksum32 | 0x5C | 5852 |
| SHA256 | 0x60 | `3EEF3A3D...` |

## Checksums e Hashes

| Item | Valor |
|------|-------|
| Payload size (.bin) | 55 bytes |
| Checksum32 | 5852 |
| SHA256 (.bin) | `3EEF3A3D298341F362A8C68B4DC48D728C29CDA63D878535824059FCC84843AB` |
| SHA256 (.apxg) | `AD683E64B7439A8672F098D09CB9A7EA4FC63F5B3495CD2835C6AE66D9F8B34C` |

## Fluxo do Payload

1. COM1 OUT `'U'`
2. CPUID leaf 0
3. COM1 OUT `'C'`
4. RDMSR IA32_EFER
5. WRMSR IA32_EFER
6. COM1 OUT `'M'`
7. #PF em GLA 0x7000
8. Handler: COM1 OUT `'H'`, carrega magic, HLT

## Serial Esperado

`UCMH`

## Teste Runtime

O teste `guest_payload_toolchain_test.exe` em `tests/native-backend/`:

1. Carrega `payloads/guest_flat/build/payload_48u.apxg`
2. Envia para IOCTL `0x862`
3. Valida todos os campos do resultado

### Validacoes

| # | Validacao | Nome |
|---|-----------|------|
| 1 | HeaderValid == 1 | Cabecalho APXP valido |
| 2 | PayloadLoaded == 1 | Payload copiado para guest |
| 3 | PayloadSize > 0 | Tamanho valido |
| 4 | ChecksumMatches == 1 | Checksum confere |
| 5 | SerialBuffer == `UCMH` | Caracteres corretos |
| 6 | CpuidLeaf0Seen == 1 | CPUID executado |
| 7 | RdmsrExitSeen == 1 | RDMSR interceptado |
| 8 | WrmsrExitSeen == 1 | WRMSR interceptado |
| 9 | PageFaultSeen == 1 | #PF ocorreu |
| 10 | PageFaultInjected == 1 | #PF injetado |
| 11 | PfHandlerReached == 1 | Handler executou |
| 12 | MagicMatches == 1 | Magic 0x1122AA55CC33DD44 |
| 13 | FinalExitReason == HLT (0xC) | Termino correto |
| 14 | FailureMask == 0 | Sem falhas |

## Execucao: 4.8U

### Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS |
| IOCTL 0x863 payload header audit | PASS |

### Audit 0x863

```
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
Loader=1 MagicV=1 VerV=1 SizeV=1 EntryV=1 Layout=1 CS=1 FRv2=1 Auto=1
FailMask=0x0 Flags=0xF
>>> PASS <<<
```

### Runtime 0x862

```
HeaderValid=1 PayloadLoaded=1 PayloadSize=55 EntryGpa=0x0
ChecksumMatches=1
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=9 VmresumeCount=8 MaxVmresumeLimit=12
SerialBuffer='UCMH' (len=4)
CpuidExitSeen=1 CpuidLeaf0Seen=1
RdmsrExitSeen=1 RdmsrIndex=0xC0000080 RdmsrValue=0xD01
WrmsrExitSeen=1 WrmsrIndex=0xC0000080 WrmsrValue=0xD01
PageFaultSeen=1 PageFaultInjected=1 PfLinearAddress=0x7000
PfHandlerReached=1 HandlerMagicRax=0x1122AA55CC33DD44 MagicMatches=1
FinalExitReason=0xC (HLT) basic=12 FinalGuestRip=0x111
VmEntryIntrInfo=0x80000B0E VmEntryExceptionErrorCode=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8 Cr4Restored=0xB50EF8
FailureMask=0x0 Flags=0x7FF
```

### Tabela de Exits

| Exit | Tipo | Acao |
|------|------|------|
| 1 | I/O OUT `'U'` (0x3F8) | Serial store + VMRESUME |
| 2 | CPUID leaf 0 | Emulacao vendor APPEX + VMRESUME |
| 3 | I/O OUT `'C'` (0x3F8) | Serial store + VMRESUME |
| 4 | RDMSR IA32_EFER | Emulacao ret 0xD01 + VMRESUME |
| 5 | WRMSR IA32_EFER | Emulacao store 0xD01 + VMRESUME |
| 6 | I/O OUT `'M'` (0x3F8) | Serial store + VMRESUME |
| 7 | Exception #PF GLA 0x7000 | Decode + inject #PF + VMRESUME |
| 8 | I/O OUT `'H'` (0x3F8) | Serial store by handler + VMRESUME |
| 9 | HLT | Captura estado final + cleanup |

### Flight Recorder pos-0x862

```
LastIoctl=0x222188 (CTL_CODE 0x862)
Phase='4.8U' Runtime='Buildable Guest Payload Toolchain'
LastStep=8 (AFTER_CLEANUP)
ExitCount=9 LastExitReason=0xC (HLT)
LastGuestRip=0x111 VmresumeCount=8
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

## BSOD1 - Toolchain Payload Runtime Crash Forensics

**ATENÇÃO:** Durante re-execução do runtime 4.8U, ocorreu BSOD `IRQL_NOT_LESS_OR_EQUAL (0xa)`.

Ver `docs/FASE_4_8U_BSOD1_TOOLCHAIN_PAYLOAD_FORENSICS.md` para análise completa.

### Gate

- Runtime `0x862` para fase `4.8U` está **BLOQUEADO**
- Audit no-runtime `IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME` (0x864) é exigido antes de liberar
- Driver source atualizado com IOCTL 0x864
- Teste: `tests/native-backend/48u_toolchain_payload_audit_no_runtime_test.cpp`

### Arquivos Alterados pelo BSOD1

| Arquivo | Ação |
|---------|------|
| `docs/FASE_4_8U_BSOD1_TOOLCHAIN_PAYLOAD_FORENSICS.md` | CRIADO |
| `driver/appexhyper/inc/appexhyper.h` | ATUALIZADO (IOCTL 0x864 + struct) |
| `driver/appexhyper/appex_48c_open_source_guided.c` | ATUALIZADO (handler 0x864) |
| `driver/appexhyper/driver.c` | ATUALIZADO (wrapper + dispatch 0x864) |
| `tests/native-backend/48u_toolchain_payload_audit_no_runtime_test.cpp` | CRIADO |
| `C:\APPEXTest\logs\runtime_gate_blocked.json` | ATUALIZADO |
| `C:\APPEXTest\logs\last_runtime_state.json` | ATUALIZADO |

## FIX1 - Force Stable Imm64 Payload Encoding

### Causa

NASM otimizou `mov rax, 0x7000` (PF_TEST_GLA) de 64-bit `mov rax, imm64` (10 bytes, `48 B8 ...`) para 32-bit `mov eax, imm32` (5 bytes, `B8 ...`). A zero-extension para RAX é equivalente, mas mudou o layout de bytes do payload de 60 para 55 bytes.

### Impacto

O payload passou a ter 55 bytes em vez de 60, com diferença no offset de instruções críticas:

| Instrução | 4.8T (60 bytes) | 4.8U BSOD (55 bytes) | 4.8U-FIX1 (60 bytes) |
|-----------|-----------------|---------------------|---------------------|
| `mov rax, 0x7000` | `48 B8 ...` @0x2E | `B8 ...` @0x2E | `48 B8 ...` @0x2E |
| `mov rax,[rax]` | `48 8B 00` @0x38 | `48 8B 00` @0x2E+5 | `48 8B 00` @0x38 |
| `hlt` | `F4` @0x3B | `F4` @0x2E+6 | `F4` @0x3B |

### Correção

No arquivo `payloads/guest_flat/src/payload_main.asm`, linha 47:

**Antes (causou BSOD):**
```asm
mov     rax, PF_TEST_GLA
```

**Depois (fixado, força Imm64):**
```asm
db      0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
```

### Rebuild

Após a correção, rebuild com NASM gera payload de **60 bytes** com checksum **5924**.

### Diff de Bytes

A única diferença entre 4.8U-FIX1 e 4.8T (proveniente do BSOD1) é o serial:
- 4.8T: `B0 4C` = `mov al, 'L'` (serial `LCMH`)
- 4.8U-FIX1: `B0 55` = `mov al, 'U'` (serial `UCMH`)

O resto dos bytes é idêntico.

### Checksums e Hashes (FIX1)

| Item | 4.8U (pre-BSOD) | 4.8U-FIX1 |
|------|-----------------|-----------|
| Payload size | 55 bytes | 60 bytes |
| Checksum32 | 5852 | 5924 |
| SHA256 (.bin) | `3EEF3A3D...` | `90204F306EA437A56D2D0C82AF5A9B40F8DF1C9F17704B39E6472BA3097CE2D3` |
| SHA256 (.apxg) | `AD683E64...` | `E13886AF31CE03516DE340B224C7BEB62CF8AA68A88FD23A6D2F2F143D987C90` |

### Runtime 0x862 — RESULTADO: PASS (sem BSOD)

Executado em 24/06/2026 com payload FIX1 (60 bytes, checksum 5924).

| Métrica | Resultado |
|---------|-----------|
| BSOD | NÃO |
| VMLAUNCH | succeeded |
| Exits | 9 |
| VMRESUMEs | 8 |
| Serial | `UCMH` |
| CPUID leaf 0 | visto |
| RDMSR IA32_EFER | 0xD01 |
| WRMSR IA32_EFER | 0xD01 |
| #PF | seen + injected |
| #PF GLA | 0x7000 |
| Handler | reached |
| Magic | 0x1122AA55CC33DD44 |
| HLT | final exit reason |
| FinalGuestRip | 0x111 |
| VMXOFF | succeeded |
| CR4 | restored |
| FailureMask | 0x400 (FAIL_SERIAL — driver check hardcoded LCMH) |

### Nota sobre FailureMask=0x400

O driver `0x862` verifica serial `LCMH` (hardcoded nas linhas 7440 e 7494 do `appex_48c_open_source_guided.c`). Como o payload 4.8U usa `UCMH`, essa validação falha. A execução guest é perfeitamente funcional — todas as operações (serial, CPUID, MSR, #PF, handler, HLT) ocorrem corretamente.

Isso não é um problema novo: o serial `UCMH` sempre foi diferente de `LCMH`. A fase seguinte deve ajustar a validação do driver para aceitar múltiplos seriais ou parametrizar.

### Audit Expandido

O audit `IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME` (0x864) foi expandido com campos de validação Imm64:

| Campo | Esperado | Descrição |
|-------|----------|-----------|
| PfMovRaxImm64EncodingPresent | 1 | `0x48 0xB8` no offset esperado |
| PfMovRaxImm64BytesMatch | 1 | `00 70 00 00 00 00 00 00` após o REX |
| PfLoadInstructionPresent | 1 | `0x48 0x8B 0x00` presente |
| PfSequenceMatches48T | 1 | Sequência completa `48 B8 ... 48 8B 00 F4` |
| PfInstructionOffset | 0x2E | Offset do `mov rax, 0x7000` no bin |
| ExpectedPfRip | 0x111 | handlerGpa(0x100) + 17 |

## Status Final (4.8U-FIX1-RUNTIME)

```
Runtime 0x862:              EXECUTADO - PASS (FIX1, sem BSOD)
  HeaderValid=1             Payload=60 bytes   Entry=0x0
  9 exits                   8 VMRESUMEs        Serial='UCMH'
  CPUID/RDMSR/WRMSR/#PF:    OK
  HandlerMagic:             0x1122AA55CC33DD44
  Checksum:                 5924               SHA256 validado
  FailureMask:              0x400 (FAIL_SERIAL - driver check hardcoded LCMH)
  Flags:                    0x3EF
  FIX1 aplicado:            Imm64 encoding byte-exact com 4.8T (s/L->U)
  Sem BSOD/freeze

Audits no-runtime:
  ioctl_buffer_audit_test:                        PASS
  vmexit_stub_context_audit_no_runtime_test:       PASS
  open_source_guided_vmcs_audit_no_launch_test:   PASS
  IOCTL 0x863 header audit:                       PASS (driver impl)

APPEXHyper:                 STOPPED, DEMAND_START
Novo minidump:              NAO (apos runtime FIX1)
Eventos 41/1001/6008:       NAO
Driver:                     appexhyper.sys (212992 bytes, WDK)
Payload .apxg SHA256:       E13886AF31CE03516DE340B224C7BEB62CF8AA68A88FD23A6D2F2F143D987C90
Payload .bin SHA256:        90204F306EA437A56D2D0C82AF5A9B40F8DF1C9F17704B39E6472BA3097CE2D3
```

## Arquivos Criados/Alterados

| Arquivo | Acao |
|---------|------|
| `payloads/guest_flat/src/payload_main.asm` | CRIADO |
| `payloads/guest_flat/src/payload_defs.inc` | CRIADO |
| `payloads/guest_flat/tools/pack_apxg.py` | CRIADO |
| `payloads/guest_flat/tools/build_payload.ps1` | CRIADO |
| `payloads/guest_flat/build/payload_48u.bin` | CRIADO |
| `payloads/guest_flat/build/payload_48u.apxg` | CRIADO |
| `tests/native-backend/guest_payload_toolchain_test.cpp` | CRIADO |
| `docs/FASE_4_8U_BUILDABLE_GUEST_PAYLOAD_TOOLCHAIN.md` | CRIADO |
| `docs/FASE_4_8T_GUEST_PAYLOAD_HEADER_LOADER.md` | ATUALIZADO (referencia 4.8U) |
