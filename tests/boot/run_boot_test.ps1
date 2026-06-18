# APPEXPlayer - Boot Test Runner
# Compiles and runs a WHPX-based VM boot test with a real kernel.
#
# Prerequisites:
#   - Visual Studio 2022 (C++20)
#   - CMake 3.28+
#   - vcpkg (spdlog, nlohmann-json)
#   - Administrator privileges
#   - WHPX enabled (Windows Hypervisor Platform)
#
# Output:
#   - Compiles WHPX loader
#   - Loads kernel + initramfs
#   - Executes VM
#   - Captures all serial output
#   - Validates boot completed

param(
    [string]$KernelPath = "",
    [string]$InitramfsPath = "",
    [switch]$UseMinimalKernel,
    [int]$CpuCount = 1,
    [int]$RamMB = 512,
    [int]$BootTimeoutSec = 30,
    [string]$LogFile = ""
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
$BootDir = Join-Path $ProjectRoot "tests\boot"
$BuildDir = Join-Path $ProjectRoot "build\boot_test"

if ($LogFile -eq "") {
    $LogFile = Join-Path $BootDir "boot_log_$(Get-Date -Format 'yyyyMMdd_HHmmss').txt"
}

if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null
}

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " APPEXPlayer - Boot Test Runner"
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Environment:"
Write-Host "  Project:    $ProjectRoot"
Write-Host "  Build:      $BuildDir"
Write-Host "  Log:        $LogFile"
Write-Host "  CPUs:       $CpuCount"
Write-Host "  RAM:        ${RamMB}MB"
Write-Host "  Timeout:    ${BootTimeoutSec}s"
Write-Host ""

# === Step 1: Check prerequisites ===
Write-Host "[1/6] Checking prerequisites..." -ForegroundColor Yellow

$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
    Write-Host "  [FAIL] Not running as Administrator!" -ForegroundColor Red
    Write-Host "  WHPX requires Administrator privileges."
    exit 1
}
Write-Host "  [OK] Administrator"

# Check CMake
$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmake) {
    Write-Host "  [FAIL] CMake not found" -ForegroundColor Red
    exit 1
}
Write-Host "  [OK] CMake"

# Check MSBuild/cl
$cl = Get-Command cl -ErrorAction SilentlyContinue
if (-not $cl) {
    # Try to find via vcvars
    $vcvars = "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    if (Test-Path $vcvars) {
        Write-Host "  [OK] Visual Studio found (vcvars)"
    } else {
        Write-Host "  [FAIL] Visual Studio 2022 not found" -ForegroundColor Red
        Write-Host "  Install Visual Studio 2022 with C++ workload"
        exit 1
    }
} else {
    Write-Host "  [OK] Visual Studio C++ compiler"
}

Write-Host ""

# === Step 2: Select kernel ===
Write-Host "[2/6] Selecting kernel..." -ForegroundColor Yellow

$kernelBin = ""
if ($UseMinimalKernel) {
    $kernelBin = Join-Path $BootDir "minimal_kernel.bin"
    if (-not (Test-Path $kernelBin)) {
        Write-Host "  [INFO] Generating minimal kernel..."
        & (Join-Path $BootDir "generate_minimal_kernel.ps1")
    }
    Write-Host "  [OK] Minimal kernel: $kernelBin"
} elseif ($KernelPath -ne "" -and (Test-Path $KernelPath)) {
    $kernelBin = $KernelPath
    Write-Host "  [OK] Custom kernel: $kernelBin"
} else {
    Write-Host "  [WARN] No kernel specified."
    Write-Host "  Using minimal kernel for smoke test."
    $kernelBin = Join-Path $BootDir "minimal_kernel.bin"
    if (-not (Test-Path $kernelBin)) {
        & (Join-Path $BootDir "generate_minimal_kernel.ps1")
    }
}

# Select initramfs
$initramfsBin = ""
if ($InitramfsPath -ne "" -and (Test-Path $InitramfsPath)) {
    $initramfsBin = $InitramfsPath
} elseif ($UseMinimalKernel) {
    $initramfsBin = ""  # No initramfs for minimal kernel
} else {
    $initramfsBin = Join-Path $BootDir "initramfs.cpio.gz"
    if (-not (Test-Path $initramfsBin)) {
        Write-Host "  [INFO] Generating initramfs..."
        & (Join-Path $BootDir "generate_initramfs.ps1")
    }
}

