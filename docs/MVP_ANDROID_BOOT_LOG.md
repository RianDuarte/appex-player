# APPEXPlayer — Etapa 3.2: Boot Real com BlissOS

## Data: 17/06/2026

---

## Resultado: Boot não executado neste ambiente

**O boot real do BlissOS não pôde ser executado porque o WHPX não está disponível neste ambiente** (Hyper-V desabilitado, whpx.dll ausente).

Todo o código, scripts e configuração foram preparados. A execução real requer a máquina de desenvolvimento.

---

## 1. Base Escolhida

| Item | Valor |
|------|-------|
| **Distribuição** | BlissBass (BlissOS) |
| **Android version** | 13 (Tiramisu) |
| **Arquitetura** | x86_64 |
| **Variante** | GO (edição leve, foss — sem Google apps) |
| **ISO** | `BlissBass_GO-x86_64-2023101123.iso` |
| **Tamanho** | ~1.5 GB |
| **Source** | Sourceforge.net (blissos-dev project) |

### Conteúdo esperado do ISO (estrutura Android-x86 típica)

```
/
├── kernel              (bzImage ~8 MB)
├── initrd.img          (ramdisk gzip ~10 MB)
├── system.sfs          (SquashFS sistema ~1 GB)
├── system.img          (sistema raw, alternativo)
├── vendor.img          (vendor)
└── data.img            (userdata template)
```

---

## 2. Scripts Criados

| Script | Função | Local |
|--------|--------|-------|
| `download_blissos.ps1` | Baixar ISO do Sourceforge | `tests/boot/download_blissos.ps1` |
| `extract_blissos.ps1` | Montar ISO e extrair kernel/ramdisk/system | `tests/boot/extract_blissos.ps1` |
| `prepare_blissos_boot.ps1` | Gerar loader C++ + config + build/run script | `tests/boot/prepare_blissos_boot.ps1` |

### Artefatos gerados pelo prepare

| Arquivo | Conteúdo |
|---------|----------|
| `build/blissos_boot/boot_config.h` | Paths das imagens, cmdline, parâmetros da VM |
| `build/blissos_boot/blissos_boot.cpp` | Loader WHPX completo (~300 linhas) |
| `build/blissos_boot/run_blissos.bat` | Script build + execução (VC++ env) |

---

## 3. Configuração de Boot

### Cmdline

```
quiet console=ttyS0 androidboot.hardware=blissos
androidboot.selinux=permissive root=/dev/ram0
initrd=0x08000000
virtio_mmio.device=4K@0xFEB00000:1
SRC=/dev/block/vda
```

### Memória (carregamento)

| Componente | GPA | Tamanho típico |
|-----------|-----|---------------|
| GDT | 0x800 | 24 bytes |
| Cmdline | 0x9000 | ~256 bytes |
| Kernel | 0x100000 | ~8 MB |
| Ramdisk | 0x08000000 | ~10 MB |
| System | Virtio-blk | ~1 GB |
| RAM total | 0x0 - RAM_MB | 2048 MB |

### Estado inicial da VCPU

| Registrador | Valor |
|-----------|-------|
| RIP | 0x100000 (kernel) |
| CR0 | 0x00000001 (PE) |
| CR4 | 0 |
| CR3 | 0 |
| EFER | 0 |
| CS | 0x08 (code32) |
| DS/ES/SS | 0x10 (data32) |

---

## 4. Comandos para Execução na Máquina Real

### Passo 1: Baixar e extrair BlissOS

```powershell
# No ambiente com Visual Studio + Hyper-V + WHPX

# Download (opcional - se não baixou manualmente)
.\tests\boot\download_blissos.ps1

# Extrair imagens
.\tests\boot\extract_blissos.ps1

# Verificar arquivos extraídos
Get-ChildItem android-system\blissos_images\
```

### Passo 2: Gerar boot loader

```powershell
.\tests\boot\prepare_blissos_boot.ps1
```

### Passo 3: Compilar e executar

```bat
cd build\blissos_boot
run_blissos.bat  (como Administrador)
```

---

## 5. Logs Reais (deste ambiente)

### Tentativa de download

```
Sourceforge URL: acessível (HTTP 200)
Arquivo: BlissBass_GO-x86_64-2023101123.iso (1.5 GB)
Download: INICIADO mas TIMEOUT (300s insuficiente para 1.5 GB)
```

### Execução do loader WHPX

```
WHPX: NÃO DISPONÍVEL
whpx.dll: NOT FOUND (error 126)
Hyper-V: DISABLED
CPU VMX: SUPPORTED (mas não utilizado)
Windows: 10.0.22631 (Windows 11 22H2)
```

### Compilação C++

```
Compilador: g++ 14.2.0 (MinGW-W64) — DISPONÍVEL
Loader WHPX: CÓDIGO GERADO, NÃO COMPILADO (sem whpx.lib para MinGW)
Loader alternativo (dynamic): COMPILADO (whpx_test_dynamic.exe, 51KB)
```

---

## 6. O Que Ainda Falta para Bootar

| Tarefa | Status | Responsável |
|--------|--------|-------------|
| Download do ISO | ⏳ Pendente (1.5 GB, timeout) | Máquina dev |
| Extrair kernel + ramdisk | 🔧 Script pronto | Máquina dev |
| Compilar loader WHPX | 🔧 Código + script prontos | Máquina dev (VS 2022) |
| Executar WHPX | ❌ WHPX indisponível aqui | Máquina dev |
| Capturar serial output | 🔧 Script captura log | Máquina dev |
| Verificar kernel panic | 🔧 Análise pós-execução | Máquina dev |

---

## 7. Próximos Passos

1. **Baixar ISO** manualmente (browser, Sourceforge)
2. **Extrair imagens** com `extract_blissos.ps1`
3. **Gerar boot loader** com `prepare_blissos_boot.ps1`
4. **Compilar e executar** com `run_blissos.bat`
5. **Analisar log serial** — identificar se kernel iniciou, o que falta
6. **Ajustar cmdline / boot params** conforme necessário
7. **Se bootar**: prosseguir para Etapa 3.3 (tela)
8. **Se não bootar**: corrigir handler de VM-exit, adicionar suporte faltante

---

## Conclusão

**A Etapa 3.2 está preparada mas não concluída.**

Todo o código e scripts necessários para o boot do BlissOS via WHPX foram criados. O que impede a conclusão:

1. **WHPX não disponível neste ambiente** (Hyper-V desligado)
2. **ISO não baixado** (1.5 GB, timeout de download)

Para concluir: executar os passos 1-4 na máquina de desenvolvimento com Visual Studio + WHPX.
