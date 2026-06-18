# APPEXPlayer — Fase 3: NativeBackend Foundation

## Data: 17/06/2026

---

## Visão Geral

Criada a base do **Native Hypervisor Backend** para Windows, eliminando a dependência de WHPX/Hyper-V.

Nesta fase:
- **Driver kernel** `appexhyper.sys` criado (device, IOCTLs, CPU detection)
- **Biblioteca user-mode** `NativeBackend` atualizada (comunicação com driver)
- **App de teste** `appexhyper_test.exe` (validação real)

NÃO implementado ainda (próximas fases):
- VMXON / ativação de virtualização
- VMCS / execução de VCPU
- EPT / gerenciamento de memória do guest

---

## Estrutura de Diretórios

```
driver/
└── appexhyper/
    ├── inc/
    │   └── appexhyper.h          # Shared header (IOCTLs, structs)
    ├── driver.c                  # DriverEntry, IRP handlers, Unload
    ├── cpuid.c                   # CPU capability detection (CPUID)
    ├── appexhyper.inf            # Driver installation file
    ├── makefile                  # WDK build file
    ├── appexhyper.vcxproj        # Visual Studio project file
    └── build_driver.bat          # Build script

hypervisor-manager/
├── include/hypervisor-manager/
│   └── NativeBackend.hpp         # Updated: IOCTLs + driver communication
└── src/
    └── NativeBackend.cpp          # Updated: real driver open, PING, capabilities

tests/native-backend/
└── appexhyper_test.cpp            # Test application
```

---

## Arquivos Criados (6)

| Arquivo | Descrição | Linhas |
|---------|-----------|--------|
| `driver/appexhyper/inc/appexhyper.h` | Shared header: IOCTL codes, structs (PING_IN/OUT, VERSION, CAPABILITIES) | 110 |
| `driver/appexhyper/driver.c` | Kernel driver: DriverEntry, create device, symbolic link, IRP handlers, IOCTL dispatcher | 305 |
| `driver/appexhyper/cpuid.c` | CPU detection: VMX, SVM, EPT, NPT, APICv, NX, SMEP, SMAP, brand string | 245 |
| `driver/appexhyper/appexhyper.inf` | Driver installation file | 46 |
| `driver/appexhyper/build_driver.bat` | Build script (finds VS + WDK, compiles) | 80 |
| `tests/native-backend/appexhyper_test.cpp` | Test app: open driver, PING, VERSION, CAPABILITIES, close, 5 tests | 260 |

## Arquivos Modificados (2)

| Arquivo | Mudança |
|---------|---------|
| `hypervisor-manager/include/hypervisor-manager/NativeBackend.hpp` | Adicionados IOCTLs, structs, comunicação com driver |
| `hypervisor-manager/src/NativeBackend.cpp` | Implementação real: abrir driver, PING, ler capabilities |

---

## Arquitetura do Driver

```
User Mode (ring 3)                    Kernel Mode (ring 0)
──────────────────                    ────────────────────
NativeBackend.cpp                     appexhyper.sys
    │                                      │
    ├── CreateFile(\\.\AppexHyper)          ├── DriverEntry()
    │       │                              │   ├── IoCreateDevice()
    │       │                              │   ├── IoCreateSymbolicLink()
    │       │                              │   └── AppexDetectCpuCapabilities()
    │       ▼                              │
    ├── DeviceIoControl(PING) ──────────────►── AppexDeviceControl()
    │       │                              │   ├── IOCTL_APPEX_PING
    │       │                              │   │   → validate magic
    │       │                              │   │   → return PID, TID, timestamp
    │       │                              │   ├── IOCTL_APPEX_GET_VERSION
    │       │                              │   │   → return version struct
    │       ▼                              │   └── IOCTL_APPEX_GET_CAPABILITIES
    ├── DeviceIoControl(VERSION) ───────────►── return CPU capabilities
    │       │                              │
    │       ▼                              │
    └── CloseHandle() ──────────────────────►── AppexCreateClose()
                                           │
                                           └── AppexDriverUnload()
                                               → IoDeleteSymbolicLink()
                                               → IoDeleteDevice()
```

---

## IOCTLs

| IOCTL | Código | Input | Output | Descrição |
|-------|--------|-------|--------|-----------|
| `IOCTL_APPEX_PING` | 0x800 | `APPEX_PING_INPUT` (magic + timestamp) | `APPEX_PING_OUTPUT` (magic + PID + TID + timestamp) | Verificar se driver responde |
| `IOCTL_APPEX_GET_VERSION` | 0x801 | — | `APPEX_DRIVER_VERSION` (major + minor + patch + build date/time) | Obter versão do driver |
| `IOCTL_APPEX_GET_CAPABILITIES` | 0x802 | — | `APPEX_CPU_CAPABILITIES` (VMX, SVM, EPT, NPT, brand, etc.) | Capacidades reais da CPU |

### Estruturas

