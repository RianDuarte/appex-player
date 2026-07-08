# BOOTFAST Clean WDK Build Rule

## Regra

Todo build do driver **appexhyper.sys** deve:
1. Usar paths WDK nativos (sem cópia manual de libs entre versões).
2. Ser reproduzível no mesmo ambiente sem intervenção manual.
3. Registrar SHA256 do .sys gerado.

## Método Oficial

```cmd
cd driver\appexhyper
build_driver.bat
```

O script `build_driver.bat` aceita as variáveis de ambiente:
- `WDK_ROOT` — diretório raiz do WDK (default: `C:\Program Files (x86)\Windows Kits\10`)
- `WDK_VER` — versão do WDK (default: `10.0.28000.0`)

## Verificação Pós-Build

```cmd
certutil -hashfile build\appexhyper.sys SHA256
```

## Método Alternativo (Visual Studio/MSBuild)

O projeto `appexhyper.vcxproj` está gitignorado (`*.vcxproj*`)
mas pode ser usado no Visual Studio IDE com PlatformToolset
`WindowsKernelModeDriver10.0` e SDK 10.0.26100.0.

## O Que Evitar

- ❌ Copiar libs km entre versões SDK (ex: de 28000 para 26100).
- ❌ Modificar SDKManifest.xml para registrar versões não oficiais.
- ❌ Usar caminhos absolutos sem variáveis de ambiente.
- ✅ Usar `WDK_ROOT` e `WDK_VER` para parametrizar paths.
