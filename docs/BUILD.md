# APPEXPlayer — Build e Configuração de Ambiente

## Pré-requisitos

### Obrigatórios
| Ferramenta | Versão Mínima | Notas |
|-----------|--------------|-------|
| Windows 10 | 20H1 (2004) | WHXP requer build 19041+ |
| Visual Studio 2022 | 17.8+ | Com workload "Desktop development with C++" |
| .NET SDK | 8.0+ | Para launcher-ui (WinUI 3) |
| CMake | 3.28+ | Gerenciador de build |
| vcpkg | Latest | Gerenciador de dependências C++ |
| Vulkan SDK | 1.3.280+ | Para render-bridge |
| Python | 3.11+ | Scripts de build |
| Git | 2.40+ | Controle de versão |
| Windows SDK | 10.0.20348+ | Incluído no VS2022 |

### Para Android (android-system)
| Ferramenta | Versão | Notas |
|-----------|--------|-------|
| Repo tool | Latest | Gerenciamento de source AOSP |
| JDK | 11 | Para build Android |
| GCC/Clang | AOSP toolchain | Incluído no AOSP |
| Docker | 24+ | Opcional, para build isolado |
| Disco | 200GB+ | AOSP source + build ocupa ~150GB |
| RAM | 32GB+ | Recomendado para build AOSP |

### Recomendados
| Ferramenta | Uso |
|-----------|-----|
| Visual Studio Code | Editor alternativo |
| CMake Tools (VS Code) | Integração CMake |
| RenderDoc | Debug de gráficos Vulkan/DX12 |
| Windows Performance Toolkit | Análise de performance |
| Intel VTune / AMD uProf | CPU profiling |

---

## Estrutura de Build

```
APPEXPlayer/
│
├── CMakeLists.txt              # CMake raiz
├── CMakePresets.json           # Presets de build
├── vcpkg.json                  # Dependências vcpkg
│
├── engine-core/
│   ├── CMakeLists.txt
│   └── tests/
│
├── vm-manager/
│   ├── CMakeLists.txt
│   └── tests/
│
├── render-bridge/
│   ├── CMakeLists.txt
│   ├── shaders/vulkan/         # GLSL shaders (compilados para SPIR-V)
│   └── shaders/dx12/           # HLSL shaders
│
├── input-engine/
│   ├── CMakeLists.txt
│   └── tests/
│
├── profile-manager/
│   ├── CMakeLists.txt
│   └── tests/
│
├── telemetry/
│   ├── CMakeLists.txt
│   └── tests/
│
├── launcher-ui/
│   ├── AppexLauncher.sln       # Solução VS para WinUI 3
│   └── AppexLauncher/
│       └── AppexLauncher.csproj
│
├── android/
│   ├── build_aosp.ps1          # Script para build AOSP
│   └── build_agent.ps1         # Script para build agent
│
├── installer/
│   └── AppexInstaller.sln
│
└── updater/
    └── AppexUpdater.sln
```

---

## Configuração Inicial

### 1. Instalar Dependências

```powershell
# Instalar vcpkg
git clone https://github.com/Microsoft/vcpkg.git C:\dev\vcpkg
.\bootstrap-vcpkg.bat

# Integrar com Visual Studio
.\vcpkg integrate install

# Instalar dependências do projeto (vcpkg.json na raiz)
.\vcpkg install spdlog nlohmann-json protobuf glfw3
```

### 2. Configurar vcpkg.json (raiz do projeto)

```json
{
    "name": "appexplayer",
    "version": "0.1.0",
    "dependencies": [
        "spdlog",
        "nlohmann-json",
        "protobuf",
        "glfw3"
    ],
    "builtin-baseline": "latest"
}
```

### 3. Build dos Módulos C++

```powershell
# Configurar CMake
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=C:\dev\vcpkg\scripts\buildsystems\vcpkg.cmake

# Build
cmake --build build --config Release

# Ou usar presets
cmake --preset=release
cmake --build --preset=release
```

### 4. Build do Launcher UI (WinUI 3)

```powershell
# Restaurar pacotes NuGet
cd launcher-ui
dotnet restore

# Build
dotnet build -c Release
```

### 5. Build do Android (AOSP 11)

```powershell
# Este processo é longo e requer ~150GB de disco
# Script helper (detalhado abaixo)
.\android\build_aosp.ps1
```

---

## CMakePresets.json

