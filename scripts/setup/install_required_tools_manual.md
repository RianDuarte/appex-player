# APPEXPlayer — Instalação Manual das Ferramentas de Build

## Guia passo a passo para preparar a máquina de desenvolvimento

---

## Índice

1. [Visual Studio 2022 Community](#1-visual-studio-2022-community)
2. [Workload "Desktop development with C++"](#2-workload-desktop-development-with-c)
3. [MSVC v143](#3-msvc-v143)
4. [Windows 10/11 SDK](#4-windows-1011-sdk)
5. [WDK (Windows Driver Kit)](#5-wdk-windows-driver-kit)
6. [CMake](#6-cmake)
7. [Test Signing](#7-test-signing)
8. [Reinicializar e Validar](#8-reinicializar-e-validar)

---

## 1. Visual Studio 2022 Community

### Download

```
URL: https://visualstudio.microsoft.com/vs/community/
Arquivo: vs_community.exe (~5 MB)
```

### Instalação

1. Execute `vs_community.exe`
2. Clique em "Continue"
3. Aguarde o download do instalador

### Verificação

```powershell
# Após instalação, verifique:
Test-Path "C:\Program Files\Microsoft Visual Studio\2022\Community"
# Deve retornar: True
```

---

## 2. Workload "Desktop development with C++"

### No Visual Studio Installer

1. Abra "Visual Studio Installer" (Menu Iniciar)
2. Localize "Visual Studio Community 2022"
3. Clique em "Modify"
4. Na aba "Workloads", marque:
   ```
   ☑ Desktop development with C++
   ```
5. No painel "Installation details" à direita, verifique:
   ```
   ☑ MSVC v143 - VS 2022 C++ x64/x86 build tools (Latest)
   ☑ Windows 10/11 SDK (10.0.20348.0)
   ☑ C++ CMake tools for Windows
   ☑ C++ ATL for latest v143 build tools (x86 & x64)
   ☑ C++ MFC for latest v143 build tools (x86 & x64)
   ```
6. Clique em "Modify" (canto inferior direito)
7. Aguarde o download e instalação (~5-15 minutos)

### Verificação

```powershell
# Verificar compilador MSVC
Test-Path "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe"
# Deve retornar: True

# Verificar vcvars64.bat
Test-Path "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
# Deve retornar: True
```

---

## 3. MSVC v143

O MSVC v143 já vem incluso no workload "Desktop development with C++".

### Verificação

```powershell
# Encontrar versão do MSVC
Get-ChildItem "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC" | Select-Object Name
# Saída esperada: 14.3x.xxxxx (ou similar)
```

### Teste rápido

```bat
REM Abra "Developer Command Prompt for VS 2022"
REM (Menu Iniciar → procure por "Developer Command Prompt")

cl /?
REM Deve mostrar a ajuda do compilador MSVC
```

---

## 4. Windows 10/11 SDK

### Incluso no Visual Studio

O Windows SDK é instalado automaticamente com o workload "Desktop development with C++".

### Verificação

```powershell
# Listar versões do SDK instaladas
Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\Include" | Select-Object Name
# Saída esperada: 10.0.19041.0, 10.0.20348.0, etc.
```

### Instalação manual (se necessário)

```
URL: https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/
Arquivo: winsdksetup.exe (~1.5 MB)
```

Execute e selecione apenas:
```
☑ Windows SDK for Desktop Apps
```

---

## 5. WDK (Windows Driver Kit)

### Download

```
URL: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
Arquivo: wdksetup.exe (~2 MB)
```

### Instalação

**Importante**: Feche o Visual Studio antes de instalar o WDK.

1. Execute `wdksetup.exe`
2. Aceite os termos
3. Selecione "Install WDK to Visual Studio 2022"
4. Aguarde a instalação

### Opção alternativa: Via Visual Studio Installer

```
1. Abra "Visual Studio Installer"
2. Clique em "Modify" no VS 2022 Community
3. Vá para aba "Individual components"
4. Pesquise por "WDK"
5. Marque "Windows Driver Kit"
6. Clique em "Modify"
```

### Verificação

```powershell
# Verificar WDK
$wdkPaths = @(
    "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.common.props",
    "C:\Program Files\Windows Kits\10\Build\WindowsDriverKit.common.props"
)
foreach ($p in $wdkPaths) {
    if (Test-Path $p) { Write-Host "WDK found: $p" }
}

# Verificar build.exe (opcional)
Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\bin\*\x64\build.exe" -ErrorAction SilentlyContinue
```

---

## 6. CMake

### O CMake já vem com o Visual Studio

Se você marcou "C++ CMake tools for Windows" na instalação do VS, o CMake está incluído.

### Verificação

```powershell
# Verificar CMake do Visual Studio
Get-ChildItem "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -ErrorAction SilentlyContinue

# Verificar CMake no PATH
Get-Command cmake.exe -ErrorAction SilentlyContinue
```

### Instalação autônoma (se necessário)

```powershell
# Via winget (se disponível)
winget install Kitware.CMake

# Download manual
# URL: https://cmake.org/download/
# Arquivo: cmake-3.28.x-windows-x86_64.msi
```

---

## 7. Test Signing

### Ativar (obrigatório para carregar driver não assinado)

```bat
REM Execute como ADMINISTRADOR
bcdedit /set testsigning on
```

### Verificar

```powershell
# Verificar status
$output = & bcdedit /enum "{current}" | Out-String
if ($output -match "testsigning\s+Yes") {
    Write-Host "Test signing: ENABLED"
} else {
    Write-Host "Test signing: DISABLED (precisa de reboot após ativar)"
}
```

### Desativar (quando não precisar mais)

```bat
bcdedit /set testsigning off
```

---

## 8. Reinicializar e Validar

### Após todas as instalações

```bat
REM 1. Ativar test signing (Admin)
bcdedit /set testsigning on

REM 2. REINICIAR O COMPUTADOR
shutdown /r /t 0
```

### Script de validação completo

```powershell
# Após o reboot, valide tudo:
cd C:\Users\Rian\Desktop\appex player
.\scripts\setup\validate_environment.ps1

# Saída esperada:
#   PASSED: 12+
#   FAILED: 0
#   (CMake pode falhar se não estiver no PATH, mas não é crítico)
```

### Compilar o driver

```bat
REM Abra "Developer Command Prompt for VS 2022"
cd C:\Users\Rian\Desktop\appex player\driver\appexhyper
compile_driver.bat

# Saída esperada:
#   [OK] Visual Studio 2022 detected
#   [OK] WDK found
#   [OK] Build succeeded!
#   [OK] appexhyper.sys: NNNNN bytes
#   [OK] appexhyper.pdb: NNNNN bytes
```

---

## Resumo dos Links

| Ferramenta | Link |
|-----------|------|
| VS 2022 Community | https://visualstudio.microsoft.com/vs/community/ |
| WDK | https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk |
| Windows SDK | https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/ |
| CMake | https://cmake.org/download/ |

---

## Troubleshooting

### "cl.exe não encontrado"
```
Causa: VS 2022 não instalado ou Developer Prompt não usado.
Solução: Abra "Developer Command Prompt for VS 2022" no Menu Iniciar.
```

### "WDK property sheet not found"
```
Causa: WDK não instalado ou versão incompatível.
Solução: Instale WDK para Windows 10, versão 2004+.
```

### "msbuild não encontrado"
```
Causa: VS Developer Prompt não está ativo.
Solução: Use "Developer Command Prompt for VS 2022".
```

### "acesso negado ao carregar driver"
```
Causa: Test signing desativado ou não é Admin.
Solução: bcdedit /set testsigning on + reboot + executar como Admin.
```

### "error C1083: ntddk.h not found"
```
Causa: Windows SDK não instalado.
Solução: Instale "Windows 10/11 SDK" via VS Installer.
```
