<#
.SYNOPSIS
    5.2B-FIX1: Shared-memory stub safety harness, no enabled runtime.
.DESCRIPTION
    Default mode compiles the user-mode test and verifies APPEXHyper final state.
    It does not build, sign, copy, deploy, start the driver, or run enabled mode.
    Use -RunBlockedIoctl only when the driver is already running in a separately
    approved blocked/audit-only session.
.NOTES
    Uses sc.exe. QEMU, Android, Linux, all-CPU, VMLAUNCH and VMRESUME are not run.
#>

param(
    [switch]$RunBlockedIoctl
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $PSCommandPath
$testSrc = Join-Path $scriptDir "test_52b_52f_shm_magic.cpp"
$testExe = Join-Path $scriptDir "test_52b_52f_shm_magic.exe"

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "5.2B-FIX1: Shared Memory Stub Safety" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "No build/sign/deploy/start. No enabled mode." -ForegroundColor Yellow
Write-Host ""

Write-Host "[1] Verifying APPEXHyper state..." -ForegroundColor Yellow
$query = & sc.exe query APPEXHyper 2>$null
$config = & sc.exe qc APPEXHyper 2>$null
Write-Host ($query -join "`n")
Write-Host ($config -join "`n")

if ($query -match "RUNNING" -and -not $RunBlockedIoctl) {
    throw "APPEXHyper is RUNNING. Default FIX1 runner refuses runtime; stop it before continuing."
}

Write-Host "[2] Compiling user-mode safety test..." -ForegroundColor Yellow
Push-Location $scriptDir
try {
    & cl /EHsc $testSrc /Fe$testExe
    if ($LASTEXITCODE -ne 0) {
        throw "test compilation failed"
    }
} finally {
    Pop-Location
}
Write-Host "  OK: test compiled" -ForegroundColor Green

if ($RunBlockedIoctl) {
    if ($query -notmatch "RUNNING") {
        throw "-RunBlockedIoctl requires APPEXHyper to already be RUNNING; this script will not start it."
    }

    Write-Host "[3] Running blocked invalid-input test..." -ForegroundColor Yellow
    & $testExe --blocked
    if ($LASTEXITCODE -ne 0) { throw "--blocked failed" }

    Write-Host "[4] Running valid gate-0 audit-only test..." -ForegroundColor Yellow
    & $testExe --audit-only
    if ($LASTEXITCODE -ne 0) { throw "--audit-only failed" }

    Write-Host "[5] Running FIX1 safety audit test..." -ForegroundColor Yellow
    & $testExe --fix1-safety-audit
    if ($LASTEXITCODE -ne 0) { throw "--fix1-safety-audit failed" }

    Write-Host "[6] Stopping APPEXHyper after blocked/audit-only IOCTLs..." -ForegroundColor Yellow
    & sc.exe stop APPEXHyper 2>$null | Out-Null
    Start-Sleep -Milliseconds 1000
    & sc.exe config APPEXHyper start= disabled | Out-Null
}

Write-Host ""
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "FINAL STATE" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
$finalState = & sc.exe query APPEXHyper 2>$null
$finalConfig = & sc.exe qc APPEXHyper 2>$null
Write-Host ($finalState -join "`n")
Write-Host ($finalConfig -join "`n")

if ($finalState -match "RUNNING") {
    throw "APPEXHyper final state is RUNNING; expected STOPPED/DISABLED for FIX1."
}

Write-Host ""
Write-Host "5.2B-FIX1 harness complete: VMLAUNCH=0 VMRESUME=0 enabled=0" -ForegroundColor Green