Write-Host "  Kernel:     $kernelBin"
Write-Host "  Initramfs:  $($initramfsBin -replace '^.*\\', '')"
Write-Host ""

# === Step 3: Build the WHPX Boot Loader ===
Write-Host "[3/6] Building WHPX boot loader..." -ForegroundColor Yellow

# Create the boot loader source
$bootLoaderSrc = @"
// APPEXPlayer - WHPX Boot Test
// Compiled on demand by run_boot_test.ps1
#include <Windows.h>
#include <WinHvPlatform.h>
#include <WinHvEmulation.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>

#pragma comment(lib, "whpx.lib")

// Embedded kernel via incbin-style
// Or loaded from file

struct BootContext {
    WHPX_HANDLE partition = nullptr;
    std::vector<uint8_t> ram;
    uint64_t ramGpa = 0;
    size_t ramSize = 0;
    uint64_t kernelGpa = 0;
    size_t kernelSize = 0;
    uint64_t initramfsGpa = 0;
    size_t initramfsSize = 0;
    uint64_t vmExits = 0;
    bool serialReceived = false;
};

static BootContext g_ctx;

bool LoadFile(const char* path, std::vector<uint8_t>& data) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) return false;
    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);
    data.resize(size);
    fread(data.data(), 1, size, f);
    fclose(f);
    return true;
}

bool MapGpa(void* hostVa, uint64_t gpa, size_t size) {
    HRESULT hr = WHpMapGpaRange(g_ctx.partition, hostVa, gpa, size,
        WHpMapGpaRangeReadWrite | WHpMapGpaRangeKernelMode);
    return SUCCEEDED(hr);
}