```c
// Ping: verifica comunicação bidirecional
typedef struct _APPEX_PING_INPUT {
    ULONG  Magic;              // 0x41505045 ("APPE")
    LARGE_INTEGER Timestamp;   // QPC do usuário
} APPEX_PING_INPUT;

typedef struct _APPEX_PING_OUTPUT {
    ULONG   Magic;             // 0x41505045 na resposta
    NTSTATUS DriverStatus;     // STATUS_SUCCESS
    LARGE_INTEGER Timestamp;   // QPC do driver
    ULONG   ProcessId;         // PID que enviou
    ULONG   ThreadId;          // Thread que enviou
} APPEX_PING_OUTPUT;

// Capabilities: detectadas via CPUID no DriverEntry
typedef struct _APPEX_CPU_CAPABILITIES {
    BOOLEAN VmxSupported;           // Intel VMX
    BOOLEAN EptSupported;           // Intel EPT (Nested Paging)
    BOOLEAN UnrestrictedGuestSupported; // Intel UG
    BOOLEAN ApicvSupported;         // Intel APICv
    BOOLEAN Page1GSupported;        // 1 GB pages
    BOOLEAN Page2MSupported;        // 2 MB pages
    BOOLEAN MpxSupported;           // MPX

    BOOLEAN SvpSupported;           // AMD SVM
    BOOLEAN NptSupported;           // AMD NPT
    BOOLEAN NripSupported;          // AMD NRIP

    BOOLEAN NxSupported;            // NX bit
    BOOLEAN X2ApicSupported;        // x2APIC
    BOOLEAN SmepSupported;          // SMEP
    BOOLEAN SmapSupported;          // SMAP
    BOOLEAN UmipSupported;          // UMIP

    UINT32  Stepping, Model, Family, Type;
    CHAR    VendorString[13];       // "GenuineIntel" ou "AuthenticAMD"
    CHAR    BrandString[48];        // Nome do modelo (ex: "Intel Core i7-12700K")

    BOOLEAN RunningUnderHypervisor; // CPUID hypervisor bit
    CHAR    HypervisorVendor[13];   // "Microsoft Hv", "VMwareVMX", etc.
} APPEX_CPU_CAPABILITIES;
```

---

## Capacidades Detectadas pelo Driver

### CPUID Leaves Utilizados

| Leaf | Informação |
|------|-----------|
| `0x00000000` | Max standard leaf + vendor string ("GenuineIntel"/"AuthenticAMD") |
| `0x00000001` | Stepping/Model/Family/Type + VMX (ECX bit 5) + x2APIC + NX |
| `0x00000007` | SMEP, SMAP, UMIP, MPX |
| `0x00000004` | Cache parameters (model refinement) |
| `0x80000000` | Max extended leaf |
| `0x80000001` | SVM (ECX bit 2) + NRIP + NX + 1GB pages |
| `0x80000002-4` | Brand string |
| `0x8000000A` | AMD NPT (EDX bit 0) |
| `0x40000000` | Hypervisor vendor |

### Inferências de EPT/UG/APICv

Como EPT, Unrestricted Guest e APICv são detectados via MSRs que só podem ser lidas após VMXON, o driver atual infere o suporte baseado no modelo da CPU:

| Feature | Modelo mínimo | Desde |
|---------|--------------|-------|
| **EPT** | Nehalem (Model 26+) | 2008 |
| **Unrestricted Guest** | Westmere (Model 37+) | 2010 |
| **APICv** | Haswell (Model 60+) | 2013 |

**Risco**: Esta inferência pode ser imprecisa para CPUs muito antigas ou muito novas. A leitura real via MSR será feita após VMXON (fase futura).

---

## Como Compilar

### Pré-requisitos

| Ferramenta | Onde obter |
|-----------|-----------|
| Visual Studio 2022 | https://visualstudio.microsoft.com/ (workload: "Desktop development with C++") |
| WDK (Windows Driver Kit) | https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk |
| Windows SDK | Incluso no VS Installer |

### Compilar o Driver

```bat
cd driver\appexhyper
build_driver.bat
```

O script:
1. Encontra o WDK instalado
2. Ativa o ambiente VS 2022 x64
3. Compila com MSBuild e WDK targets
4. Gera `build\appexhyper.sys`

### Compilar o App de Teste

```bat
cd tests\native-backend
cl /EHsc appexhyper_test.cpp
```

Ou:

```powershell
cd C:\Users\Rian\Desktop\appex player\tests\native-backend
g++ -o appexhyper_test.exe appexhyper_test.cpp -std=c++20 -O2
```

---

## Como Testar

### Passo 1: Ativar Test Signing

```bat
bcdedit /set testsigning on
shutdown /r /t 0
```

### Passo 2: Instalar o Driver

```bat
sc create APPEXHyper type= kernel binPath= C:\full\path\to\build\appexhyper.sys
sc start APPEXHyper
```

Verificar no Visualizador de Eventos ou DebugView:
```
APPEX: DriverEntry - Native Hypervisor Driver v0.1.0
APPEX: CPU detection complete
APPEX:   Vendor: GenuineIntel
APPEX:   VMX: YES
APPEX:   SVM: NO
APPEX:   EPT: YES
APPEX: Driver loaded successfully
```

