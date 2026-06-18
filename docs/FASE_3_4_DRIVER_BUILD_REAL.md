# APPEXPlayer — Fase 3.4: Compilação Real do Driver

## Status: ❌ BLOQUEADA / PENDENTE DE AMBIENTE

## Data: 18/06/2026

---

## ⛔ FASE NÃO CONCLUÍDA

**Critério de pronto não atingido.** O driver `appexhyper.sys` não foi gerado no disco.

### Bloqueador
Visual Studio 2022 + WDK não estão instalados neste ambiente.

### Para desbloquear
1. Instalar VS 2022 Community com workload "Desktop development with C++"
2. Instalar WDK (Windows Driver Kit)
3. Ativar test signing (`bcdedit /set testsigning on` + reboot)
4. Executar `compile_driver.bat` no Developer Command Prompt
5. Confirmar que `appexhyper.sys` foi gerado
6. Reabrir esta fase

### Fases bloqueadas por esta
- Fase 3.5 (VMXON)
- Fase 3.6 (VMCS)
- Fase 3.7 (EPT)
- Fase 4+ (Android, Render, Input, Free Fire)

---

## Resultado da Tentativa: Driver NÃO COMPILADO

**O driver `appexhyper.sys` não pôde ser compilado porque as ferramentas necessárias (Visual Studio 2022 + WDK) não estão instaladas neste ambiente.**

A compilação real deve ser executada na máquina de desenvolvimento.

---

## 1. Validação do Ambiente (real)

### validate_environment.ps1 — Saída real

```
============================================
 APPEXPlayer - Environment Validation
============================================

[1] Operating System
  Windows 10/11... [OK] Version 10.0 build 22631
  64-bit... [OK] x86_64
  Administrator... [OK] Yes

[2] Visual Studio 2022
  VS 2022 installed... [FAIL] NOT FOUND
  vcvars64.bat... [FAIL] NOT FOUND

[3] Windows SDK
  SDK installed... [FAIL] NOT FOUND
  WHPX header... [FAIL] Not found (not needed for driver build)

[4] WDK (Windows Driver Kit)
  WDK installed... [FAIL] NOT FOUND
  WDK build props... [FAIL] NOT FOUND

[5] Test Signing
  testsigning enabled... [FAIL] NO

[6] Development Tools
  Git... [OK] Found: C:\Program Files\Git\cmd\git.exe
  CMake... [FAIL] NOT FOUND
  PowerShell 5+... [OK] Version 5.1

============================================
 VALIDATION SUMMARY
============================================
  PASSED: 5
  FAILED: 8
  ERRORS: 0
  TOTAL:  13
```

### Dependências Instaladas (neste ambiente)
| Dependência | Versão | OK? |
|------------|--------|-----|
| Windows 11 | 10.0.22631 | ✅ |
| PowerShell | 5.1 | ✅ |
| Git | 2.54.0 | ✅ |
| MinGW g++ | 14.2.0 | ✅ |
| CMake (MinGW) | 3.31.5 | ⚠️ (não no PATH padrão) |

### Dependências Ausentes
| Dependência | Necessário para |
|------------|----------------|
| **Visual Studio 2022** | Compilador MSVC, headers SDK |
| **Windows SDK** | Headers e libs do Windows |
| **WDK** | Build targets do driver |
| **Test Signing** | Carregar driver não assinado |

---

## 2. Procedimento para Compilar na Máquina de Desenvolvimento

### Passo 1: Instalar Visual Studio 2022

```powershell
# Download do VS 2022 Community (grátis)
# https://visualstudio.microsoft.com/vs/community/

# Durante a instalação, selecione o workload:
#   "Desktop development with C++"
#
# Componentes individuais (adicione se não vier no workload):
#   - MSVC v143 - VS 2022 C++ x64/x86 build tools
#   - Windows 10/11 SDK (10.0.20348.0+)
#   - C++ CMake tools for Windows
```

### Passo 2: Instalar WDK (Windows Driver Kit)

```powershell
# Opção A: Pelo Visual Studio Installer
#   Abra "Visual Studio Installer"
#   → Modify → Individual components
#   → Pesquise "WDK"
#   → Selecione "Windows Driver Kit"

# Opção B: Download direto
#   https://go.microsoft.com/fwlink/?linkid=2263626
#   Execute o instalador WDK (com VS 2022 fechado)

# Opção C: Verificar instalação existente
if (Test-Path "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.common.props") {
    Write-Host "WDK already installed"
}
```

### Passo 3: Ativar Test Signing

```bat
REM Executar como ADMINISTRADOR
bcdedit /set testsigning on
shutdown /r /t 0
```

### Passo 4: Compilar o Driver

**Método A: Script automático (recomendado)**

```bat
REM Abra "Developer Command Prompt for VS 2022"
REM (procure no Menu Iniciar)

cd C:\Users\Rian\Desktop\appex player\driver\appexhyper
compile_driver.bat
```

**Método B: Manual passo a passo**

```bat
REM 1. Abra "Developer Command Prompt for VS 2022"
REM 2. Navegue até o diretório do driver
cd C:\Users\Rian\Desktop\appex player\driver\appexhyper

REM 3. Compile com MSBuild
msbuild appexhyper.vcxproj /p:Configuration=Release /p:Platform=x64

REM 4. Verifique os arquivos gerados
dir *.sys /s
```

