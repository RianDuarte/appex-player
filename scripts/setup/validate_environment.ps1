# APPEXPlayer - Environment Validation Script
# Checks all prerequisites for building appexhyper.sys
$ErrorActionPreference = "Continue"

$script:results = @()

function Check-Step {
    param([string]$Name, [scriptblock]$Block)
    Write-Host "  ${Name}... " -NoNewline
    try {
        $result = & $Block
        if ($result -and $result.Passed) {
            Write-Host "[OK] $($result.Message)" -ForegroundColor Green
            $script:results += @{Name=$Name; Status="PASS"; Detail=$result.Message}
        } else {
            Write-Host "[FAIL] $($result.Message)" -ForegroundColor Red
            $script:results += @{Name=$Name; Status="FAIL"; Detail=$result.Message}
        }
    }
    catch {
        Write-Host "[ERROR] $_" -ForegroundColor Red
        $script:results += @{Name=$Name; Status="ERROR"; Detail="$_"}
    }
}

Write-Host "============================================" -ForegroundColor Cyan
Write-Host " APPEXPlayer - Environment Validation"       -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

# === 1. Operating System ===
Write-Host "[1] Operating System" -ForegroundColor Yellow
Check-Step -Name "Windows 10/11" -Block {
    $ver = [Environment]::OSVersion.Version
    $ok = ($ver.Major -eq 10)
    @{Passed=$ok; Message="Version $($ver.Major).$($ver.Minor) build $($ver.Build)"}
}
Check-Step -Name "64-bit" -Block {
    @{Passed=([Environment]::Is64BitOperatingSystem); Message="x86_64"}
}
Check-Step -Name "Administrator" -Block {
    $id = [Security.Principal.WindowsIdentity]::GetCurrent()
    $p = New-Object Security.Principal.WindowsPrincipal($id)
    $isAdmin = $p.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    @{Passed=$isAdmin; Message=if($isAdmin){"Yes"}else{"NO - run as Admin"}}
}
Write-Host ""

# === 2. Visual Studio 2022 ===
Write-Host "[2] Visual Studio 2022" -ForegroundColor Yellow
$vsPaths = @(
    "C:\Program Files\Microsoft Visual Studio\2022\Community",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
)
$vsFound = $null
foreach ($p in $vsPaths) {
    if (Test-Path $p) { $vsFound = $p; break }
}

Check-Step -Name "VS 2022 installed" -Block {
    $found = $script:vsFound
    @{Passed=($found -ne $null); Message=if($found){"$found"}else{"NOT FOUND"}}
}

if ($vsFound) {
    $clPaths = Get-ChildItem "$vsFound\VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe" -ErrorAction SilentlyContinue
    Check-Step -Name "MSVC x64 compiler" -Block {
        $paths = $script:clPaths
        @{Passed=($paths.Count -gt 0); Message=if($paths.Count-gt0){"$($paths[0].FullName)"}else{"cl.exe not found"}}
    }
}

# Find vcvars64.bat
$vcvarsCandidates = @(
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
)
$vcvarsPath = $null
foreach ($c in $vcvarsCandidates) { if (Test-Path $c) { $vcvarsPath = $c; break } }

Check-Step -Name "vcvars64.bat" -Block {
    @{Passed=($script:vcvarsPath -ne $null); Message=if($script:vcvarsPath){"$($script:vcvarsPath)"}else{"NOT FOUND"}}
}
Write-Host ""

# === 3. Windows SDK ===
Write-Host "[3] Windows SDK" -ForegroundColor Yellow
$sdkDirs = Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\Include\10.0.*" -ErrorAction SilentlyContinue
Check-Step -Name "SDK installed" -Block {
    $dirs = $script:sdkDirs
    @{Passed=($dirs.Count -gt 0); Message=if($dirs.Count-gt0){"$($dirs[-1].Name)"}else{"NOT FOUND"}}
}

$whpxFiles = Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\Include\*\um\WinHvPlatform.h" -ErrorAction SilentlyContinue
Check-Step -Name "WHPX header" -Block {
    $w = $script:whpxFiles
    @{Passed=($w.Count -gt 0); Message=if($w.Count-gt0){"Found"}else{"Not found (not needed for driver build)"}}
}
Write-Host ""

# === 4. WDK ===
Write-Host "[4] WDK (Windows Driver Kit)" -ForegroundColor Yellow
$wdkCandidates = @(
    "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.common.props",
    "C:\Program Files\Windows Kits\10\Build\WindowsDriverKit.common.props"
)
$wdkFound = $null
foreach ($c in $wdkCandidates) { if (Test-Path $c) { $wdkFound = $c; break } }

Check-Step -Name "WDK installed" -Block {
    @{Passed=($script:wdkFound -ne $null);
      Message=if($script:wdkFound){"Found: $($script:wdkFound)"}else{"NOT FOUND - install WDK"}}
}

Check-Step -Name "WDK build props" -Block {
    $p1 = Test-Path "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.common.props"
    $p2 = Test-Path "C:\Program Files\Windows Kits\10\Build\WindowsDriverKit.common.props"
    @{Passed=($p1 -or $p2); Message=if($p1-or$p2){"Exists"}else{"NOT FOUND"}}
}
Write-Host ""

# === 5. Test Signing ===
Write-Host "[5] Test Signing" -ForegroundColor Yellow
$bcdOutput = & bcdedit /enum "{current}" 2>$null | Out-String
$testsigning = $bcdOutput -match "testsigning\s+Yes"
Check-Step -Name "testsigning enabled" -Block {
    @{Passed=$script:testsigning;
      Message=if($script:testsigning){"Yes"}else{"NO - run: bcdedit /set testsigning on, then reboot"}}
}
Write-Host ""

# === 6. Tools ===
Write-Host "[6] Development Tools" -ForegroundColor Yellow

Check-Step -Name "Git" -Block {
    $cmd = Get-Command git -ErrorAction SilentlyContinue
    @{Passed=($cmd -ne $null); Message=if($cmd){"Found: $($cmd.Source)"}else{"NOT FOUND"}}
}
Check-Step -Name "CMake" -Block {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    @{Passed=($cmd -ne $null); Message=if($cmd){"Found: $($cmd.Source)"}else{"NOT FOUND"}}
}
Check-Step -Name "PowerShell 5+" -Block {
    $ok = ($PSVersionTable.PSVersion.Major -ge 5)
    @{Passed=$ok; Message="Version $($PSVersionTable.PSVersion.ToString())"}
}
Write-Host ""

# === 7. Summary ===
Write-Host "============================================" -ForegroundColor Cyan
Write-Host " VALIDATION SUMMARY"                          -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""
$passCount = ($script:results | Where-Object { $_.Status -eq "PASS" }).Count
$failCount = ($script:results | Where-Object { $_.Status -eq "FAIL" }).Count
$errorCount = ($script:results | Where-Object { $_.Status -eq "ERROR" }).Count
Write-Host "  PASSED: $passCount"
Write-Host "  FAILED: $failCount"
Write-Host "  ERRORS: $errorCount"
Write-Host "  TOTAL:  $($script:results.Count)"
Write-Host ""

if ($failCount -eq 0 -and $errorCount -eq 0) {
    Write-Host "All checks passed! Environment is ready." -ForegroundColor Green
} else {
    Write-Host "Some checks failed. See details above." -ForegroundColor Yellow
}
