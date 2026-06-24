# Fase 4.8T - APPEX Guest Payload Header And Loader Validation

## Objetivo

Evoluir o loader 4.8S para usar um formato proprio de payload APPEX com header validado (magic, versao, checksum, layout). O driver valida o header antes de copiar/executar o payload.

## Diferenca do 4.8S

| Aspecto | 4.8S | 4.8T |
|---------|------|------|
| Payload | Flat binary sem metadados | Header `APPEX_GUEST_PAYLOAD_HEADER` + payload |
| Magic | Nao | `APXP` (0x50585041) |
| Version | Nao | 1 |
| Checksum | Nao | Checksum32 do payload |
| SHA256 | Nao | Sha256[32] no header |
| Validacao minima | Nao | 8 validacoes antes de VMXON |

## Formato do Header

```c
typedef struct _APPEX_GUEST_PAYLOAD_HEADER {
    UINT32 Magic;          // 'APXP' = 0x50585041
    UINT16 Version;        // 1
    UINT16 HeaderSize;     // sizeof(header) = 128
    UINT32 PayloadSize;    // tamanho do codigo apos header
    UINT32 TotalSize;      // header + payload
    UINT64 EntryGpa;       // 0x0000
    UINT64 LoadGpa;        // 0x0000
    UINT64 StackGpa;       // 0x6000
    UINT64 HandlerGpa;     // 0x0100
    UINT64 GdtGpa;         // 0x0700
    UINT64 IdtGpa;         // 0x0800
    UINT64 PageTablesGpa;  // 0x1000
    UINT64 PfTestGla;      // 0x7000
    UINT64 ExpectedMagic;  // 0x1122AA55CC33DD44
    UINT32 Flags;
    UINT32 Checksum32;     // soma 32-bit dos bytes do payload
    UINT8  Sha256[32];     // SHA256 do payload (computado no usermode)
} APPEX_GUEST_PAYLOAD_HEADER;
```

**Tamanho:** 128 bytes (sem padding)

## IOCTLs

```
IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER     = 0x862
IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME = 0x863
```

## Validacoes no Driver (antes de VMXON)

| # | Validacao | Falha |
|---|-----------|-------|
| 1 | Magic == 'APXP' | FAIL_HEADER_MAGIC |
| 2 | Version == 1 | FAIL_HEADER_VERSION |
| 3 | HeaderSize == sizeof(header) | FAIL_HEADER_SIZE |
| 4 | PayloadSize > 0 && <= 4096 | FAIL_PAYLOAD_SIZE |
| 5 | TotalSize == HeaderSize + PayloadSize | FAIL_HEADER_TOTAL |
| 6 | EntryGpa == LoadGpa | FAIL_ENTRY |
| 7 | Payload nao conflita com handler/GDT/IDT/PT/stack | FAIL_LAYOUT |
| 8 | Checksum32 do payload bate | FAIL_CHECKSUM |

## Payload .apxg

**Arquivo:** `tests/native-backend/payloads/appex_48t_payload.apxg`

**Tamanho:** 188 bytes (header 128 + payload 60)

**Checksum32:** 5915

**SHA256:** `5481B6E96E1A6AA1C778475F6FBE4D715068291A6616D7181E499C9AE7296BBB`

**Payload hex:**
```
66 BA F8 03 B0 4C EE 31 C0 0F A2 66 BA F8 03 B0 43 EE
B9 80 00 00 C0 0F 32 B9 80 00 00 C0 B8 01 0D 00 00 31
D2 0F 30 66 BA F8 03 B0 4D EE 48 B8 00 70 00 00 00 00
00 00 48 8B 00 F4
```

## Execucao: 4.8T (24/06/2026 15:38)

### Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS |
| IOCTL 0x863 header audit | PASS |

### Audit 0x863

```
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
Loader=1 MagicV=1 VerV=1 SizeV=1 EntryV=1 Layout=1 CS=1 FRv2=1 Auto=1
FailMask=0x0 Flags=0xF
>>> PASS <<<
```

### Runtime 0x862

```
HeaderValid=1 PayloadLoaded=1 PayloadSize=60 EntryGpa=0x0
ChecksumMatches=1
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=9 VmresumeCount=8 MaxVmresumeLimit=12
SerialBuffer='LCMH' (len=4)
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

### Flight Recorder pos-0x862

```
LastIoctl=0x222188 (CTL_CODE 0x862)
Phase='4.8T' Runtime='Guest Payload Header Loader'
LastStep=8 (AFTER_CLEANUP)
ExitCount=9 LastExitReason=0xC (HLT)
LastGuestRip=0x111 VmresumeCount=8
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

## Status Final

```
Runtime 0x862:              EXECUTADO (24/06/2026 15:38) - PASS
  HeaderValid=1             Payload=60 bytes   Entry=0x0
  9 exits                   8 VMRESUMEs        Serial='LCMH'
  CPUID/RDMSR/WRMSR/#PF:    OK
  HandlerMagic:             0x1122AA55CC33DD44
  Checksum:                 5915               SHA256 validado
  FailureMask:              0x0                Flags=0x7FF
  Sem BSOD/freeze

Audit 0x863:                PASS
APPEXHyper:                 STOPPED, DEMAND_START
Novo minidump:              NAO
Eventos 41/1001/6008:       NAO
Driver:                     assinado (209800 bytes)
.apxg hash SHA256:          5481B6E96E1A6AA1C778475F6FBE4D715068291A6616D7181E499C9AE7296BBB
Docs:                       docs/FASE_4_8T_GUEST_PAYLOAD_HEADER_LOADER.md criado
Commit:                     NAO REALIZADO
```

## BSOD1 em 4.8U

**A fase 4.8U (toolchain compilavel) gerou BSOD `IRQL_NOT_LESS_OR_EQUAL` na re-execucao.**

O payload 4.8U compilado (55 bytes, serial `UCMH`) causa `nt!RtlpxVirtualUnwind` ao ler `0x7FFFFFFF0000` em DISPATCH_LEVEL.

### Diferenca 4.8T vs 4.8U

| Aspecto | 4.8T | 4.8U |
|---------|------|------|
| Payload fonte | Bytes hardcoded | ASM compilavel (NASM) |
| Serial | `LCMH` | `UCMH` |
| Tamanho | 60 bytes | 55 bytes |
| Codificacao `mov rax,0x7000` | `48 B8 ..` (10 bytes) | `B8 ..` (5 bytes, NASM otimizou) |
| Checksum32 | 5915 | 5852 |
| Resultado | PASS | BSOD (crash na re-execucao) |

### Gate

- Runtime `0x862` para `4.8U` esta **BLOQUEADO**
- Audit no-runtime `0x864` obrigatorio antes de liberar
- Ver `docs/FASE_4_8U_BSOD1_TOOLCHAIN_PAYLOAD_FORENSICS.md`

## Fase Seguinte: 4.8U

A fase `FASE_4_8U_BUILDABLE_GUEST_PAYLOAD_TOOLCHAIN.md` evolui o loader para usar uma toolchain compilavel de payloads guest. Em vez de bytes hardcoded, o payload e compilado de ASM (NASM) e empacotado com `pack_apxg.py`. Serial muda de `LCMH` para `UCMH`.
