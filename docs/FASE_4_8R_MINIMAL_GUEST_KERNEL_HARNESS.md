# Fase 4.8R - Minimal Guest Kernel Harness With Serial And Exceptions

## Objetivo

Integrar os blocos validados das fases 4.8N/4.8O/4.8P/4.8Q em um guest minimo com fluxo de kernel pequeno:

1. `OUT 0x3F8, 'B'`
2. `CPUID` leaf 0
3. `RDMSR IA32_EFER`
4. `WRMSR IA32_EFER`
5. `OUT 0x3F8, 'P'`
6. page fault controlado em GLA `0x7000`
7. injecao do `#PF` para handler guest
8. handler faz `OUT 0x3F8, 'H'`
9. handler carrega `RAX=0x1122AA55CC33DD44`
10. HLT final

IOCTL novo:

```text
IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS = 0x857
```

## Status Pos-BSOD

Depois da fase `4.8R-BSOD1-AUTOFORENSICS`, o runtime `0x857` esta bloqueado por gate no driver. Chamadas ao IOCTL retornam bloqueio controlado com `APPEX_48R_FAIL_AUTOFORENSICS_BLOCKED`, sem executar `VMXON`, `VMLAUNCH` ou `VMRESUME`.

Para liberar nova execucao no futuro, primeiro deve passar:

```text
IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME = 0x858
IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY      = 0x859
```

Documento de forensics:

```text
docs/FASE_4_8R_BSOD1_AUTOFORENSICS.md
```

## Layout Guest

```text
main code GPA: 0x0000
#PF handler:   0x0100
GDT:           0x0700
IDT:           0x0800
PML4:          0x1000
PDPT:          0x2000
PD:            0x3000
PT:            0x4000
stack page:    0x5000
RSP:           0x6000
fault GLA:     0x7000 not-present
```

Main bytes:

```text
66 BA F8 03 B0 42 EE
31 C0 0F A2
B9 80 00 00 C0 0F 32
B9 80 00 00 C0 B8 01 0D 00 00 31 D2 0F 30
66 BA F8 03 B0 50 EE
48 B8 00 70 00 00 00 00 00 00
48 8B 00
F4
```

Handler bytes:

```text
66 BA F8 03 B0 48 EE
48 B8 44 DD 33 CC 55 AA 22 11
F4
```

## Implementacao

Arquivos principais:

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/driver.c
driver/appexhyper/vmx_helpers.asm
driver/appexhyper/appexhyper.vcxproj
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/minimal_guest_kernel_harness_test.cpp
```

Notas de seguranca:

```text
VMLAUNCH maximo: 1
VMRESUME limite rigido: 8
VMRESUME observado final: 7
Nao ha loop infinito.
Nao usa rota antiga 0x841.
Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 nao foram executados como runtime.
ioctl_buffer_audit_test.exe foi ajustado para rotas runtime/stage ficarem somente em tiny/zero.
```

RDMSR/WRMSR:

```text
Primary control bit 28 = USE_MSR_BITMAPS, nao "RDMSR exiting".
Para interceptar RDMSR/WRMSR sem MSR bitmap, 4.8R mantem USE_MSR_BITMAPS=0.
IA32_EFER e emulado como 0xD01.
WRMSR real no host nao e executado.
```

## Build / Sign / Deploy

Build final:

```text
driver/appexhyper/build_driver.bat: PASS
Warning remanescente: C4090 em appex_48c_open_source_guided.c:3821, qualificador volatile ja existente.
```

Hashes finais:

```text
Unsigned SHA256: 35B7876A4C17B23234C08C0E72A78238E5CB58A3D27C256FB8188E3FB36CA772
Signed SHA256:   DD22A892A71D968055E81F1DDC44B875D96EFF623CAB085DC5295ADC4BE13CBD
Deployed SHA256: DD22A892A71D968055E81F1DDC44B875D96EFF623CAB085DC5295ADC4BE13CBD
Authenticode:    signtool verify /pa /v PASS
Cert:            CN=APPEX Test Driver 2
Symbols:         C:\APPEXTest\symbols\appexhyper.pdb
Map:             C:\APPEXTest\symbols\appexhyper.map
```

## Audits Pre-Runtime

Todos passaram antes do runtime final:

```text
ioctl_buffer_audit_test.exe: PASS
  0x857 tiny/zero: controlled failure err=122, bytes=0
vmexit_stub_context_audit_no_runtime_test.exe: PASS
  Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0 FailureMask=0
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
  NoLaunch=1 Runtime=0 VMLAUNCH=0 VMRESUME=0 FailureMask=0
io_exit_caps_audit_no_runtime_test.exe: PASS
uart_in_out_stub_audit_no_runtime_test.exe: PASS
ept_map_on_demand_audit_no_runtime_test.exe: PASS
```

## Runtime 0x857 Final

```text
DeviceIoControl: TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=8
VmresumeCount=7
MaxVmresumeLimit=8
SerialBufferLength=3
Serial="BPH"
CpuidExitSeen=1
CpuidLeaf0Seen=1
RdmsrExitSeen=1
RdmsrIndex=0xC0000080
RdmsrValue=0xD01
WrmsrExitSeen=1
WrmsrIndex=0xC0000080
WrmsrValue=0xD01
PageFaultSeen=1
PageFaultInjected=1
PfLinearAddress=0x7000
VmExitIntrInfo=0x80000B0E
VmExitIntrErrorCode=0
VmEntryIntrInfo=0x80000B0E
VmEntryExceptionErrorCode=0
PfHandlerReached=1
HandlerMagicRax=0x1122AA55CC33DD44
ExpectedMagicRax=0x1122AA55CC33DD44
MagicMatches=1
FinalExitReason=0xC
FinalGuestRip=0x111
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Restored=Cr4Original
FailureMask=0
Flags=0xFF
PASS
```

Exit table final:

```text
#1 reason=0x1E basic=0x1E rip=0x006 len=1 qual=0x3F80000  OUT 'B'
#2 reason=0x0A basic=0x0A rip=0x009 len=2 qual=0x0       CPUID leaf 0
#3 reason=0x1F basic=0x1F rip=0x010 len=2 qual=0x0       RDMSR IA32_EFER
#4 reason=0x20 basic=0x20 rip=0x01E len=2 qual=0x0       WRMSR IA32_EFER
#5 reason=0x1E basic=0x1E rip=0x026 len=1 qual=0x3F80000  OUT 'P'
#6 reason=0x00 basic=0x00 rip=0x031 len=3 qual=0x7000     #PF GLA 0x7000
#7 reason=0x1E basic=0x1E rip=0x106 len=1 qual=0x3F80000  handler OUT 'H'
#8 reason=0x0C basic=0x0C rip=0x111 len=1 qual=0x0        final HLT
```

## Calibracao

Houve duas falhas controladas sem BSOD/freeze durante a construcao:

```text
Tentativa 1: RDMSR/WRMSR nao sairam porque bit 28 foi tratado incorretamente como RDMSR exiting.
Causa: bit 28 e USE_MSR_BITMAPS. Com bitmap zerado, MSRs passavam.
Fix: manter USE_MSR_BITMAPS=0.

Tentativa 2: RDMSR saiu, mas compare de 0xC0000080 falhou por imediato sign-extendido no MASM.
Fix: comparar contra registrador carregado com 0xC0000080.
```

## Status Final

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
BinaryPath: \??\C:\APPEXTest\appexhyper.sys
BSOD/freeze: nao houve
Commit automatico: nao feito
```
