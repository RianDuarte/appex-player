# Fase 4.8P - Basic Exception Page Fault Decode

## Objetivo

Adicionar o primeiro handler de VMEXIT por exception, com foco em Page Fault guest controlado (`#PF`, vector 14). A fase gera uma falta em uma GLA nao presente nas guest page tables, captura o VMEXIT `exception/NMI`, decodifica `VM_EXIT_INTR_INFO`, error code, RIP e endereco de falta, e para em controlled stop.

Esta fase nao injeta a exception de volta e nao executa VMRESUME apos o #PF.

## IOCTL

```text
IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE = 0x855
```

## Guest Code

```asm
mov rax, 0x7000
mov rax, [rax]
hlt
```

Bytes:

```text
48 B8 00 70 00 00 00 00 00 00 48 8B 00 F4
```

O RIP esperado no VMEXIT e `0xA`, inicio da instrucao `mov rax, [rax]`.

## #PF vs EPT Violation

A GLA `0x7000` usa PT index 7. A fase deixa `GuestPt[7] = 0`, portanto a traducao guest deve falhar com page fault not-present antes de qualquer acesso final a memoria.

As paginas de page table do guest (`PML4`, `PDPT`, `PD`, `PT`) continuam mapeadas no EPT pela base 4.8C. Assim o page walk consegue ler as tabelas e o resultado esperado e `#PF`, nao EPT violation (`0x30`).

## Exception Bitmap

O builder open-source guided ja inclui exception bitmap com vector 14. A 4.8P reforca explicitamente:

```text
ExceptionBitmap |= (1 << 14)
```

## Decode de VM_EXIT_INTR_INFO

Campos validados:

```text
FirstExitReasonBasic = 0       ; exception/NMI
VM_EXIT_INTR_INFO bit 31 = 1   ; valid
vector = 14                    ; #PF
type = 3                       ; hardware exception
deliver error code = 1
VM_EXIT_INTR_ERROR_CODE = 0    ; not-present, read, supervisor
```

O endereco de falta e registrado em:

```text
ExitQualification / GuestLinearAddress = 0x7000
CR2 capturado apos VMEXIT = 0x7000, quando disponivel
```

Observacao: CR2 nao e campo de guest state no VMCS. Nesta fase o endereco de falta confiavel e `EXIT_QUALIFICATION`. O valor lido de CR2 apos VMEXIT pode refletir contexto host/stale; por isso `GuestCr2Captured` so fica 1 quando o valor observado bate com `0x7000`.

## Controlled Stop

O stub `Appex48pBasicExceptionPfDecodeStub`:

- salva todos os GPRs do guest em `g_48fGuestContext`;
- le `VM_EXIT_REASON`, `EXIT_QUALIFICATION`, `VM_EXIT_INTR_INFO`, `VM_EXIT_INTR_ERROR_CODE`, `IDT_VECTORING_INFO_FIELD`, `GUEST_RIP` e CR2;
- marca `ExpectedException=1` apenas para exception/NMI valida, vector 14, type 3;
- marca `ControlledStop=1`;
- executa `VMCLEAR`, `VMXOFF`, limpa CR4.VMXE, restaura CR8/RFLAGS host e volta ao trampoline;
- nao executa `VMRESUME`.

## FailureMask

```text
APPEX_48P_FAIL_VMLAUNCH
APPEX_48P_FAIL_FIRST_EXIT
APPEX_48P_FAIL_NOT_EXCEPTION
APPEX_48P_FAIL_INTR_INFO
APPEX_48P_FAIL_VECTOR
APPEX_48P_FAIL_TYPE
APPEX_48P_FAIL_ERROR_CODE
APPEX_48P_FAIL_RIP
APPEX_48P_FAIL_LINEAR_ADDRESS
APPEX_48P_FAIL_UNEXPECTED_EPT
APPEX_48P_FAIL_UNEXPECTED_HLT
APPEX_48P_FAIL_UNEXPECTED_RESUME
APPEX_48P_FAIL_VMXOFF
APPEX_48P_FAIL_CR4
APPEX_48P_FAIL_EXCEPTION
```

PASS requer:

```text
VMLAUNCH succeeded=1
ExitCount=1
VmresumeCount=0
FirstExitReasonBasic=0
IntrInfoValid=1
IntrInfoVector=14
IntrInfoType=3
VmExitIntrErrorCodeValid=1
PageFaultErrorCode=0
GuestRip=0xA
GuestLinearAddress=0x7000
GuestCr2Value=0x7000 se GuestCr2Captured=1
ExpectedException=1
ControlledStop=1
VmxoffSucceeded=1
Cr4Restored == Cr4Original
FailureMask=0
```

## Audits e Runtime

Ordem obrigatoria:

