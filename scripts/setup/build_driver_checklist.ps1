# APPEXPlayer - Driver Build Checklist (automated)
$ErrorActionPreference = "Continue"
$script:ProjectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$script:DriverDir = Join-Path $script:ProjectRoot "driver\appexhyper"
$script:BuildDir = Join-Path $script:ProjectRoot "build\driver"
$LogFile = Join-Path $env:TEMP "appex_build_$(Get-Date -Format 'yyyyMMdd_HHmmss').log"

$script:steps = @()
$script:allPassed = $true

function Log {
    param([string]$Message)
    $timestamp = Get-Date -Format "HH:mm:ss"
    "$timestamp $Message" | Out-File -FilePath $LogFile -Append -Encoding ASCII
    Write-Host "$Message"
}

function Step {
    param([string]$Name, [scriptblock]$Action, [string]$FailMessage)
    Write-Host "  $Name... " -NoNewline
    try {
        $result = & $Action
        if ($result -and $result.Passed) {
            Write-Host "[OK]" -ForegroundColor Green
            Log ("[OK] ${Name}: " + $result.Message)
            $script:steps += @{Name=$Name; Status="PASS"}
        } else {
            Write-Host "[FAIL]" -ForegroundColor Red
            $msg = if ($result) { $result.Message } else { "No result" }
            Log ("[FAIL] ${Name}: ${msg}")
            if ($FailMessage) { Log "  $FailMessage" }
            $script:steps += @{Name=$Name; Status="FAIL"}
            $script:allPassed = $false
        }
    }
    catch {
        Write-Host "[ERROR]" -ForegroundColor Red
        Log ("[ERROR] ${Name}: $_")
        $script:steps += @{Name=$Name; Status="ERROR"}
        $script:allPassed = $false
    }
}

Write-Host "============================================" -ForegroundColor Cyan
Write-Host " APPEXPlayer - Driver Build Checklist"       -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""
Log "Start: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
Log "Driver: $($script:DriverDir)"
Log "Build:  $($script:BuildDir)"
Write-Host ""

# === Step 1: Check source files ===
Write-Host "[1] Source files" -ForegroundColor Yellow
$script:srcFiles = @("driver.c","cpuid.c","inc/appexhyper.h","appexhyper.inf","appexhyper.vcxproj")
foreach ($f in $script:srcFiles) {
    $path = Join-Path $script:DriverDir $f
    Step -Name $f -Action { @{Passed=(Test-Path $path); Message=if(Test-Path $path){"Found"}else{"MISSING"}} }
}
Write-Host ""

# === Step 2: Build environment ===
Write-Host "[2] Build environment" -ForegroundColor Yellow
$script:vcvars = @(
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
) | Where-Object { Test-Path $_ } | Select-Object -First 1

Step -Name "vcvars64.bat" -Action {
    @{Passed=($script:vcvars -ne $null); Message=if($script:vcvars){"Found"}else{"NOT FOUND"}}
}

$script:msbuildCmd = Get-Command msbuild.exe -ErrorAction SilentlyContinue
Step -Name "MSBuild" -Action {
    @{Passed=($script:msbuildCmd -ne $null); Message=if($script:msbuildCmd){"Found"}else{"NOT FOUND"}}
}

$script:wdkExists = (Test-Path "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.common.props") -or
                    (Test-Path "C:\Program Files\Windows Kits\10\Build\WindowsDriverKit.common.props")
Step -Name "WDK props" -Action {
    @{Passed=$script:wdkExists; Message=if($script:wdkExists){"Found"}else{"NOT FOUND"}}
}
Write-Host ""

# === Step 3: Compile (only if VS + WDK available) ===
if (-not $script:vcvars) {
    Write-Host "[3] Compilation: SKIPPED (VS 2022 not found)" -ForegroundColor Yellow
    Log "Build skipped: VS 2022 required"
}
elseif (-not $script:wdkExists) {
    Write-Host "[3] Compilation: SKIPPED (WDK not found)" -ForegroundColor Yellow
    Log "Build skipped: WDK required"
}
else {
    Write-Host "[3] Compilation" -ForegroundColor Yellow
    if (-not (Test-Path $script:BuildDir)) {
        New-Item -ItemType Directory -Path $script:BuildDir -Force | Out-Null
    }

    # Write a temporary build batch file (avoids cmd.exe quoting hell)
    $buildBat = Join-Path $script:BuildDir "_build.bat"
    $projFile = Join-Path $script:DriverDir "appexhyper.vcxproj"
    $buildLogFile = Join-Path $script:BuildDir "build_output.txt"

@"
@echo off
call "$($script:vcvars)" >nul 2>&1
msbuild "$projFile" /p:Configuration=Release /p:Platform=x64 /p:OutDir="$($script:BuildDir)\" > "$buildLogFile" 2>&1
"@ | Set-Content -Path $buildBat -Encoding ASCII

    Step -Name "MSBuild compilation" -Action {
        # Run build
        $proc = Start-Process -FilePath $buildBat -NoNewWindow -Wait -PassThru
        Start-Sleep -Seconds 1
        if (Test-Path $buildLogFile) {
            $content = Get-Content $buildLogFile -Raw
            $hasError = $content -match "error\s+(C|LNK)\d+" -or $content -match "Build FAILED"
            $hasWarn = $content -match "warning\s+(C|LNK)\d+"
            $warnCount = ([regex]::Matches($content, 'warning\s+(C|LNK)\d+')).Count
            $msg = if ($hasError) { "ERRORS FOUND" } else { "OK" }
            if ($hasWarn) { $msg += " ($warnCount warnings)" }
            @{Passed=(-not $hasError); Message=$msg}
        } else {
            @{Passed=$false; Message="Build log not found"}
        }
    } -FailMessage "Check $buildLogFile"

    # === Step 4: Check output ===
    Write-Host "[4] Build output" -ForegroundColor Yellow
    $script:sysFile = Join-Path $script:BuildDir "appexhyper.sys"
    $script:pdbFile = Join-Path $script:BuildDir "appexhyper.pdb"

    Step -Name "appexhyper.sys" -Action {
        $exists = Test-Path $script:sysFile
        $size = if ($exists) { "{0:N0}" -f (Get-Item $script:sysFile).Length } else { "0" }
        @{Passed=$exists; Message="$size bytes"}
    }

    Step -Name "appexhyper.pdb" -Action {
        @{Passed=(Test-Path $script:pdbFile); Message=if(Test-Path $script:pdbFile){"Found"}else{"NOT FOUND"}}
    }
}

Write-Host ""

# === Summary ===
Write-Host "============================================" -ForegroundColor Cyan
Write-Host " BUILD CHECKLIST COMPLETE"                    -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

$pass = ($script:steps | Where-Object { $_.Status -eq "PASS" }).Count
$fail = ($script:steps | Where-Object { $_.Status -eq "FAIL" }).Count
$err = ($script:steps | Where-Object { $_.Status -eq "ERROR" }).Count

Log "=== RESULTS ==="
foreach ($s in $script:steps) {
    $icon = switch ($s.Status) { "PASS" { "[PASS]" } "FAIL" { "[FAIL]" } "ERROR" { "[ERR!]" } }
    Log "  $icon $($s.Name)"
}
Log ""
Log "Passed: $pass | Failed: $fail | Errors: $err"
Log ""

if ($script:allPassed) {
    Log "BUILD SUCCEEDED" -ForegroundColor Green
} else {
    Log "BUILD HAS ISSUES" -ForegroundColor Yellow
}