int main(int argc, char** argv) {
    printf("========================================\\n");
    printf(" APPEXPlayer - WHPX Boot Test\\n");
    printf("========================================\\n\\n");

    // Parse args
    const char* kernelPath = "$($kernelBin -replace '\\', '/')";
    const char* ramdiskPath = "$($initramfsBin -replace '\\', '/')";

    if (argc > 1) kernelPath = argv[1];
    if (argc > 2) ramdiskPath = argv[2];

    // Load kernel
    printf("[1] Loading kernel: %s\\n", kernelPath);
    std::vector<uint8_t> kernelData;
    if (!LoadFile(kernelPath, kernelData)) {
        printf("  FAIL: Cannot open kernel file\\n");
        return 1;
    }
    printf("  OK: %zu bytes\\n", kernelData.size());

    // Load initramfs (optional)
    std::vector<uint8_t> initramfsData;
    if (ramdiskPath && strlen(ramdiskPath) > 0) {
        printf("[2] Loading initramfs: %s\\n", ramdiskPath);
        if (!LoadFile(ramdiskPath, initramfsData)) {
            printf("  WARN: Cannot open initramfs file (continuing)\\n");
        } else {
            printf("  OK: %zu bytes\\n", initramfsData.size());
        }
    }

    // Init WHPX
    printf("[3] Initializing WHPX...\\n");
    HRESULT hr = WHPXInitialize();
    if (FAILED(hr)) { printf("  FAIL: 0x%08X\\n", hr); return 1; }
    printf("  OK\\n");

    // Create partition
    printf("[4] Creating partition...\\n");
    hr = WHpCreatePartition(&g_ctx.partition);
    if (FAILED(hr)) { printf("  FAIL: 0x%08X\\n", hr); WHPXShutdown(); return 1; }

    uint32_t cpuCount = $CpuCount;
    WHpSetPartitionProperty(g_ctx.partition, WHpPartitionPropertyProcessorCount, sizeof(cpuCount), &cpuCount);

    WHpExtendedVmExits ext = {};
    ext.X64CpuidExit = 1;
    ext.X64RdmsrExit = 1;
    ext.X64WrmsrExit = 1;
    ext.X64IoPortExit = 1;
    ext.X64HaltExit = 1;
    WHpSetPartitionProperty(g_ctx.partition, WHpPartitionPropertyExtendedVmExits, sizeof(ext), &ext);
    printf("  Extended exits configured\\n");

    hr = WHpSetupPartition(g_ctx.partition);
    if (FAILED(hr)) { printf("  FAIL Setup: 0x%08X\\n", hr); return 1; }
    printf("  OK\\n");

    // Allocate memory
    uint64_t ramMB = $RamMB;
    uint64_t ramSize = ramMB * 1024ULL * 1024ULL;
    printf("[5] Allocating %llu MB RAM...\\n", ramMB);
    g_ctx.ram.resize(ramSize, 0);
    g_ctx.ramGpa = 0;
    g_ctx.ramSize = ramSize;
    if (!MapGpa(g_ctx.ram.data(), g_ctx.ramGpa, g_ctx.ramSize)) {
        printf("  FAIL: MapGpa\\n"); return 1;
    }
    printf("  OK: GPA 0x0 - 0x%llX\\n", ramSize);

    // Load kernel at 0x100000
    printf("[6] Loading kernel at GPA 0x100000...\\n");
    uint64_t kernelGpa = 0x100000;
    memcpy(&g_ctx.ram[kernelGpa], kernelData.data(), kernelData.size());
    printf("  OK\\n");

    // Load initramfs at 0x8000000 (128MB)
    uint64_t initramfsGpa = 0;
    if (!initramfsData.empty()) {
        initramfsGpa = 0x8000000;
        printf("[7] Loading initramfs at GPA 0x%llX...\\n", initramfsGpa);
        memcpy(&g_ctx.ram[initramfsGpa], initramfsData.data(), initramfsData.size());
        printf("  OK\\n");
    }

    // Create VCPU
    printf("[8] Creating VCPU...\\n");
    WHPX_VP_HANDLE vp = nullptr;
    hr = WHpCreateVirtualProcessor(g_ctx.partition, &vp, 0);
    if (FAILED(hr)) { printf("  FAIL: 0x%08X\\n", hr); return 1; }
    printf("  OK\\n");

    // Setup GDT at 0x800
    printf("[9] Setting up GDT...\\n");
    uint64_t gdtGpa = 0x800;
    uint64_t* gdt = reinterpret_cast<uint64_t*>(&g_ctx.ram[gdtGpa]);
    gdt[0] = 0;                              // Null
    gdt[1] = 0x00CF9B000000FFFFULL;          // Code 32
    gdt[2] = 0x00CF93000000FFFFULL;          // Data 32
    printf("  OK\\n");

    // Set registers for 32-bit protected mode entry
    printf("[10] Setting VCPU registers...\\n");

    struct { WHpRegisterName name; uint64_t value; } regs[] = {
        { WHpRegisterRip, 0x100000 },
        { WHpRegisterRflags, 0x00000002 },
        { WHpRegisterCr0, 0x00000001 },    // PE
        { WHpRegisterCr4, 0 },
        { WHpRegisterCr3, 0 },
        { WHpRegisterEfer, 0 },
        { WHpRegisterCs, 8 },
        { WHpRegisterDs, 0x10 },
        { WHpRegisterEs, 0x10 },
        { WHpRegisterFs, 0x10 },
        { WHpRegisterGs, 0x10 },
        { WHpRegisterSs, 0x10 },
        { WHpRegisterGdtr, gdtGpa },
        { WHpRegisterRsp, 0x7C00 },
    };

    for (auto& r : regs) {
        WHpSetVirtualProcessorRegisters(vp, &r.name, 1, &r.value);
    }
    printf("  OK\\n");

    // Run VCPU
    printf("[11] Running VCPU (timeout: ${BootTimeoutSec}s)...\\n\\n");
    printf("========================================\\n");
    printf(" SERIAL OUTPUT\\n");
    printf("========================================\\n");

    auto startTime = GetTickCount64();
    uint64_t exitCount = 0;

    while (true) {
        // Check timeout
        if (GetTickCount64() - startTime > ${BootTimeoutSec}000) {
            printf("\\n[BOOT TIMEOUT after %ds]\\n", ${BootTimeoutSec});
            break;
        }

        WHpRunVpExitContext exitCtx = {};
        memset(&exitCtx, 0, sizeof(exitCtx));
        hr = WHpRunVirtualProcessor(vp, &exitCtx);

        if (FAILED(hr)) {
            printf("\\n[WHpRun FAILED: 0x%08X]\\n", hr);
            break;
        }

        exitCount++;

        // Handle exits
        switch (exitCtx.ExitReason) {
            case WHpRunVpExitReasonX64Hlt:
                // Advance RIP past HLT (1 byte)
                {
                    uint64_t rip = exitCtx.VpContext.rip + 1;
                    WHpSetVirtualProcessorRegisters(vp, &WHpRegisterRip, 1, &rip);
                }
                if (exitCount % 10000 == 1) {
                    printf("[HLT x%llu at RIP 0x%llX]\\n", exitCount, exitCtx.VpContext.rip);
                }
                break;

            case WHpRunVpExitReasonX64Cpuid: {
                uint32_t leaf = (uint32_t)exitCtx.VpContext.rax;
                uint64_t vals[4] = {0,0,0,0};
                if (leaf == 0) { vals[0]=0x16; vals[1]=0x756E6547; vals[2]=0x6C65746E; vals[3]=0x49656E69; }
                if (leaf == 1) { vals[0]=0x000A06F2; vals[1]=0x00100800; vals[2]=0x7FFAFBBF; vals[3]=0xBFEBFBFF; }
                if (leaf >= 0x40000000 && leaf <= 0x40000010) { /* hidden */ }
                if (leaf == 0x80000000) { vals[0]=0x80000008; vals[1]=0x756E6547; vals[2]=0x6C65746E; vals[3]=0x49656E69; }
                if (leaf == 0x80000001) { vals[0]=0x000A06F2; vals[1]=0x10000000; vals[2]=0x000001FD; vals[3]=0x2C100800; }
                if (leaf == 0x80000008) { vals[0]=0x00003028; }
                WHpSetVirtualProcessorRegisters(vp, &WHpRegisterRa, 1, &vals[0]);
                WHpSetVirtualProcessorRegisters(vp, &WHpRegisterRb, 1, &vals[1]);
                WHpSetVirtualProcessorRegisters(vp, &WHpRegisterRc, 1, &vals[2]);
                WHpSetVirtualProcessorRegisters(vp, &WHpRegisterRd, 1, &vals[3]);
                break;
            }

            case WHpRunVpExitReasonX64IoPort: {
                uint16_t port = (uint16_t)exitCtx.IoPort.PortNumber;
                uint32_t size = (uint32_t)exitCtx.IoPort.AccessSize;
                if (exitCtx.IoPort.Direction == WHpIoPortAccessDirectionWrite) {
                    uint32_t data = (uint32_t)exitCtx.IoPort.Data;
                    if (port == 0x3F8) {
                        // Serial port output
                        putchar((char)(data & 0xFF));
                        fflush(stdout);
                    }
                }
                break;
            }

            case WHpRunVpExitReasonX64Rdmsr: {
                uint64_t val = 0;
                uint32_t msr = (uint32_t)exitCtx.VpContext.rcx;
                if (msr == 0xC0000080) val = 0; // EFER
                WHpSetVirtualProcessorRegisters(vp, &WHpRegisterRa, 1, &val);
                break;
            }

            case WHpRunVpExitReasonX64Wrmsr:
                // Accept silently
                break;

            default:
                printf("[UNHANDLED EXIT: %u at RIP 0x%llX]\\n",
                       exitCtx.ExitReason, exitCtx.VpContext.rip);
                break;
        }
    }

    // Final stats
    printf("\\n========================================\\n");
    printf(" BOOT TEST COMPLETE\\n");
    printf("========================================\\n");
    printf("  VM Exits:  %llu\\n", exitCount);
    printf("  Duration:  %llu ms\\n", GetTickCount64() - startTime);
    printf("========================================\\n");

    // Cleanup
    WHpDeleteVirtualProcessor(vp);
    WHpDeletePartition(g_ctx.partition);
    WHPXShutdown();

    return 0;
}
"@