```text
1. ioctl_buffer_audit_test.exe
2. vmexit_stub_context_audit_no_runtime_test.exe
3. open_source_guided_vmcs_audit_no_launch_test.exe
4. basic_exception_pf_decode_test.exe   ; runtime 0x855 uma unica vez
```

O audit geral testa `0x855` somente com buffer pequeno/zero, garantindo falha no dispatcher antes de runtime.

## Build/Sign/Deploy

Arquivos envolvidos:

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/driver.c
driver/appexhyper/vmx_helpers.asm
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/basic_exception_pf_decode_test.cpp
docs/FASE_4_8P_BASIC_EXCEPTION_PF_DECODE.md
docs/FASE_4_8O_BASIC_COM1_UART_IN_OUT.md
```

Resultados de build, assinatura, hashes, logs de runtime e status final do servico devem ser registrados apos a execucao controlada.

## Resultado em 2026-06-24

Build:

```text
build_driver.bat: PASS
Output: driver/appexhyper/build/appexhyper.sys
Size unsigned: 183296 bytes
Warning conhecido: appex_48c_open_source_guided.c(3763) C4090, existente em fase anterior
```

Assinatura/deploy:

```text
Deploy: C:\APPEXTest\appexhyper.sys
Symbols: C:\APPEXTest\symbols\appexhyper.pdb
Map: C:\APPEXTest\symbols\appexhyper.map
signtool sign: PASS
signtool verify /pa /v: PASS
Unsigned SHA256:
59183BB1AEEB39E3903E64F3C04F403D5ACB4871258D0FC8FAE8EB52B7A5B5AC
Signed/deployed SHA256:
9980A081B614FB17B0CE0CF6FD58E4C2B3D55CB15D9CACB43E94F5F1D3A5A4FE
```

Audits pre-runtime:

```text
ioctl_buffer_audit_test.exe: PASS
  0x855 testado somente com buffer pequeno/zero: err=122, bytes=0
vmexit_stub_context_audit_no_runtime_test.exe: PASS
  Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0 FailureMask=0
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
  NoLaunch=1 Runtime=0 VMLAUNCH=0 VMRESUME=0 FailureMask=0
```

Runtime `0x855`:

```text
DeviceIoControl: TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=1
VmresumeCount=0
FirstExitReason=0x0
FirstExitReasonBasic=0
ExitQualification=0x7000
VmExitIntrInfo=0x80000B0E
IntrInfoValid=1
IntrInfoVector=14
IntrInfoType=3
IntrInfoDeliverErrorCode=1
VmExitIntrErrorCode=0x0
VmExitIntrErrorCodeValid=1
PageFaultErrorCode=0x0
IsPageFault=1
GuestRip=0xA
GuestLinearAddressExpected=0x7000
GuestLinearAddress=0x7000
GuestLinearAddressCaptured=1
GuestCr2Value=0x7FFB5AC72770
GuestCr2Captured=0
IdtVectoringInfo=0x0
IdtVectoringValid=0
ExpectedException=1
ControlledStop=1
VmxoffExecuted=1
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x0
Flags=0xEF
PASS
```

Nota de calibracao: a primeira execucao do runtime desta fase nao causou BSOD/freeze, mas mostrou que CR2 apos VMEXIT carregava valor host/stale (`0x7FFB5AC72770`) enquanto `EXIT_QUALIFICATION=0x7000` estava correto. A implementacao foi ajustada para tratar CR2 como opcional: o valor continua exposto em `GuestCr2Value`, mas `GuestCr2Captured=1` apenas quando ele bate com `0x7000`. A fonte confiavel do endereco de #PF nesta fase e `EXIT_QUALIFICATION`.

Status final:

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
BinaryPath: \??\C:\APPEXTest\appexhyper.sys
Minidump novo apos runtime 4.8P: nenhum observado
Loop infinito: nao houve
BSOD/freeze: nao houve
VMRESUME apos exception: 0
```

## Proxima fase: 4.8Q

A fase 4.8Q adiciona `IOCTL_APPEX_48Q_BASIC_PF_INJECTION = 0x856` e usa o decode validado aqui como entrada para reinjetar o `#PF` no guest via VM-entry interruption information.

Pontos herdados da 4.8P:

- `EXIT_QUALIFICATION=0x7000` e a fonte confiavel do endereco de falta;
- CR2 continua opcional e nao e lido pelo handler guest;
- o primeiro exit esperado continua sendo exception/NMI, vector 14, type 3, error code 0;
- a 4.8Q permite no maximo um `VMRESUME`, apenas depois de preparar a injeção.

Status em 2026-06-24: 4.8Q passou apos adicionar GDT guest local em `0x700`, IDT guest em `0x800`, handler #PF em `0x100`, limpar o bit 14 do exception bitmap antes da reinjeção e validar HLT final com `RAX=0x1122AA55CC33DD44`.
