# APPEXPlayer — Fase 2: Android Boot

## Relatório de Implementação

### Data
17/06/2026

### Objetivo
Preparar o Android 11 AOSP para boot na VM APPEXPlayer, implementando dispositivos virtio (block, serial, net), configurando kernel custom e criando scripts de build do sistema Android. Tudo permanente, modular e seguindo a arquitetura final.

---

## Arquivos Criados/Modificados

### vm-manager — Virtio Devices (6 novos arquivos)

| Arquivo | Descrição |
|---------|-----------|
| `include/vm-manager/VirtioMmioDevice.hpp` | Classe base para dispositivos virtio MMIO |
| `src/VirtioMmioDevice.cpp` | MMIO register handling (magic, version, features, queues, status, interrupt), descritor chain, guest memory access helpers |
| `include/vm-manager/VirtioBlock.hpp` | Dispositivo de bloco virtio |
| `src/VirtioBlock.cpp` | Implementação completa: READ, WRITE, FLUSH, GET_ID; imagem RAW; config space capacity/block size; queue processing |
| `include/vm-manager/VirtioSerial.hpp` | Dispositivo de console/serial virtio |
| `src/VirtioSerial.cpp` | Duas queues (receive/transmit), host→guest e guest→host, callback de leitura, logging de serial output |
| `include/vm-manager/VirtioNet.hpp` | Dispositivo de rede virtio |
| `src/VirtioNet.cpp` | MAC address config, packet TX/RX, callback de pacotes recebidos, features MAC + STATUS |

### vm-manager — Modificados (2 arquivos)

| Arquivo | Mudança |
|---------|---------|
| `include/vm-manager/VmManager.hpp` | Adicionado gerenciamento de virtio devices (unordered_map), métodos GetVirtioDevices/GetVirtioDevice, template GetVirtioDeviceAs |
| `src/VmManager.cpp` | SetupDevices cria VirtioBlock+Net+Serial, registra MMIO ranges no VmExitHandler, configura memory access helpers |
| `src/VmExitHandler.cpp` | HandleMemoryAccess agora avança RIP (instructionCount) após MMIO, evita loop infinito em EPT violation |
| `CMakeLists.txt` | Adicionados VirtioMmioDevice, VirtioBlock, VirtioSerial, VirtioNet |

### android-system — Config Android (5 novos arquivos)

| Arquivo | Descrição |
|---------|-----------|
| `config/build.prop` | Propriedades Android otimizadas (GPU, memória, SurfaceFlinger, gaming. SELinux permissive, debug desligado) |
| `config/init.rc` | Init script custom: governor performance, swappiness=0, dirty_ratio=90, cpuset config, boot sequence APPEX |
| `config/device.mk` | AOSP device makefile: kernel cmdline, partições ext4, HALs mínimos, pacotes removidos (Google Apps) |
| `config/fstab` | Filesystem table: /dev/vda→system, /dev/vdb→data, /dev/vdc→vendor |
| `config/kernel.config` | Kernel Linux 5.10: x86_64, PREEMPT, HZ=1000, virtio drivers, EXT4, ION, binder, perf governors |
| `patches/kernel/` | (estrutura) Diretório para patches de kernel |
| `patches/surfaceflinger/` | (estrutura) Diretório para patches de SurfaceFlinger |
| `patches/boot/` | (estrutura) Diretório para patches de boot |

### android-system — Scripts Build (3 novos arquivos)

| Arquivo | Descrição |
|---------|-----------|
| `build/build_aosp.ps1` | Script completo de build AOSP: verificação de source, aplicação de patches, configuração de device, build, extração de imagens |
| `build/build_kernel.ps1` | Script de build de kernel: cópia de config, make bzImage |
| `build/Dockerfile` | Imagem Docker Ubuntu 20.04 com dependências AOSP (JDK 11, repo, Python, toolchain) |

### Testes (1 novo arquivo)

| Arquivo | Descrição |
|---------|-----------|
| `vm-manager/tests/VirtioIntegrationTest.cpp` | 5 testes: virtio MMIO protocol, Block image load, Serial comunicação, Net MAC config, driver initialization sequence |

---

## Arquitetura Implementada

### Virtio MMIO Transport

```
GPA 0xFEB00000: VirtioBlock  (IRQ 5)
GPA 0xFEB00200: VirtioNet    (IRQ 6)
GPA 0xFEB00400: VirtioSerial (IRQ 7)

Cada dispositivo ocupa 0x200 bytes de MMIO.
Acessos não mapeados → EPT violation → VmExitHandler → MMIO range lookup → dispatch
```

### MMIO Register Layout (por dispositivo)