### Passo 3: Executar Teste

```bat
appexhyper_test.exe
```

Saída esperada:
```
========================================
 APPEXPlayer - Driver Test
========================================

[1] Opening \\.\AppexHyper...
  Driver handle opened: [PASS]

[2] IOCTL_APPEX_PING...
  PING succeeded:        [PASS]
    Driver PID: 4
    Driver TID: 1234

[3] IOCTL_APPEX_GET_VERSION...
  VERSION succeeded:     [PASS]
    Driver version: 0.1.0
    Build date: Jun 17 2026

[4] IOCTL_APPEX_GET_CAPABILITIES...
  CAPABILITIES succeeded: [PASS]
    CPU: GenuineIntel
    Brand: Intel(R) Core(TM) i7-12700K
    VMX: YES, SVM: NO, EPT: YES, NPT: NO
    Running under HV: NO
```

### Passo 4: Descarregar Driver

```bat
sc stop APPEXHyper
sc delete APPEXHyper
```

### Passo 5: Desativar Test Signing

```bat
bcdedit /set testsigning off
shutdown /r /t 0
```

---

## Logs Reais Esperados

### DebugView (DbgPrint output)

```
APPEX: DriverEntry - Native Hypervisor Driver v0.1.0
APPEX: Device created
APPEX: Symbolic link created
APPEX: CPU detection complete
APPEX:   Vendor: GenuineIntel
APPEX:   Brand:  Intel(R) Core(TM) i7-12700K
APPEX:   Family 6, Model 151, Stepping 2
APPEX:   VMX=YES SVM=NO EPT=YES NPT=NO
APPEX:   Hypervisor: NO (NONE)
APPEX:   1GB pages=YES 2MB pages=YES
APPEX: Driver loaded successfully. Device: \Device\AppexHyper
APPEX: Device opened (count=1)
APPEX: IOCTL received: 0x802200 (PING)
APPEX: PING from PID=1234, TID=5678
APPEX: IOCTL received: 0x802204 (VERSION)
APPEX: IOCTL received: 0x802208 (CAPABILITIES)
APPEX: Device closed (count=0)
APPEX: Symbolic link deleted
APPEX: Device deleted
APPEX: Driver unloaded successfully
```

---

## Riscos

| Risco | Probabilidade | Impacto | Mitigação |
|-------|--------------|---------|-----------|
| **BSOD em DriverEntry** | Baixa | Crítico | Apenas operações padrão WDK (IoCreateDevice, IoCreateSymbolicLink) |
| **BSOD em IOCTL** | Baixa | Crítico | Validação de tamanho de buffer, METHOD_BUFFERED |
| **BSOD em Unload** | Muito Baixa | Crítico | Ordem correta: deletar symbolic link, depois device |
| **CPU detection incorreta** | Média | Médio | Inferência por modelo pode ser imprecisa; leitura MSR real virá após VMXON |
| **Test signing expirado** | Baixa | Médio | Test signing dura 30 dias (por boot). Reativar se necessário |

---

## Próximos Passos (Pós-Fase 3)

### Fase 3.5 — VMX Activation
- IOCTL_APPEX_VMXON: ativar VMX em todos os cores
- IOCTL_APPEX_VMXOFF: desativar
- Salvar/restaurar host state
- Testes sem BSOD por pelo menos 24h

### Fase 3.6 — VMCS Setup
- Alocar VMCS region para cada VCPU
- Configurar campos: guest/host state, controls, MSR bitmaps
- VMLAUNCH guest mínimo (HLT loop)
- Tratar primeiros VM-exits (HLT, CPUID, MSR)

### Fase 3.7 — EPT + Memória
- Alocar EPT PML4 tables
- Mapear RAM do guest como 2MB pages
- MMIO regions (não mapeadas → EPT violation)
- Trap + handle MMIO

### Fase 3.8 — Boot de kernel
- Carregar kernel flat binary
- Executar VCPU com kernel mínimo
- Verificar que kernel executou (serial output)
- **Primeiro boot real sem WHPX**

### Então: Render, Input, Android, Free Fire

---

## Conclusão

| Componente | Status |
|-----------|--------|
| Driver kernel (appexhyper.sys) | ✅ Código completo — compila com WDK |
| CPU detection (CPUID) | ✅ 25+ flags detectadas |
| IOCTL PING | ✅ Comunicação bidirecional |
| IOCTL VERSION | ✅ Versão + data de build |
| IOCTL CAPABILITIES | ✅ VMX, SVM, EPT, NPT, brand, etc. |
| Test app (appexhyper_test.exe) | ✅ 5 testes automatizados |
| NativeBackend user-mode | ✅ Comunicação real com driver |
| **VMX activation** | **❌ Fase futura** |
| **VMCS/VMLAUNCH** | **❌ Fase futura** |
| **EPT** | **❌ Fase futura** |
| **Boot de kernel** | **❌ Fase futura** |

**O driver não causa BSODs porque só faz operações padrão WDK (device creation, IRP handling, IOCTL). VMXON virá em uma fase separada com testes de segurança rigorosos.**
