# Fase 4.8F - CPUID Emulation Basic

## Status Antes da Forense

A fase 4.8F havia reportado PASS:

```text
IOCTL_APPEX_48F_CPUID_EMULATION_BASIC = 0x847
VMLAUNCH = PASS
CPUID exit = PASS
CPUID leaf 0 emulado
VMRESUME count = 1
HLT exit = PASS
FailureMask = 0
Signed SHA256 = ED74D7DF9F7DF4CA4341964FB379C0C930D1881D07777B2374D1A36A5002B7C8
```

## Bloqueio Pos-BSOD

Apos a fase 4.8F ocorreram dois BSODs:

```text
IRQL_NOT_LESS_OR_EQUAL
SYSTEM_THREAD_EXCEPTION_NOT_HANDLED / SysmonDrv.sys
```

Runtime 4.8F permanece bloqueado:

- Nao executar `cpuid_emulation_basic_test.exe`.
- Nao executar IOCTL runtime `0x847`.
- Nao executar runtimes 4.8D/4.8E/4.8G.
- Nao executar Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17.

## Correcao Pos-Forense

Ver detalhes em:

```text
docs/FASE_4_8F_BSOD2_SYSMONDRV_CONTEXT_FORENSICS.md
```

Resumo:

- Criado contexto explicito `APPEX_48F_VMEXIT_CONTEXT`.
- Stub 4.8F agora salva todos os GPRs guest no VMEXIT.
- Stub 4.8F restaura GPRs guest nao afetados por CPUID antes do VMRESUME.
- Stub 4.8F nao chama C.
- Novo audit no-runtime `0x849` passou.

## Build Atual Pos-Correcao

```text
Unsigned SHA256: 6FE930EE0B7CF3B9F1B3A5C3390DE921975CE0B4D90A5108EBBB5E3C023E81B4
Signed/deployed SHA256: 00F4A1051203716771F9E1B2CD209891B050C33E1AF144C279F225C47F4BC790
APPEXHyper final: STOPPED / DEMAND_START
```

Nenhum runtime 4.8F foi reexecutado durante a forense.