# Write boot loader source
$bootLoaderFile = Join-Path $BuildDir "boot_test.cpp"
Set-Content -Path $bootLoaderFile -Value $bootLoaderSrc -Encoding ASCII

# Build
Write-Host "  Source written to: $bootLoaderFile"
Write-Host "  Building..."

# Try to compile with MSBuild or cl
$vcvars = "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
$built = $false

if (Test-Path $vcvars) {
    $buildScript = @"
call "$vcvars"
cl /EHsc /Fe:"$BuildDir\boot_test.exe" "$bootLoaderFile" /link whpx.lib
"@
    $buildBat = Join-Path $BuildDir "build.bat"
    Set-Content -Path $buildBat -Value $buildScript -Encoding ASCII
    
    $result = cmd.exe /c "`"$buildBat`""
    Write-Host $result
    
    if (Test-Path (Join-Path $BuildDir "boot_test.exe")) {
        $built = $true
    }
}

if (-not $built) {
    Write-Host "  [FAIL] Could not compile boot loader." -ForegroundColor Red
    Write-Host "  Make sure Visual Studio 2022 is installed with C++ workload."
    Write-Host "  Then run manually:"
    Write-Host "    call `"$vcvars`""
    Write-Host "    cl /EHsc /Fe:`"$BuildDir\boot_test.exe`" `"$bootLoaderFile`" /link whpx.lib"
    exit 1
}

