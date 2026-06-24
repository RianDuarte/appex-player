# Fase 4.8S - External Flat Guest Payload Loader

## Objetivo

Implementar um loader de payload guest externo/flat binary, permitindo que o driver receba um payload pelo IOCTL em vez de ter o guest code hardcoded dentro do driver.

## Motivacao

Nas fases anteriores (4.8R, PART1/PART2/PART3, FIX1), o guest code era embutido fixo no driver como array de bytes. Isso impedia:
- Testar diferentes payloads sem recompilar o driver
- Carregar payloads gerados por ferramentas externas
- Evoluir para um modelo onde o guest code vem de userspace

## Diferenca do 4.8R

| Aspecto | 4.8R/FIX1 | 4.8S |
|---------|-----------|------|
| Guest code | Hardcoded no driver | Carregado via IOCTL do userspace |
| Payload | Array fixo `mainCode[]` | Arquivo `.bin` externo |
| Flexibilidade | Recompile para mudar | Trocar arquivo/teste |
| Tamanho max | ~60 bytes | 4096 bytes |

## IOCTLs Novos

```
IOCTL_APPEX_48S_EXTERNAL_FLAT_GUEST_PAYLOAD     = 0x860
IOCTL_APPEX_48S_PAYLOAD_LOADER_AUDIT_NO_RUNTIME = 0x861
```

## Layout de Memoria Guest

| Regiao | GPA | Dono |
|--------|-----|------|
| Payload | 0x0000 | Guest code (externo) |
| Handler #PF | 0x0100 | Driver insere handler |
| GDT | 0x0700 | Driver configura |
| IDT | 0x0800 | Driver configura |
| Page tables | 0x1000 | Driver configura |
| Stack | 0x6000 | Guest stack |
| #PF GLA | 0x7000 | Not-present (unmapped na EPT) |

## Payload Inicial

**Arquivo:** `tests/native-backend/payloads/appex_48s_payload.bin`

**Tamanho:** 60 bytes

**Hex:**
```
66 BA F8 03 B0 4C EE 31 C0 0F A2 66 BA F8 03 B0 43 EE
B9 80 00 00 C0 0F 32 B9 80 00 00 C0 B8 01 0D 00 00 31
D2 0F 30 66 BA F8 03 B0 4D EE 48 B8 00 70 00 00 00 00
00 00 48 8B 00 F4
```

**Fluxo:**
1. OUT 'L' (0x4C)
2. CPUID leaf 0
3. OUT 'C' (0x43)
4. RDMSR IA32_EFER
5. WRMSR IA32_EFER (0xD01)
6. OUT 'M' (0x4D)
7. Load GPA 0x7000 → #PF via EPT
8. Handler: OUT 'H' (0x48), load magic RAX
9. HLT

**Handler code inserido pelo driver em 0x100:**
```
66 BA F8 03 B0 48 EE  48 B8 44 DD 33 CC 55 AA 22 11  F4
```

## Input Struct (usermode → driver)

```
APPEX_48S_EXTERNAL_PAYLOAD_INPUT (4136 bytes):
  Size:         UINT32 = 4136
  Version:      UINT32 = 1
  PayloadSize:  UINT64 = 60
  EntryGpa:     UINT64 = 0
  StackGpa:     UINT64 = 0x6000
  Flags:        UINT64 = 0
  PayloadBytes: UCHAR[4096] (payload preenchido, resto zero)
```

## Validações do Driver

### Bounds Check
- PayloadSize > 0 e ≤ APPEX_48S_MAX_PAYLOAD_SIZE (4096)
- Payload copiado para buffer temporario de 256 bytes (limite interno seguro)

### Layout Conflict Check
- Payload não pode sobrepor:
  - Handler GPA (0x100)
  - GDT (0x700)
  - IDT (0x800)
  - Page tables (0x1000)
  - Stack GPA (0x6000)

## Execucao: 4.8S (24/06/2026 15:25)

### Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS |
| IOCTL 0x861 loader audit | PASS |

### Audit 0x861

```
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
LoaderAvail=1 MaxSizeConfig=1 BoundsCheck=1 LayoutCheck=1
FRv2=1 Autopilot=1 Gate=1
FailMask=0x0 Flags=0x1F
>>> PASS <<<
```

### Runtime 0x860

```
PayloadLoaded=1 PayloadSize=60 EntryGpa=0x0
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
VmInstructionErrorAfterLaunch=0 VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8 Cr4Restored=0xB50EF8
FailureMask=0x0 Flags=0x1FF
```

### Flight Recorder pos-0x860

```
LastIoctl=0x222180 (CTL_CODE 0x860)
Phase='4.8S' Runtime='External Flat Guest Payload'
LastStep=8 (AFTER_CLEANUP)
ExitCount=9 LastExitReason=0xC (HLT)
LastGuestRip=0x111 VmresumeCount=8
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

### Tabela dos Exits

| Exit | Tipo | Acao |
|------|------|------|
| 1 | I/O OUT 'L' (0x3F8) | Serial store + VMRESUME |
| 2 | CPUID leaf 0 | Emulacao vendor APPEX + VMRESUME |
| 3 | I/O OUT 'C' (0x3F8) | Serial store + VMRESUME |
| 4 | RDMSR IA32_EFER | Emulacao ret 0xD01 + VMRESUME |
| 5 | WRMSR IA32_EFER | Emulacao store 0xD01 + VMRESUME |
| 6 | I/O OUT 'M' (0x3F8) | Serial store + VMRESUME |
| 7 | Exception #PF GLA 0x7000 | Decode + inject #PF + VMRESUME |
| 8 | I/O OUT 'H' (0x3F8) | Serial store by handler + VMRESUME |
| 9 | HLT | Captura estado final + cleanup |

## Status Final

```
Runtime 0x860:              EXECUTADO (24/06/2026 15:26) - PASS
  Payload=60 bytes          Entry=0x0        9 exits     8 VMRESUMEs
  Serial='LCMH'             CPUID leaf 0:    Visto
  RDMSR IA32_EFER:          Visto (0xD01)    WRMSR IA32_EFER: Visto (0xD01)
  #PF GLA 0x7000:           Visto e injetado
  Handler magic:            0x1122AA55CC33DD44
  HLT final:                Sim (RIP=0x111)
  Vmxoff:                   Sucesso
  CR4:                      Restaurado (0xB50EF8)
  FailureMask:              0x0
  Flags:                    0x1FF (all 9 flags)

Audit 0x861:                PASS
APPEXHyper:                 STOPPED, DEMAND_START
Novo minidump:              NAO
Eventos 41/1001/6008:       NAO
Commit:                     NAO REALIZADO
```

## Fase Seguinte: 4.8T

A fase `FASE_4_8T_GUEST_PAYLOAD_HEADER_LOADER.md` evolui o loader para usar um formato proprio de payload com header validado (magic `APXP`, checksum32, SHA256, layout validation). O runtime 4.8T foi executado com sucesso (HeaderValid=1, Serial=`LCMH`, FailureMask=0x0).
