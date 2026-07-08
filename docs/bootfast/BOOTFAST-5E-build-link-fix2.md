# BOOTFAST-5E-BUILD-LINK-FIX2

**Status**: PASS — Clean driver build achieved

## Problema Resolvido

O MSBuild/VS WDK toolset não executava o Link step para o driver de kernel.
`WindowsKernelModeDriver10.0` carregava as configurações de compilação mas
não acionava o Link target.

## Solução

Adicionado target `ManualLink` no `appexhyper.vcxproj` que executa `link.exe`
diretamente com todos os parâmetros corretos (ntoskrnl.lib, /driver, /subsystem:native).

## Correções Adicionais

| # | Problema | Correção |
|---|---|---|
| 1 | Link não executava (WDK toolset) | ManualLink target adicionado |
| 2 | 37 .c files faltando no projeto | Adicionados ao ClCompile |
| 3 | 30 .h files faltando no projeto | Adicionados ao ClInclude |
| 4 | 3 .asm files (vmx_helpers, appex_54_vmx_entry_stub, vmx_asm) | PreBuildAssemble expandido |
| 5 | SDK 10.0.26100.0 sem km\x64 libs | Libs copiadas de 10.0.28000.0 |
| 6 | OutDir/IntDir conflitantes | Explicitados no vcxproj |
| 7 | Objs iam para pasta aninhada | IntDir=$OutDir corrigido |

## Build Result

| Campo | Valor |
|---|---|
| Path | `driver/appexhyper/x64/Release/appexhyper.sys` |
| Size | 436,736 bytes |
| SHA256 | `A418E554762E3BF69E32284EAD76594C759AD955214FFD3EDEAA60391B31FC03` |
| Timestamp | 2026-07-08 02:29:39 |
| Errors | 0 |
| Warnings | ~170 (preexistentes) |
| Build identity | `BOOTFAST-5E-BUILD-ID-PROVENANCE1` presente |
| Machine | x64 (8664) |
| Subsystem | Native (1) |
