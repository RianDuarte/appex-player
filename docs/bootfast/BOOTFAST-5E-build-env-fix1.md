# BOOTFAST-5E-BUILD-ENV-FIX1

**Status**: BLOCKED — Linker não executa (WDK integration issue)

## Diagnóstico

### Causa Raiz
O MSBuild CLI não executa o Link step para o driver appexhyper.sys.
A compilação (.c → .obj) funciona, mas o Link não é acionado.

### Problemas Identificados e Corrigidos

| # | Problema | Status |
|---|---|---|
| 1 | SDK 10.0.26100.0 não tem libs km\x64 | **FIX**: libs copiadas de 10.0.28000.0 |
| 2 | 37 arquivos .c faltando no vcxproj | **FIX**: adicionados ao ClCompile |
| 3 | Headers faltando no vcxproj | **FIX**: adicionados ao ClInclude |
| 4 | Link não executa (WDK toolset incompleto) | **PENDENTE** |
| 5 | WindowsTargetPlatformVersion mismatch | Diagnosticado |

### Diagnóstico do Link

O PlatformToolset `WindowsKernelModeDriver10.0` existe em:
`C:\Program Files\MSVC\v180\Platforms\x64\PlatformToolsets\WindowsKernelModeDriver10.0\`

Mas o WDK build system `10.0.28000.0` não se integra corretamente com
o SDK target `10.0.26100.0`. O MSBuild não aciona o Link target.

### Solução Recomendada

1. Abrir `appexhyper.vcxproj` no Visual Studio IDE.
2. Clicar com direito no projeto → Properties.
3. Mudar `WindowsTargetPlatformVersion` para `10.0.22621.0` 
   (SDK estável com WDK compatível) OU reinstalar WDK para 10.0.26100.0.
4. Build → Rebuild Solution.
5. O .sys será gerado em `appexhyper\x64\Release\appexhyper.sys`.

### Alternativa (CLI)

Se WDK estiver funcional, executar no Developer Command Prompt:
```
msbuild appexhyper.vcxproj /p:Configuration=Release /p:Platform=x64 /p:ForceImportBeforeCppTargets="C:\Program Files (x86)\Windows Kits\10\build\10.0.28000.0\WindowsDriver.Default.props"
```

### Arquivos Modificados

| Arquivo | Mudança |
|---|---|
| `appexhyper.vcxproj` | Adicionados 37 .c + 30 .h ao projeto |
| `appexhyper.vcxproj` | Include de oss/ .c/.h adicionados |
