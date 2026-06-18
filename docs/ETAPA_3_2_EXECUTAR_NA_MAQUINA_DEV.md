# APPEXPlayer — Etapa 3.2: Executar na Máquina de Desenvolvimento

## Checklist prático para concluir o boot real do BlissOS

---

## Pré-requisitos

Antes de começar, verifique:

```powershell
# 1. Hyper-V + WHPX habilitados (OBRIGATÓRIO)
# Execute como ADMINISTRADOR:
Get-WindowsOptionalFeature -Online -FeatureName Microsoft-Hyper-V
Get-WindowsOptionalFeature -Online -FeatureName HypervisorPlatform
# Ambos devem estar: State : Enabled

# Se estiverem Disabled, habilite e reinicie:
Enable-WindowsOptionalFeature -Online -FeatureName Microsoft-Hyper-V -All
Enable-WindowsOptionalFeature -Online -FeatureName HypervisorPlatform
Restart-Computer
```

```powershell
# 2. Visual Studio 2022 instalado com workload C++
# Verifique:
& "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
# Se não tiver: https://visualstudio.microsoft.com/vs/community/
# Workload: "Desktop development with C++"
```

```powershell
# 3. Git (para clonar scripts)
git --version
```

```powershell
# 4. Espaço em disco
$drive = Get-PSDrive -Name C
Write-Host "Livre: $([math]::Round($drive.Free/1GB, 1)) GB (minimo necessario: 10 GB)"
```

---

## Passo 1: Baixar o ISO do BlissOS

### Opção A: Download manual (recomendado se tiver navegador)

1. Abra no navegador:
   ```
   https://sourceforge.net/projects/blissos-dev/files/BlissBass/x86_64/Go/foss/20231011/
   ```
2. Clique em `BlissBass_GO-x86_64-2023101123.iso` (1.5 GB)
3. Aguarde o download
4. Mova o ISO para:
   ```
   C:\Users\Rian\Desktop\appex player\android-system\BlissBass_GO-x86_64-2023101123.iso
   ```

### Opção B: Download via PowerShell (pode levar horas)

```powershell
# Navegue até a raiz do projeto
cd C:\Users\Rian\Desktop\appex player

# Execute com timeout longo (2 horas)
.\tests\boot\download_blissos.ps1 -TimeoutSec 7200
```

### Verificação após download

```powershell
Get-Item "C:\Users\Rian\Desktop\appex player\android-system\BlissBass_GO-x86_64-2023101123.iso" |
    Select-Object Length, LastWriteTime
# Tamanho esperado: ~1.5 GB (1.500.000.000+ bytes)
```

---

## Passo 2: Extrair kernel, initrd e system.img do ISO

```powershell
# Execute como usuário normal (não precisa ser Admin)
cd C:\Users\Rian\Desktop\appex player

.\tests\boot\extract_blissos.ps1
```

### Verificação dos arquivos extraídos

```powershell
Get-ChildItem android-system\blissos_images\

# Arquivos esperados (podem variar conforme o ISO):
#   kernel         (bzImage)      ~8-12 MB
#   initrd.img     (ramdisk)      ~8-15 MB
#   system.sfs     (SquashFS)     ~500 MB - 1 GB
#   system.img     (raw)          ~1-2 GB (pode não existir)
#   vendor.img                    ~200 MB
```

### Se a extração falhar

```powershell
# Teste manual: monte o ISO
Mount-DiskImage -ImagePath "C:\Users\Rian\Desktop\appex player\android-system\BlissBass_GO-x86_64-2023101123.iso"

# Descubra a letra da unidade
Get-DiskImage -ImagePath "C:\Users\Rian\Desktop\appex player\android-system\BlissBass_GO-x86_64-2023101123.iso" |
    Get-Volume | Select-Object DriveLetter

# Liste o conteúdo
Get-ChildItem D:\  # Substitua D: pela letra correta

# Copie manualmente
Copy-Item D:\kernel C:\Users\Rian\Desktop\appex player\android-system\blissos_images\
Copy-Item D:\initrd.img C:\Users\Rian\Desktop\appex player\android-system\blissos_images\

# Desmonte
Dismount-DiskImage -ImagePath "C:\Users\Rian\Desktop\appex player\android-system\BlissBass_GO-x86_64-2023101123.iso"
```