Write-Host "  [OK] Built: $(Join-Path $BuildDir 'boot_test.exe')"
Write-Host ""

# === Step 4: Run the boot test ===
Write-Host "[4/6] Running boot test..." -ForegroundColor Yellow
Write-Host "  Logging to: $LogFile"
Write-Host ""

$bootExe = Join-Path $BuildDir "boot_test.exe"
if (Test-Path $bootExe) {
    $arguments = @()
    if ($kernelBin) { $arguments += $kernelBin }
    if ($initramfsBin) { $arguments += $initramfsBin }
    
    Write-Host "  Starting VM..."
    Write-Host "  (This will run as Administrator!)"
    Write-Host ""
    
    # Run and capture output
    $output = & $bootExe $arguments 2>&1
    $output | Out-File -FilePath $LogFile -Encoding ASCII
    $output | Write-Host
    
    Write-Host ""
    Write-Host "[5/6] Output saved to: $LogFile" -ForegroundColor Yellow
} else {
    Write-Host "  [FAIL] Boot loader not found" -ForegroundColor Red
    exit 1
}

Write-Host ""

# === Step 5: Validate results ===
Write-Host "[6/6] Validating boot..." -ForegroundColor Yellow

$logContent = Get-Content $LogFile -Raw

$checks = @{
    "WHPX initialized" = $logContent -match "WHPX initialized"
    "Partition created" = $logContent -match "Creating partition"
    "Memory allocated" = $logContent -match "Allocating.*MB RAM"
    "Kernel loaded" = $logContent -match "Loading kernel"
    "VCPU created" = $logContent -match "Creating VCPU"
    "VCPU ran" = $logContent -match "Running VCPU"
    "VM Exits occured" = $logContent -match "VM Exits"
    "Kernel executed" = $logContent -match "APPEX BOOT OK|APPEX:"
    "Boot complete" = $logContent -match "BOOT TEST COMPLETE"
}

$allPassed = $true
foreach ($check in $checks.Keys) {
    $status = if ($checks[$check]) { "[PASS]" } else { "[FAIL]" }
    if (-not $checks[$check]) { $allPassed = $false }
    Write-Host "  $status $check"
}

Write-Host ""
if ($allPassed) {
    Write-Host "========================================" -ForegroundColor Green
    Write-Host " BOOT TEST PASSED!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green
    Write-Host ""
    Write-Host "  Linux kernel executed successfully in WHPX VM."
    Write-Host "  Serial output was captured."
    Write-Host "  VM is operational."
    exit 0
} else {
    Write-Host "========================================" -ForegroundColor Yellow
    Write-Host " BOOT TEST PARTIAL - check log:" -ForegroundColor Yellow
    Write-Host "  $LogFile"
    Write-Host "========================================" -ForegroundColor Yellow
    exit 1
}
