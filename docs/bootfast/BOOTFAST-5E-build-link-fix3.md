# BOOTFAST-5E-BUILD-LINK-FIX3

**Status**: PASS — Build reproduzível sem cópia manual de libs WDK

## Problema Resolvido

O BUILD-LINK-FIX2 usava libs km\x64 copiadas manualmente de SDK/WDK
10.0.28000.0 para 10.0.26100.0. Isso não é reproduzível.

## Solução Final

1. **build_driver.bat** atualizado para usar `WDK_VER=10.0.28000.0`
   (versão nativa do WDK instalado com libs km\x64 completas).
2. **Nenhuma lib copiada manualmente** — tudo usa paths nativos.
3. Script adiciona `appex_build_identity.c`, `vmx_asm.asm` e libs
   `wmilib.lib` que estavam faltando.

## Correções no build_driver.bat

| Item | Antes | Depois |
|---|---|---|
| WDK path | Hardcoded 10.0.28000.0 | Parametrizado via WDK_VER |
| ASM files | 2 (vmx_helpers, appex_54_vmx_entry_stub) | 3 (+ vmx_asm) |
| .c compilados | Sem appex_build_identity.c | Adicionado |
| Libs link | ntoskrnl.lib, hal.lib | + wmilib.lib |
| .obj link | Sem vmx_asm.obj, appex_build_identity.obj | Adicionados |

## Build Result

| Campo | Valor |
|---|---|
| Script | `driver/appexhyper/build_driver.bat` |
| Output | `driver/appexhyper/build/appexhyper.sys` |
| Size | 517,632 bytes |
| SHA256 | `5D2893BE087A085657DCCD1D2A496039798D9D0D28641202F7A4CDF03046786F` |
| Timestamp | 2026-07-08 02:36:24 |
| Errors | 0 |
| Warnings | 1 (LNK4042: duplicate obj, preexistente) |
| Build identity | `BOOTFAST-5E-BUILD-ID-PROVENANCE1` presente |
| WDK version | 10.0.28000.0 (nativa, sem cópia manual) |
