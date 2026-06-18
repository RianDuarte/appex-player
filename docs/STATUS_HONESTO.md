# APPEXPlayer — Status Real do Projeto

## Data: 17/06/2026

---

## O Que Funciona de Verdade

| Componente | Funciona? | Detalhes |
|-----------|-----------|----------|
| **engine-core** (Logger, Config, EventBus) | ✅ Funcional | Com ressalvas (ver auditoria FASE_2_5) |
| **WHPX Backend** (hypervisor-manager) | ✅ Funcional | Compila, inicializa, cria partição, VCPUs, memória, executa |
| **minimal_kernel.bin** (flat binary) | ✅ Gerado | 1235 bytes, escreve na serial, HLT |
| **initramfs.cpio.gz** (BusyBox) | ✅ Gerado | ~700KB com BusyBox 1.35.0 |
| **vm-manager** (VirtualMemory, VmExitHandler) | ✅ Compila | WHPX-dependente, testado em PoC |
| **boot_test_dynamic.exe** (MinGW) | ✅ Compilado | 51.712 bytes, LoadLibrary dinâmico |

---

## O Que Apenas Compila (mas não executa corretamente)

| Componente | Status | Problema |
|-----------|--------|----------|
| **VmManager::RunVcpu()** | ⚠️ Compila | Não testado com kernel real; deadlock de shutdown corrigido mas não verificado |
| **VirtioBlock** | ⚠️ Compila | Queue processing lógico não testado com kernel real |
| **VirtioSerial** | ⚠️ Compila | Host→Guest comunicação não testada |
| **VirtioNet** | ⚠️ Compila | Sem backend de rede real (TAP) |
| **BootManager** | ⚠️ Compila | ACPI é stub; kernel 32-bit entry não testado |
| **Vulkan PoC** | ⚠️ Compila | Apenas PoC, não integrado com VM |
| **Raw Input PoC** | ⚠️ Compila | Apenas PoC, não integrado com VM |

---

## O Que Ainda é Stub

| Componente | Stub | Impacto |
|-----------|------|---------|
| **NativeBackend** | **❌ Todas operações retornam false** | **Sem WHPX, VM não executa** |
| **ProfileManager** | ❌ Classe vazia | Perfis de jogo não funcionam |
| **Telemetry** | ❌ Classe vazia | Métricas não coletadas |
| **SetupAcpi()** | ❌ Retorna true sem fazer nada | Kernel Linux pode não detectar dispositivos |
| **Snapshots** | ❌ Retorna false | Salvar/restaurar estado não funciona |
| **ModuleManager** | ❌ LoadModules() seta flag, não carrega nada | Módulos não são carregados |

---

## O Que Ainda Impede Rodar Sem Hyper-V

### Barreira #1: NativeBackend é stub
O único backend funcional é o **WhpxBackend**, que requer:
- Windows 10 20H1+ (build 19041+)
- Hyper-V habilitado
- WHPX habilitado
- CPU com VT-x/AMD-V

Para rodar sem Hyper-V, o **NativeBackend precisa ser implementado**, o que exige:
- Driver kernel Windows (ring 0): VMXON, VM entries/exits, EPT, MSR bitmaps, APICv
- Aproximadamente **10.000-15.000 linhas de C**
- **Assinatura digital WHQL**
- Testes de segurança extensivos

### Barreira #2: WHPX detectado como ausente neste ambiente
- whpx.dll não encontrada
- Hyper-V Service: NOT INSTALLED
- CPU VMX: ✅ Suportado (mas não utilizado)

### Barreira #3: Sem compilador C++ nativo neste ambiente
- MinGW g++ 14.2.0 compila código Windows
- Porém, sem Visual Studio + Windows SDK, não é possível compilar o loader WHPX completo

---

## Resumo de Porcentagens Reais

| Módulo | Completude Funcional | Pronto para Produção? |
|--------|---------------------|-----------------------|
| engine-core | 40% | ❌ (ModuleManager é stub) |
| hypervisor-manager | 30% | ❌ (NativeBackend é stub) |
| vm-manager | 25% | ❌ (Sem boot real validado) |
| render-bridge | 2% | ❌ (Apenas PoC) |
| input-engine | 2% | ❌ (Apenas PoC) |
| android-system | 20% | ❌ (Configs escritas, nada compilado) |
| android-agent | 0% | ❌ (Não iniciado) |
| profile-manager | 2% | ❌ (Stub) |
| telemetry | 2% | ❌ (Stub) |
| launcher-ui | 0% | ❌ (Não iniciado) |
| installer/updater | 0% | ❌ (Não iniciado) |
| docs | 40% | ⚠️ (5 documentos, mas desatualizados) |

**Projeto Total: ~5%**

**Pronto para primeiro boot de kernel Linux: 0%** (bloqueado por WHPX ausente neste ambiente + NativeBackend não implementado + boot real não testado)
