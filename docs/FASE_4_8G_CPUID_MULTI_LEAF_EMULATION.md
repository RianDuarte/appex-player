# Fase 4.8G - CPUID Multi-Leaf With Controlled Guest GPR Init

## Objetivo

Expandir a emulacao CPUID validada na 4.8F para duas folhas CPUID, corrigindo o problema observado na 4.8F-RERUN1: o primeiro CPUID recebeu `EAX=0xB000000B` e `ECX=0x40BEFE000`, indicando GPR inicial do guest nao controlado.

## Guest Code

Novo guest code:

```asm
mov eax, 0
xor ecx, ecx
cpuid
mov eax, 1
xor ecx, ecx
cpuid
hlt
```

Bytes:

```text
B8 00 00 00 00 31 C9 0F A2 B8 01 00 00 00 31 C9 0F A2 F4
```

## IOCTL

```text
IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION = 0x848
```

Regras aplicadas:

```text
Max VMLAUNCH = 1
Max VMRESUME = 2
Sem loop infinito
Sem Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17
Sem rota antiga 0x841
```

## Implementacao

Arquivos alterados:

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/driver.c
driver/appexhyper/vmx_helpers.asm
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/cpuid_multi_leaf_emulation_test.cpp
docs/FASE_4_8F_CPUID_EMULATION_BASIC.md
docs/FASE_4_8G_CPUID_MULTI_LEAF_EMULATION.md
```

O stub `Appex48gCpuidMultiLeafStub`:

- salva todos os GPRs guest imediatamente em `g_48fGuestContext`;
- captura `VM_EXIT_REASON`, `VM_EXIT_INSTRUCTION_LEN` e `GUEST_RIP`;
- chama `Appex48gCpuidHandler` com shadow space e sem DbgPrint;
- grava saidas CPUID em `RAX/RBX/RCX/RDX`;
- avanca `GUEST_RIP` por `VM_EXIT_INSTRUCTION_LEN`;
- valida readback de `GUEST_RIP`;
- executa `VMRESUME` no maximo duas vezes;
- para em HLT;
- executa cleanup seguro com `VMCLEAR`, `VMXOFF`, CR4 restore, CR8 restore, RFLAGS restore e `cld`.

Leaf 0:

```text
EAX = 0x1
EBX = 0x45505041
ECX = 0x21565245
EDX = 0x50594858
Vendor = APPEXHYPERV!
```

Leaf 1:

```text
EAX = 0x000306A9
EBX = 0
ECX = 0
EDX = 0
```

## Build / Sign / Deploy

```text
Driver build: OK
Tests build: OK
Unsigned SHA256: 7818D3FC305B6F9EC26E4F134E8638E6DC240D5C1C7396891DE8DFB07F2CA489
Signed/deployed SHA256: D560596DD1BD3D9656A06146DB783F2F2CCA1F7F61BAFEE890564979B20958AC
Certificate: CN=APPEX Test Driver 2
Signature verify: OK
PDB/MAP copied to C:\APPEXTest\symbols\
```

## Audits

Sequencia pre-runtime:

```text
ioctl_buffer_audit_test.exe: PASS
vmexit_stub_context_audit_no_runtime_test.exe: PASS
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
```

`ioctl_buffer_audit_test.exe` validou `0x848` somente com buffer pequeno/zero:

```text
48G_CPUID_MULTI_SMALL_ONLY outLen=1 -> controlled failure, err=122
48G_CPUID_MULTI_SMALL_ONLY outLen=0 -> controlled failure, err=122
```

Audit 0x849:

```text
Runtime=0
VMXON=0
VMLAUNCH=0
VMRESUME=0
FailureMask=0x0
```

Audit 0x843:

```text
OpenSourceGuidedValidationPass=1
FailureMask=0x0
VMLAUNCH=0
VMRESUME=0
```

## Runtime

Executado uma unica vez:

```text
C:\APPEXTest\cpuid_multi_leaf_emulation_test.exe
Using IOCTL: 0x848 / IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION
```

Resultado:

```text
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=3
CpuidExitCount=2
VmresumeCount=2
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffExecuted=1
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x0
Flags=0x1F
```

Tabela de exits:

| Exit | Reason | RIP | Len | Target | Readback | Match | CPUID input | CPUID output |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | CPUID `0xA` | `0x7` | `2` | `0x9` | `0x9` | `1` | `EAX=0, ECX=0` | `EAX=1, EBX=0x45505041, ECX=0x21565245, EDX=0x50594858` |
| 1 | CPUID `0xA` | `0x10` | `2` | `0x12` | `0x12` | `1` | `EAX=1, ECX=0` | `EAX=0x306A9, EBX=0, ECX=0, EDX=0` |
| 2 | HLT `0xC` | `0x12` | `1` | N/A | N/A | N/A | N/A | N/A |

Final:

```text
FinalExitReason = 0xC
FinalGuestRip = 0x12
VMRESUME count = 2
```

## Pos-Runtime

```text
Novo BSOD/freeze: nao observado
Novo minidump: nao observado
EventID 41/1001/6008 nas ultimas 6 horas: nenhum
APPEXHyper final: STOPPED
StartType: DEMAND_START
```

Logs:

```text
C:\APPEXTest\logs\48g_sequence_20260623_203158.log
C:\APPEXTest\logs\48g_cpuid_multi_leaf_runtime_20260623_203158.log
C:\APPEXTest\logs\48g_ioctl_buffer_audit_20260623_203158.log
C:\APPEXTest\logs\48g_vmexit_context_audit_0x849_20260623_203158.log
C:\APPEXTest\logs\48g_48c_audit_0x843_20260623_203158.log
C:\APPEXTest\logs\48g_post_events_20260623_203158.txt
C:\APPEXTest\logs\48g_post_events_recent_20260623_203158.txt
```

## Status

4.8G PASS.

Confirmado: houve no maximo 2 `VMRESUME`.

## Continuidade - 4.8H

A fase 4.8H foi criada para introduzir emulacao basica de `RDMSR`.

Guest code:

```text
B9 80 00 00 C0 0F 32 F4
mov ecx, 0xC0000080
rdmsr
hlt
```

Resultado da primeira execucao 4.8H:

```text
IOCTL 0x84A executado uma unica vez
Novo BSOD/freeze: nao observado
FirstExitReason = RDMSR 0x1F
MSR index capturado = 0xC0000080
FailureMask = 0x6E2
Status: CONTROLLED FAIL
```

Causa corrigida apos a execucao:

```text
cmp rax, 0C0000080h
```

foi substituido por:

```asm
mov r10, 0C0000080h
cmp rax, r10
```

Driver corrigido implantado, mas o runtime corrigido ainda nao foi reexecutado.

Detalhes:

```text
docs/FASE_4_8H_BASIC_RDMSR_EMULATION.md
```