```
Offset | Campo
0x000  | MagicValue     (0x74726976)
0x004  | Version        (2)
0x008  | DeviceID
0x00C  | VendorID       (0x554D = APPEX)
0x010  | DeviceFeatures (low 32)
0x014  | DeviceFeaturesSel
0x020  | DriverFeatures
0x024  | DriverFeaturesSel
0x028  | QueueSel
0x02C  | QueueNumMax
0x030  | QueueNum
0x034  | QueueReady
0x038  | QueueNotify
0x03C  | InterruptStatus
0x040  | InterruptACK
0x044  | Status
0x048  | QueueDescLow
0x04C  | QueueDescHigh
0x050  | QueueDriverLow (avail)
0x054  | QueueDriverHigh
0x058  | QueueDeviceLow (used)
0x05C  | QueueDeviceHigh
0x100+ | Config (device-specific)
```

### Driver Initialization Sequence

```
1. Driver reads Magic + Version + DeviceID + VendorID
2. Driver writes Status = ACK (1)
3. Driver writes Status = ACK | DRIVER (3)
4. Driver reads DeviceFeatures, negotiates
5. Driver writes Status = ACK | DRIVER | FEATURES_OK | DRIVER_OK (11)
6. Driver sets QueueSel, QueueNum
7. Driver writes QueueDesc/Driver/Device addresses
8. Driver writes QueueReady = 1
9. Driver submits requests via available ring
10. Driver writes QueueNotify to signal host
11. Host processes, adds to used ring, sets InterruptStatus
```

### Android Boot Configuration

```
Kernel cmdline added via BootManager:
  console=ttyS0
  androidboot.console=ttyS0
  androidboot.hardware=appex
  androidboot.selinux=permissive
  root=/dev/vda
  virtio_mmio.device=4K@0xFEB00000:2
  virtio_mmio.device=4K@0xFEB00200:1
  virtio_mmio.device=4K@0xFEB00400:3
```

---

## Como Compilar

```powershell
# Build completo
cmake --preset=debug
cmake --build build/debug

# Testes de integração
build\debug\virtio-tests.exe   # (como Administrador)

# Testes vm-manager
build\debug\vm-manager-tests.exe
```

### Build Android (AOSP 11)

```powershell
# Requer Linux ou WSL2 com ~150GB de disco
.\android-system\build\build_aosp.ps1

# Para build manual do kernel
.\android-system\build\build_kernel.ps1
```

---

## Como Preparar o Android

### Opção 1: Build AOSP completo
```bash
# Linux/WSL2
mkdir ~/aosp
cd ~/aosp
repo init -u https://android.googlesource.com/platform/manifest -b android-11.0.0_r48
repo sync -c -j$(nproc)

# Copiar configuração APPEX
cp -r /path/to/appex/device/appex device/
source build/envsetup.sh
lunch aosp_x86_64-userdebug
make -j$(nproc)

# Imagens em: out/target/product/generic_x86_64/
```

### Opção 2: Usar Docker
```bash
docker build -t appex-aosp-build -f android-system/build/Dockerfile .
docker run -it --rm -v ~/aosp:/aosp appex-aosp-build
# Dentro do container:
cd /aosp && source build/envsetup.sh && lunch aosp_x86_64-userdebug && make -j8
```

### Opção 3: Download de prebuilt
(Disponível nas releases do projeto)

---

## Como Testar o Boot

```powershell
# 1. Compilar o emulador
cmake --build build/debug

# 2. Ter as imagens Android em android-system/output/
#    (kernel, ramdisk.img, system.img, etc.)

# 3. Executar vm-manager-tests para validar WHPX
build\debug\vm-manager-tests.exe

# 4. Executar virtio-tests para validar dispositivos
build\debug\virtio-tests.exe
```

---

## Logs Esperados

### Durante boot da VM:
```
[INFO] VmManager initializing: 4 CPUs, 4096 MB RAM
[INFO] VmManager initialized
[INFO] Creating VM...
[INFO] WHPX initialized successfully
[INFO] Partition created: 4 CPUs, 4096 MB RAM
[INFO] Partition setup complete: 4 CPUs, extended exits enabled
[INFO] Virtual memory allocated: 4096 MB at GPA 0x0
[INFO] VCPU 0 created
[INFO] Virtio device 'virtio-block' at MMIO GPA 0xFEB00000 (IRQ 5)
[INFO] Virtio device 'virtio-net' at MMIO GPA 0xFEB00200 (IRQ 6)
[INFO] Virtio device 'virtio-serial' at MMIO GPA 0xFEB00400 (IRQ 7)
[INFO] VM created
```

### Durante kernel loading:
```
[INFO] Loading kernel: android-system/output/kernel
[INFO] Kernel loaded from file: android-system/output/kernel (12345678 bytes)
[INFO] bzImage loaded: setup=4 sectors, kernel=12345600 bytes at GPA 0x100000
[INFO] Page tables set up at GPA 0x9000 (identity map 0-1GB)
[INFO] Boot state ready: entry=0x100000
```