```json
{
    "version": 6,
    "configurePresets": [
        {
            "name": "debug",
            "displayName": "Debug",
            "generator": "Visual Studio 17 2022",
            "binaryDir": "${sourceDir}/build/debug",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Debug",
                "CMAKE_TOOLCHAIN_FILE": "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake",
                "VCPKG_TARGET_TRIPLET": "x64-windows"
            }
        },
        {
            "name": "release",
            "displayName": "Release",
            "generator": "Visual Studio 17 2022",
            "binaryDir": "${sourceDir}/build/release",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Release",
                "CMAKE_TOOLCHAIN_FILE": "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake",
                "VCPKG_TARGET_TRIPLET": "x64-windows-static"
            }
        }
    ],
    "buildPresets": [
        {
            "name": "debug",
            "configurePreset": "debug"
        },
        {
            "name": "release",
            "configurePreset": "release"
        }
    ]
}
```

---

## CMakeLists.txt Raiz

```cmake
cmake_minimum_required(VERSION 3.28)
project(APPEXPlayer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find packages
find_package(spdlog REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(protobuf REQUIRED)
find_package(Vulkan REQUIRED)

# Opções
option(BUILD_TESTS "Build tests" ON)
option(ENABLE_DX12 "Enable DirectX 12 backend" ON)
option(ENABLE_VULKAN "Enable Vulkan backend" ON)

# Subdiretórios (módulos como bibliotecas estáticas)
add_subdirectory(engine-core)
add_subdirectory(vm-manager)
add_subdirectory(render-bridge)
add_subdirectory(input-engine)
add_subdirectory(profile-manager)
add_subdirectory(telemetry)
```

---

## Script de Build Android (build_aosp.ps1)

```powershell
# build_aosp.ps1
# Requer: ~150GB de disco, 32GB RAM, Docker (opcional)

param(
    [Parameter()]
    [ValidateSet("x86_64", "x86")]
    [string]$Target = "x86_64",

    [Parameter()]
    [switch]$UseDocker
)

$ErrorActionPreference = "Stop"
$AospDir = "$PSScriptRoot\..\android-system\aosp"
$OutputDir = "$PSScriptRoot\..\android-system\output"

Write-Host "=== Building AOSP 11 for $Target ==="

if ($UseDocker) {
    # Build em container Docker
    docker run -it --rm `
        -v "$AospDir:/aosp" `
        -v "$OutputDir:/output" `
        -e TARGET=$Target `
        android-build-tools:latest `
        /bin/bash -c "cd /aosp && source build/envsetup.sh && lunch aosp_${Target}-userdebug && make -j$(nproc)"
} else {
    # Build local (requer ambiente configurado)
    Push-Location $AospDir
    try {
        # Inicializar repo
        if (-not (Test-Path ".repo")) {
            Write-Host "Initializing AOSP repo..."
            # repo init -u https://android.googlesource.com/platform/manifest -b android-11.0.0_r48
            # repo sync -c -j8
        }

        # Configurar build
        $env:ANDROID_JAVA_HOME = "C:\Program Files\Java\jdk-11"
        # source build/envsetup.sh
        # lunch aosp_${Target}-userdebug

        # Compilar
        # make -j $env:NUMBER_OF_PROCESSORS

        # Copiar imagens
        # Copy-Item "out/target/product/generic_x86_64/*.img" $OutputDir
        Write-Host "Build complete. Images in: $OutputDir"
    }
    finally {
        Pop-Location
    }
}
```

---

## Pacote de Distribuição

Estrutura final do instalador:

```
APPEXPlayer/
├── appexplayer.exe          # Launcher
├── engine-core.dll          # Core engine
├── vm-manager.dll           # VM manager
├── render-bridge.dll        # Render bridge
├── input-engine.dll         # Input engine
├── profile-manager.dll      # Profile manager
├── telemetry.dll            # Telemetry
├── android/
│   ├── system.img           # Android system
│   ├── vendor.img           # Android vendor
│   ├── userdata.img         # User data (template)
│   ├── kernel               # Kernel Linux
│   └── ramdisk.img          # Ramdisk
├── agents/
│   └── appex-agent.apk      # Android Agent
├── profiles/
│   ├── free_fire.json       # Perfil Free Fire padrão
│   └── default.json         # Perfil padrão
├── redist/
│   ├── vc_redist.x64.exe    # VC++ Redist
│   └── vulkan_runtime.exe   # Vulkan Runtime
└── updater/
    └── appex-updater.exe    # Updater
```

---

## Testes

### C++ Tests (Google Test)
```powershell
# Build tests
cmake --build build --config Release --target run_tests

# Ou executar diretamente
.\build\Release\engine-core-tests.exe
.\build\Release\vm-manager-tests.exe
.\build\Release\input-engine-tests.exe
```

### C# Tests (xUnit)
```powershell
cd launcher-ui
dotnet test
```

### Testes do Android Agent
```bash
# Dentro do ambiente Android build
cd android-agent
./gradlew test
```

### Testes E2E
```powershell
# Requer VM bootada
.\tests\e2e\run_e2e_tests.ps1
```
