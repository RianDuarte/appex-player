# Fase 4.5G - Stage0 CPUID smoke test

Data: 2026-06-22

## Incidente

O Stage0 anterior usava guest code `PAUSE` (`F3 90`) e congelou o PC. Nao houve retorno do IOCTL e foi necessario reboot forcado.

Nao foi observado minidump apos o freeze. A ausencia de minidump e consistente com hard freeze em VMX non-root/root, sem bug check normal do Windows.

## Hipotese raiz

O dump anterior mostrou:

```text
CpuBased = 0x04006172
```

Esse valor nao contem `PAUSE exiting`, que e bit 30 / `0x40000000`.

Fluxo provavel:

1. `VMLAUNCH` entrou no guest.
2. O guest executou `PAUSE`.
3. `PAUSE exiting` nao estava ligado.
4. `PAUSE` nao gerou VMEXIT.
5. A CPU ficou em VMX non-root e o host nunca retomou.

## Decisao tecnica

O primeiro exit do Stage0 foi trocado de `PAUSE` para `CPUID`.

Novo guest code:

```text
0F A2
```

O Stage0 agora se chama **Stage0 CPUID smoke test**.

Nesta fase, o Stage0 nao le nem valida `VM_EXIT_REASON`. A validacao de `ExitReason` fica para o Stage1, com um VMREAD minimo.

## Criterio de PASS do Stage0

O Stage0 CPUID smoke test passa somente se:

- o sistema nao congela;
- o IOCTL retorna;
- `g_SafeStageMarker == 0xE1000001`;
- `g_SafeStageVmxoffStatus == 0`;
- `AppexVmlaunchSafeEnterAsm` retorna `0`;
- o servico para normalmente.

Nao existe mais expectativa de `SafeExitReason == 0x28` nesta fase.

## Validacao defensiva

Foi adicionada a constante:

```c
#define CPU_BASED_PAUSE_EXITING 0x40000000ULL
```

Antes de qualquer `VMLAUNCH`, o driver verifica se o guest code ainda e `PAUSE` (`F3 90`). Se for, exige:

```c
CpuBased & 0x40000000 != 0
```

Se o bit nao estiver ligado, o driver aborta antes do `VMLAUNCH` e loga:

```text
PAUSE guest requires PAUSE exiting bit 30
```

O bit 30 nao foi ligado para o Stage0 CPUID.

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/driver.c` | Guest code Stage0 trocado para `CPUID` (`0F A2`), logs renomeados para `STAGE0_CPUID`, constante `CPU_BASED_PAUSE_EXITING`, validacao defensiva contra PAUSE sem bit 30. |
| `driver/appexhyper/inc/appexhyper.h` | Comentarios atualizados para Stage0 CPUID smoke test. |
| `tests/native-backend/vmx_stage0_test.cpp` | Nome e criterio de PASS atualizados; sem expectativa de ExitReason; build limpo sem C4533. |
| `tests/native-backend/appexhyper_test.cpp` | Removida expectativa antiga `SafeExitReason == PAUSE (0x28)` e comentario incorreto sobre bit 6. |
| `docs/FASE_4_5G_FREEZE_DIAG_STAGE0.md` | Documento atualizado para registrar a troca PAUSE -> CPUID e o status final desta fase. |

## Build, assinatura e deploy

Driver build:

```text
ml64.exe vmx_helpers.asm
cl.exe /W4 driver.c
cl.exe /W4 cpuid.c
link.exe appexhyper.sys
Resultado: OK, 0 errors, 0 warnings
```

Stage0 user-mode test build:

```text
cl.exe /W4 /O2 tests\native-backend\vmx_stage0_test.cpp
Resultado: OK, 0 errors, 0 warnings
```

Assinatura:

```text
Status: Valid
StatusMessage: Assinatura verificada.
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa: OK
Number of warnings: 0
Number of errors: 0
Timestamp: ausente
```

Deploy:

```text
C:\APPEXTest\appexhyper.sys
Tamanho: 58760 bytes
```

SHA256 final implantado:

```text
158D8EBAF97E586162E56925C111DD9493608510CA4496B12A59BED6177F0B10
```

## Servico

Consulta passiva apos deploy:

```text
SERVICE_NAME: APPEXHyper
STATE: STOPPED
START_TYPE: DEMAND_START
BINARY_PATH_NAME: \??\C:\APPEXTest\appexhyper.sys
```

## Runtime

Confirmacao desta fase:

- Nenhum `sc start APPEXHyper`.
- Nenhum APPEXHyper iniciado.
- Nenhum Stage0 runtime executado.
- Nenhum SAFE antigo executado.
- Nenhum Test 17 antigo executado.
- Nenhum Stage1 criado.
- Nenhum VMREAD adicionado ao Stage0.

## Runtime FREEZE - Stage0 CPUID

Atualizacao em 2026-06-22: o Stage0 CPUID foi autorizado e executado uma unica vez. O sistema congelou novamente.

Conclusao da fase:

- Nao rodar Stage0 novamente sem nova analise.
- O guest code autorizado era `CPUID` (`0F A2`).
- A nova hipotese principal e HOST STATE invalido no VMEXIT, com foco inicial em `HOST_GS_BASE`, `HOST_TR_BASE`, `HOST_RSP` e `HOST_RIP`.
- A investigacao continua na Fase 4.5H com `HOST_STATE_AUDIT_NO_LAUNCH`.

## Proximo passo

Nao criar Stage1 ainda. Primeiro executar a auditoria 4.5H sem `VMLAUNCH` e sem entrada no guest.