### Durante execução da VM:
```
[INFO] Starting VCPU execution...
[INFO] VCPU 0 starting execution
[VMEXIT #1] HLT at RIP=0x100005
[VMEXIT #2] HLT at RIP=0x100005
...
[INFO] [SERIAL] Booting Linux...
[INFO] [SERIAL] Freeing initrd memory: 1234K
[INFO] Console: enabling dummy console
```

---

## Testes Realizados

### Virtio Tests (5 testes)

| # | Teste | Descrição | Resultado Esperado |
|---|-------|-----------|-------------------|
| 1 | Virtio MMIO device base | Magic, Version, DeviceID, VendorID, Status register RW | Valores corretos |
| 2 | VirtioBlock image loading | Load 1MB image, capacity 2048 sectors, block size 512 | OK |
| 3 | VirtioSerial host-guest | HostWrite, DeviceID 3 (console), HasGuestData | OK |
| 4 | VirtioNet MAC config | Default MAC, custom MAC via config space, DeviceID 1 | OK |
| 5 | Virtio register protocol | Full driver init sequence: ACK→DRIVER→FEATURES→DRIVER_OK→Queue setup→Reset | Protocol steps valid |

---

## Limitações Atuais

### Virtio
- **Block**: Apenas imagem RAW (sem QCOW2, sem snapshots). Performance síncrona (sem async I/O)
- **Net**: Sem integração com TAP adapter real. Pacotes não saem do host (precisa de NAT/bridge)
- **Serial**: Apenas uma porta. Sem suporte a multiplexação
- **Interrupts**: Polling mode (guest verifica InterruptStatus). Sem injeção real de IRQ via WHPX
- **Performance**: Queues processadas sequencialmente. Sem batching de descritores

### Android Build
- **AOSP source**: Script de build preparado mas AOSP não foi baixado (requer 150GB+ de disco)
- **Kernel**: Config preparada mas kernel não compilado (requer toolchain Linux)
- **Boot real**: vm-manager preparado para carregar kernel+ramdisk mas Android não foi testado bootando (depende de imagens compiladas)

### VM-Exit Handling
- MMIO memory access: RIP advancement implementado, mas pode falhar para instruções complexas (REP prefix, etc.)
- CPUID: Valores fixos (não reflete CPU real do host)

---

## Riscos Encontrados

| Risco | Probabilidade | Impacto | Solução |
|-------|--------------|---------|---------|
| AOSP build falha sem GPU virtualizada | Alta | Médio | Build apenas system+ramdisk sem GPU HAL; usar gralloc.default |
| virtio-mmio cmdline parsing no kernel | Média | Alto | Verificar se kernel 5.10 suporta virtio_mmio.device cmdline |
| Kernel sem suporte a virtio-blk como root | Média | Crítico | Kernel config deve ter CONFIG_VIRTIO_BLK=y e CONFIG_EXT4_FS=y |
| EPT violation em loop sem RIP advance | Baixa | Crítico | HandleMemoryAccess sempre avança RIP via instructionCount |
| WHPX interrupt injection limitado | Alta | Médio | Usar polling mode como fallback; futuramente MSI via APICv |

---

## Próximos Passos (Fase 3: Render)

1. **Renderização da tela Android**
   - Implementar virtio-gpu 2D (framebuffer)
   - RenderBridge Vulkan/DX12
   - Frame pacing
   - Janela da VM (Win32/GLFW)
   - Overlay de performance

2. **Ações preparatórias**
   - Integrar render-bridge com vm-manager
   - Receber framebuffer do Android via virtio-gpu
   - Apresentar na tela via Vulkan

3. **Android System refinamento**
   - Compilar kernel custom
   - Build AOSP system image
   - Testar boot real com kernel + ramdisk
   - Validar virtio devices em funcionamento

---

## Conclusão

A Fase 2 entregou:

✅ **VirtioBlock** — Load RAW images, READ/WRITE/FLUSH/GET_ID, 512-byte sectors  
✅ **VirtioSerial** — Host↔Guest comunicação, callbacks, logging serial output  
✅ **VirtioNet** — MAC config, packet TX/RX, callback de pacotes  
✅ **VirtioMmioDevice** — Base class completa com spec virtio 1.0  
✅ **MMIO transport** — EPT violation → VmExitHandler → dispatch, RIP advance  
✅ **VmManager integrado** — Cria 3 virtio devices, registra MMIO ranges  
✅ **Android config** — build.prop, init.rc, device.mk, fstab, kernel.config  
✅ **Build scripts** — AOSP build, kernel build, Dockerfile  
✅ **Testes** — 5 testes de integração virtio (protocolo, devices)  
✅ **Documentação** — FASE_2_RESULTADO.md  
✅ **Sem QEMU, VNC, ADB input, VirtualBox, screencap**  

**Pronto para Fase 3: Render — implementação do pipeline de renderização Vulkan/DX12 com virtio-gpu.**
