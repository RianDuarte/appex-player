# APPEXPlayer - Automatic Development Environment Setup
$ErrorActionPreference = "Continue"

$logFile = Join-Path $env:TEMP "appex_setup_$(Get-Date -Format 'yyyyMMdd_HHmmss').log"
$script:installSteps = @()

function Log {
    param([string]$Message)
    $timestamp = Get-Date -Format "HH:mm:ss"
    "$timestamp $Message" | Out-File -FilePath $logFile -Append -Encoding ASCII
    Write-Host "$Message"
}

function Add-Step {
    param([string]$Name, [bool]$Success, [string]$Detail)
    $script:installSteps += @{Name=$Name; Success=$Success; Detail=$Detail}
}

function Find-VisualStudio {
    $paths = @(
        "C:\Program Files\Microsoft Visual Studio\2022\Community",
        "C:\Program Files\Microsoft Visual Studio\2022\Professional",
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
    )
    foreach ($p in $paths) { if (Test-Path $p) { return $p } }
    return $null
}

Write-Host "============================================" -ForegroundColor Cyan
Write-Host " APPEXPlayer - Environment Setup"           -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""
Log "Log file: $logFile"
Log ""

# === 1. Visual Studio 2022 ===
Log "[1] Visual Studio 2022"
$vsPath = Find-VisualStudio
if ($vsPath) {
    Log "  [OK] Found: $vsPath"
    Add-Step -Name "VS 2022" -Success $true -Detail $vsPath
} else {
    Log "  [NEEDED] NOT FOUND"
    Log "  Download: https://visualstudio.microsoft.com/vs/community/"
    Log "  Install instructions:"
    Log "    1. Run vs_community.exe"
    Log "    2. Select workload: 'Desktop development with C++'"
    Log "    3. Ensure 'Windows 10 SDK' is checked in individual components"
    Add-Step -Name "VS 2022" -Success $false -Detail "Manual install required"
}
Log ""

# === 2. WDK (Windows Driver Kit) ===
Log "[2] WDK (Windows Driver Kit)"
$wdkPaths = @(
    "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.common.props",
    "C:\Program Files\Windows Kits\10\Build\WindowsDriverKit.common.props"
)
$wdkFound = $false
foreach ($p in $wdkPaths) { if (Test-Path $p) { $wdkFound = $true; break } }

if ($wdkFound) {
    Log "  [OK] WDK found"
    Add-Step -Name "WDK" -Success $true -Detail "Installed"
} else {
    Log "  [NEEDED] NOT FOUND"
    Log "  Install WDK:"
    Log "    Option A: Use Visual Studio Installer → Modify → Individual components"
    Log "      → Search 'WDK' and select 'Windows Driver Kit'"
    Log "    Option B: Download from:"
    Log "      https://go.microsoft.com/fwlink/?linkid=2263626"
    Log "    Option C: Install via cmd (Admin):"
    Log "      winget install Microsoft.WindowsWDK 2>$null"
    Log "      (may not be available in winget)"
    Add-Step -Name "WDK" -Success $false -Detail "Manual install required"
}
Log ""

# === 3. Windows SDK ===
Log "[3] Windows SDK"
$sdkDirs = Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\Include\10.0.*" -ErrorAction SilentlyContinue
if ($sdkDirs.Count -gt 0) {
    Log "  [OK] Windows SDK found"
    Add-Step -Name "Windows SDK" -Success $true -Detail "SDK $($sdkDirs[-1].Name)"
} else {
    Log "  [NEEDED] NOT FOUND"
    Log "  Windows SDK is included with Visual Studio."
    Log "  If VS is installed, run VS Installer → Modify → ensure 'Windows 10 SDK' is checked."
    Add-Step -Name "Windows SDK" -Success $false -Detail "Not found"
}
Log ""

# === 4. Git ===
Log "[4] Git"
$gitCmd = Get-Command git -ErrorAction SilentlyContinue
if ($gitCmd) {
    $ver = & git --version 2>$null
    Log "  [OK] $ver"
    Add-Step -Name "Git" -Success $true -Detail $ver
} else {
    Log "  [NEEDED] NOT FOUND"
    Log "  Install: https://git-scm.com/download/win"
    Log "  Or via winget: winget install Git.Git"
    Add-Step -Name "Git" -Success $false -Detail "Not found"
}
Log ""

# === 5. CMake ===
Log "[5] CMake"
$cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmakeCmd) {
    $ver = & cmake --version 2>$null | Select-Object -First 1
    Log "  [OK] $ver"
    Add-Step -Name "CMake" -Success $true -Detail $ver
} else {
    Log "  [NEEDED] NOT FOUND"
    Log "  Install: https://cmake.org/download/ (Windows x64 Installer)"
    Log "  Or via winget: winget install Kitware.CMake"
    Add-Step -Name "CMake" -Success $false -Detail "Not found"
}
Log ""

# === 6. Test Signing ===
Log "[6] Test Signing"
$bcdOutput = & bcdedit /enum "{current}" 2>$null | Out-String
$testsigning = $bcdOutput -match "testsigning\s+Yes"
if ($testsigning) {
    Log "  [OK] Test signing enabled"
    Add-Step -Name "Test Signing" -Success $true -Detail "Enabled"
} else {
    Log "  [NEEDED] DISABLED"
    Log "  Run as Administrator:"
    Log "    bcdedit /set testsigning on"
    Log "    shutdown /r /t 0"
    Add-Step -Name "Test Signing" -Success $false -Detail "Requires bcdedit + reboot"
}
Log ""

# === Summary ===
Write-Host "============================================" -ForegroundColor Cyan
Write-Host " INSTALLATION SUMMARY"                        -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

$installed = ($script:installSteps | Where-Object { $_.Success }).Count
$needed = ($script:installSteps | Where-Object { -not $_.Success }).Count

Log "Results:"
foreach ($step in $script:installSteps) {
    $icon = if ($step.Success) { "[OK]" } else { "[NEEDED]" }
    Log "  $icon $($step.Name)"
}
Log ""
Log "Installed: $installed"
Log "Needed:    $needed"
Log ""

if ($needed -eq 0) {
    Log "All components ready!" -ForegroundColor Green
} else {
    Log "Install missing components, then run validate_environment.ps1" -ForegroundColor Yellow
}