---

## Passo 3: Gerar boot loader e config

```powershell
cd C:\Users\Rian\Desktop\appex player

.\tests\boot\prepare_blissos_boot.ps1

# Verifique os arquivos gerados:
Get-ChildItem build\blissos_boot\
# Deve conter:
#   boot_config.h
#   blissos_boot.cpp
#   run_blissos.bat
```

---

## Passo 4: Compilar o loader

```powershell
# Abra um terminal DEVELOPER (não PowerShell comum)
# Procure no Menu Iniciar: "Developer Command Prompt for VS 2022"
# Ou execute:

cd C:\Users\Rian\Desktop\appex player\build\blissos_boot

# Ative o ambiente VS 2022 (64-bit):
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

# Compile:
cl /EHsc /Fe:blissos_boot.exe blissos_boot.cpp /link whpx.lib
```

### Se a compilação falhar

| Erro | Causa | Solução |
|------|-------|---------|
| `cl.exe not found` | VS não ativado | Execute vcvars64.bat primeiro |
| `WinHvPlatform.h not found` | Windows SDK ausente | Reinstale VS com "Desktop C++" |
| `whpx.lib not found` | Windows SDK desatualizado | VS 2022 + Windows SDK 10.0.20348+ |
| `link error LNK2019` | WHPX API não encontrada | Verifique se whpx.lib está no path do linker |

**Diagnóstico avançado:**

```powershell
# Verifique se o Windows SDK tem WHPX
where cl
dir "C:\Program Files (x86)\Windows Kits\10\Include\*\um\WinHvPlatform.h"
dir "C:\Program Files (x86)\Windows Kits\10\Lib\*\um\x64\whpx.lib"
```

---

## Passo 5: Executar o boot (Administrador)

```bat
cd C:\Users\Rian\Desktop\appex player\build\blissos_boot
run_blissos.bat
```

OU manualmente:

```bat
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cd C:\Users\Rian\Desktop\appex player\build\blissos_boot
blissos_boot.exe
```

**IMPORTANTE**: Execute como ADMINISTRADOR. WHPX requer privilégios elevados.

---

## Passo 6: Capturar e analisar o log serial

O boot loader gera automaticamente:
```
build\blissos_boot\blissos_boot_log.txt
```

### Saída esperada (boot bem-sucedido):

```
========================================
 APPEXPlayer - BlissOS Boot
========================================
[1] Loading kernel: .../kernel
  OK: 8765432 bytes
[2] Loading ramdisk: .../initrd.img
  OK: 12345678 bytes
[3] Initializing WHPX...
  OK
[4] Creating partition...
  OK
[5] Allocating 2048 MB RAM...
  OK
[6] Loading kernel at GPA 0x100000...
[7] Loading ramdisk at GPA 0x8000000...
[8] Setting up boot parameters...
[9] Creating VCPU...
  OK
[10] Running VCPU...

========================================
 SERIAL OUTPUT
========================================
[    0.000000] Linux version 5.10.100-android-x86-64 ...
[    0.000000] Command line: quiet console=ttyS0 ...
[    0.000000] x86/fpu: Supporting XSAVE feature 0x001
[    0.000000] BIOS-provided physical RAM map:
[    0.000000]  BIOS-e820: [mem 0x0000000000000000-0x000000007fffffff] usable
[    0.010000] pid_max: default: 32768 minimum: 301
[    0.020000] Calibrating delay loop...
[    0.050000] SMP: Allowing 2 CPUs
[    0.100000] Serial: 8250/16550 driver, 4 ports, IRQ sharing enabled
[    0.120000] printk: console [ttyS0] enabled
...
[    5.000000] Run /init as init process
[    5.100000] init: Starting BlissOS init...
```

### Saída de erro (kernel panic):

```
[    0.500000] Kernel panic - not syncing: VFS: Unable to mount root fs on unknown-block(0,0)
[    0.500000] CPU: 0 PID: 1 Comm: swapper/0 Not tainted 5.10.100
[    0.500000] Hardware name: APPEXPlayer VM
```

**Causas comuns de kernel panic:**