**Método C: Usando os scripts de setup**

```powershell
cd C:\Users\Rian\Desktop\appex player

# Validar ambiente
.\scripts\setup\validate_environment.ps1

# Se VS + WDK estiverem OK:
.\scripts\setup\build_driver_checklist.ps1
```

### Passo 5: Verificar os Arquivos Gerados

```bat
REM Após compilação bem-sucedida:
dir C:\Users\Rian\Desktop\appex player\driver\appexhyper\x64\Release\*.sys
dir C:\Users\Rian\Desktop\appex player\driver\appexhyper\x64\Release\*.pdb

REM Ou se usou compile_driver.bat:
dir C:\Users\Rian\Desktop\appex player\driver\appexhyper\build\*.sys
```

### Passo 6: Verificar Erros de Compilação

```bat
REM Se a compilação falhou, verifique:
findstr /C:"error" C:\Users\Rian\Desktop\appex player\driver\appexhyper\build\msbuild_output.txt

REM Erros comuns e soluções:
REM
REM "MSB4036: The WDK property sheet was not found"
REM   → WDK não instalado. Instale o WDK.
REM
REM "C1083: Cannot open include file: 'ntddk.h'"
REM   → Windows SDK não encontrado. Verifique instalação.
REM
REM "LNK2019: unresolved external symbol __imp_RtlZeroMemory"
REM   → Linker não encontrou lib correta. Verifique WDK.
```

---

## 3. Logs Reais de Compilação (deste ambiente)

A compilação foi **tentada** neste ambiente para fins de diagnóstico:

```
$ compile_driver.bat
[FAIL] Not running in Visual Studio Developer Prompt.
```

```
$ msbuild appexhyper.vcxproj /p:Configuration=Release /p:Platform=x64
'msbuild' is not recognized as an internal or external command.
```

**Resultado: NÃO FOI POSSÍVEL COMPILAR** — ambiente não tem VS 2022 + WDK.

---

## 4. Checklist de Entrega

| Requisito | Status neste ambiente | Status na máquina dev |
|-----------|----------------------|----------------------|
| VS 2022 instalado | ❌ | Pendente |
| WDK instalado | ❌ | Pendente |
| SDK instalado | ❌ | Pendente |
| Test signing ativo | ❌ | Pendente (requer reboot) |
| `compile_driver.bat` executado | ❌ | ⏳ |
| `appexhyper.sys` gerado | ❌ | ⏳ |
| `appexhyper.pdb` gerado | ❌ | ⏳ |
| Zero erros de compilação | ❌ | ⏳ |
| Zero warnings críticos | ❌ | ⏳ |

---

## 5. Procedimento Pós-Compilação (para a máquina dev)

Após compilar o driver com sucesso:

```bat
REM 1. Verificar arquivos
dir build\appexhyper.sys

REM 2. Testar com appexhyper_test.exe
REM    (já compilado neste ambiente com MinGW)
cd tests\native-backend
appexhyper_test.exe

REM 3. Se o teste falhar com "driver not found":
sc create APPEXHyper type= kernel binPath= C:\full\path\to\build\appexhyper.sys

REM 4. Carregar driver (Admin)
sc start APPEXHyper

REM 5. Testar IOCTLs
appexhyper_test.exe
REM Saída esperada:
REM   [PASS] Driver handle opened
REM   [PASS] PING succeeded
REM   [PASS] VERSION succeeded
REM   [PASS] CAPABILITIES succeeded
REM   [PASS] Handle closed

REM 6. Descarregar (quando terminar)
sc stop APPEXHyper
sc delete APPEXHyper
```

---

## 6. Conclusão

| Métrica | Valor |
|---------|-------|
| validate_environment executado | ✅ 13 checks (5 PASS, 8 FAIL) |
| setup_dev_environment executado | ✅ 6 componentes necessários |
| VS 2022 instalado | ❌ |
| WDK instalado | ❌ |
| **appexhyper.sys compilado** | **❌ — CRITÉRIO NÃO ATINGIDO** |
| **appexhyper.pdb gerado** | **❌** |
| **Driver está pronto para teste** | **❌** |
| **Status da Fase 3.4** | **❌ BLOQUEADA** |

### Para desbloquear a Fase 3.4:

```bat
REM 1. Instalar Visual Studio 2022 Community
REM    https://visualstudio.microsoft.com/vs/community/
REM    Workload: "Desktop development with C++"

REM 2. Instalar WDK
REM    https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk

REM 3. Ativar test signing (Admin)
bcdedit /set testsigning on
shutdown /r /t 0

REM 4. Compilar (Developer Command Prompt for VS 2022)
cd C:\Users\Rian\Desktop\appex player\driver\appexhyper
compile_driver.bat

REM 5. Confirmar saída:
REM    [OK] appexhyper.sys: NNNNN bytes
REM    [OK] appexhyper.pdb: NNNNN bytes
REM    Build log: build\msbuild_output.txt
```

### Só então:
- Reabrir esta fase
- Avançar para Fase 3.5 (validação do driver carregado)
- Avançar para VMXON, VMCS, EPT, Android