| Mensagem | Causa | Solução |
|----------|-------|---------|
| `Unable to mount root fs` | Root device não encontrado | Ajustar `root=` na cmdline |
| `No working init found` | initrd não carregado ou corrompido | Verificar GPA do ramdisk |
| `Kernel not supported` | Kernel muito antigo/novo | Usar kernel compatível |
| `Unknown interrupt or fault` | VMX exit não tratado | Adicionar handler no loader |
| `virtio_mmio: probe of ... failed` | Virtio não detectado | Verificar cmdline `virtio_mmio.device` |

---

## Passo 7: Documentar o resultado

Após executar o boot, crie o arquivo:

```
docs/MVP_ANDROID_BOOT_REAL_RESULT.md
```

Com o seguinte conteúdo mínimo:

```markdown
# APPEXPlayer — Resultado do Boot Real

## Data: dd/mm/aaaa

### Configuração
- ISO: BlissBass_GO-x86_64-2023101123.iso
- Kernel: [tamanho em bytes]
- Ramdisk: [tamanho em bytes]
- Cmdline: [cmdline usada]
- RAM: [MB]
- CPUs: [N]

### Log real (primeiras 50 linhas)
```
[cole aqui o inicio do log serial]
```

### Resultado
- [ ] Kernel iniciou
- [ ] Serial output apareceu
- [ ] initramfs executou
- [ ] Android init started
- [ ] Boot completo

### Problemas encontrados
- Problema 1: ...
- Solução 1: ...

### Próximos passos
- ...
```

---

## Passo 8: Diagnóstico rápido (se algo falhar)

### WHPX não inicializa

```powershell
# Verificar whpx.dll
if (Test-Path "$env:SystemRoot\System32\whpx.dll") {
    Write-Host "whpx.dll: OK"
} else {
    Write-Host "whpx.dll: AUSENTE — Habilite Hyper-V"
}

# Verificar serviço Hyper-V
Get-Service *hyper* -ErrorAction SilentlyContinue | Select-Object Name, Status, StartType

# Habilitar Hyper-V (Admin)
Enable-WindowsOptionalFeature -Online -FeatureName Microsoft-Hyper-V -All
Enable-WindowsOptionalFeature -Online -FeatureName HypervisorPlatform
# REQUER REINICIO
```

### Loader não compila

```powershell
# Verificar ambiente VS
where cl.exe
# Se não achar: abra "Developer Command Prompt for VS 2022"

# Verificar whpx.lib
dir "$env:WindowsSdkDir\Lib\*\um\x64\whpx.lib" 2>$null
# Se não achar: instale Windows SDK via VS Installer
```

### Boot inicia mas trava

```powershell
# Verificar log
Get-Content build\blissos_boot\blissos_boot_log.txt -Tail 20

# Causas comuns:
# 1. Kernel não compatível (tente kernel diferente)
# 2. initrd em GPA errada
# 3. Cmdline errada (root=)
# 4. Virtio devices não configurados
```

---

## Resumo dos comandos (PowerShell — cópia e cole)

```powershell
# === 0. PRÉ-REQUISITOS ===
# (Execute como Admin apenas para verificar)
Get-WindowsOptionalFeature -Online -FeatureName Microsoft-Hyper-V
Get-WindowsOptionalFeature -Online -FeatureName HypervisorPlatform

# === 1. VERIFICAR ISO ===
Get-Item "C:\Users\Rian\Desktop\appex player\android-system\*.iso"

# === 2. EXTRAIR ===
cd C:\Users\Rian\Desktop\appex player
.\tests\boot\extract_blissos.ps1

# === 3. VERIFICAR EXTRAÇÃO ===
Get-ChildItem android-system\blissos_images\

# === 4. GERAR LOADER ===
.\tests\boot\prepare_blissos_boot.ps1
Get-ChildItem build\blissos_boot\

# === 5. COMPILAR ===
# Abra "Developer Command Prompt for VS 2022" e execute:
cd C:\Users\Rian\Desktop\appex player\build\blissos_boot
cl /EHsc /Fe:blissos_boot.exe blissos_boot.cpp /link whpx.lib

# === 6. EXECUTAR ===
# (Como Administrador!)
blissos_boot.exe

# === 7. VERIFICAR LOG ===
Get-Content blissos_boot_log.txt
```
