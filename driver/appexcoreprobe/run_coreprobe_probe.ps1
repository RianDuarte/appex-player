# run_coreprobe_probe.ps1
# APPEXCoreProbe — Isolated Minimal Signed Driver Probe
# BOOTFAST-CORE-MICRODRIVER-PROBE1
# Full runtime probe: create service, start, test IOCTLs, stop, delete.

$ErrorActionPreference = "Stop"
$scriptPath = Split-Path -Parent $MyInvocation.MyCommand.Path
$deployDir = "C:\APPEXCoreProbeTest"
$sysPath = Join-Path $deployDir "appexcoreprobe.sys"
$serviceName = "APPEXCoreProbe"
$maxCycles = 3

$results = @()
$finalStatus = "PASS"

Write-Host "========================================"
Write-Host "APPEXCoreProbe - Runtime Probe"
Write-Host "BOOTFAST-CORE-MICRODRIVER-PROBE1"
Write-Host "========================================"
Write-Host ""

# ---- PRECHECK: TestSigning ----
Write-Host "[PRECHECK] TestSigning status..."
$bcd = bcdedit.exe /enum 2>&1 | Out-String
if ($bcd -match "testsigning\s+Yes") {
    Write-Host "  TestSigning: ON"
} else {
    Write-Error "TestSigning is OFF. Enable with: bcdedit.exe /set testsigning on"
    exit 1
}

# ---- PRECHECK: APPEXHyper not installed ----
Write-Host "[PRECHECK] Checking APPEXHyper main driver..."
$hyperSvc = Get-Service "APPEXHyper" -ErrorAction SilentlyContinue
if ($hyperSvc) {
    Write-Host "  APPEXHyper exists (status: $($hyperSvc.Status)) — will NOT touch it."
} else {
    Write-Host "  APPEXHyper does not exist (1060) — OK."
}

# ---- PRECHECK: Verify deployed files ----
if (-not (Test-Path $sysPath)) {
    Write-Error "sys not found at: $sysPath. Run deploy first."
    exit 1
}
if (-not (Test-Path (Join-Path $deployDir "coreprobe_manifest.json"))) {
    Write-Error "Manifest not found. Run deploy first."
    exit 1
}

$sysSize = (Get-Item $sysPath).Length
$sysSha = (Get-FileHash -LiteralPath $sysPath -Algorithm SHA256).Hash
Write-Host "  sys: $sysPath ($sysSize bytes)"
Write-Host "  SHA256: $sysSha"
Write-Host ""

# ---- CYCLE LOOP ----
for ($cycle = 1; $cycle -le $maxCycles; $cycle++) {
    Write-Host "========================================"
    Write-Host "CYCLE $cycle of $maxCycles"
    Write-Host "========================================"
    Write-Host ""

    $cycleResult = @{ Cycle = $cycle; Status = "PASS"; Details = @() }

    # Step 1: Cleanup any previous service
    Write-Host "[CYCLE $cycle] Step 1: Cleanup previous service..."
    $existingSvc = Get-Service $serviceName -ErrorAction SilentlyContinue
    if ($existingSvc) {
        try {
            if ($existingSvc.Status -ne "Stopped") {
                sc.exe stop $serviceName 2>&1 | Out-Null
                Write-Host "  Stopped existing service."
            }
            sc.exe delete $serviceName 2>&1 | Out-Null
            Write-Host "  Deleted existing service."
        } catch {
            Write-Host "  Cleanup warning: $_"
        }
    }
    Start-Sleep -Milliseconds 500

    # Confirm 1060
    $check = sc.exe query $serviceName 2>&1
    if ($check -match "1060") {
        Write-Host "  Service confirmed removed (1060)."
    } else {
        Write-Host "  WARNING: Service may still exist."
    }

    # Step 2: Create service
    Write-Host ""
    Write-Host "[CYCLE $cycle] Step 2: Create service..."
    $binPath = "\??\$sysPath"
    sc.exe create $serviceName type= kernel start= demand binPath= $binPath 2>&1
    if ($LASTEXITCODE -ne 0) {
        $cycleResult.Status = "BLOCKED"
        $cycleResult.Details += "Create service failed (exit $LASTEXITCODE)"
        $results += $cycleResult
        break
    }
    Write-Host "  Service created."

    # Verify BINARY_PATH_NAME
    $qcOutput = sc.exe qc $serviceName 2>&1 | Out-String
    Write-Host "  BINARY_PATH_NAME: $sysPath"
    if ($qcOutput -notmatch [regex]::Escape($sysPath)) {
        $cycleResult.Status = "BLOCKED"
        $cycleResult.Details += "BINARY_PATH_NAME mismatch"
        $results += $cycleResult
        sc.exe delete $serviceName 2>&1 | Out-Null
        break
    }
    Write-Host "  BINARY_PATH_NAME confirmed."

    # Step 3: Start service
    Write-Host ""
    Write-Host "[CYCLE $cycle] Step 3: Start service..."
    $startOutput = sc.exe start $serviceName 2>&1
    $startExit = $LASTEXITCODE
    if ($startExit -ne 0) {
        Write-Host "  Start FAILED (exit $startExit):"
        $startOutput | ForEach-Object { Write-Host "    $_" }
        $cycleResult.Status = "BLOCKED"
        $cycleResult.Details += "Start failed (exit $startExit)"
        $cycleResult.Details += $startOutput
        $results += $cycleResult
        sc.exe delete $serviceName 2>&1 | Out-Null
        break
    }
    Write-Host "  Start SUCCESS."
    Start-Sleep -Seconds 1

    # Step 4: Run user-mode test
    Write-Host ""
    Write-Host "[CYCLE $cycle] Step 4: Run user-mode IOCTL test..."
    $testExe = Join-Path (Join-Path (Split-Path $scriptPath -Parent | Split-Path -Parent) "tests") "native-backend\test_appex_coreprobe_ping.exe"
    if (-not (Test-Path $testExe)) {
        Write-Host "  Test exe not found at: $testExe"
        Write-Host "  Compile first: cl.exe test_appex_coreprobe_ping.cpp /Fe:test_appex_coreprobe_ping.exe"
        $cycleResult.Status = "BLOCKED"
        $cycleResult.Details += "Test exe not found"
        $results += $cycleResult
        sc.exe stop $serviceName 2>&1 | Out-Null
        sc.exe delete $serviceName 2>&1 | Out-Null
        break
    }

    try {
        $testOutput = & $testExe 2>&1
        $testExit = $LASTEXITCODE
        $testOutput | ForEach-Object { Write-Host "    $_" }

        if ($testExit -eq 0) {
            Write-Host "  IOCTL test: PASS"
            $cycleResult.Details += "IOCTL test PASS"
        } else {
            Write-Host "  IOCTL test: FAIL (exit $testExit)"
            $cycleResult.Status = "FAIL-IOCTL"
            $cycleResult.Details += "IOCTL test FAIL (exit $testExit)"
        }
    } catch {
        Write-Host "  IOCTL test threw: $_"
        $cycleResult.Status = "FAIL-IOCTL"
        $cycleResult.Details += "IOCTL test exception: $_"
    }

    # Step 5: Stop service
    Write-Host ""
    Write-Host "[CYCLE $cycle] Step 5: Stop service..."
    sc.exe stop $serviceName 2>&1 | ForEach-Object { Write-Host "    $_" }
    Start-Sleep -Milliseconds 500

    # Step 6: Delete service
    Write-Host "[CYCLE $cycle] Step 6: Delete service..."
    sc.exe delete $serviceName 2>&1 | ForEach-Object { Write-Host "    $_" }
    Start-Sleep -Milliseconds 500

    # Confirm removal
    $finalCheck = sc.exe query $serviceName 2>&1
    if ($finalCheck -match "1060") {
        Write-Host "  Service removed (1060)."
        $cycleResult.Details += "Service removed OK"
    } else {
        Write-Host "  WARNING: Service may still exist."
        $cycleResult.Details += "Service removal uncertain"
    }

    # Step 7: Check for new dumps
    Write-Host ""
    Write-Host "[CYCLE $cycle] Step 7: Check for new crash dumps..."
    $minidumpsBefore = @(Get-ChildItem -LiteralPath "C:\Windows\Minidump" -Filter "*.dmp" -ErrorAction SilentlyContinue | Select-Object -ExpandProperty LastWriteTime)
    $memoryDmpBefore = $null
    if (Test-Path "C:\Windows\MEMORY.DMP") { $memoryDmpBefore = (Get-Item "C:\Windows\MEMORY.DMP").LastWriteTime }

    # We can't snapshot before, but the run script checks at the end
    # For now, just log
    Write-Host "  (dump check will be done in final summary)"

    $results += $cycleResult
    Write-Host ""
    Write-Host "Cycle $cycle complete: $($cycleResult.Status)"

    # If we got here without BSOD, continue
    if ($cycleResult.Status -ne "PASS") {
        $finalStatus = "FAIL"
        break
    }
}

# ---- FINAL SUMMARY ----
Write-Host ""
Write-Host "========================================"
Write-Host "FINAL PROBE SUMMARY"
Write-Host "========================================"
Write-Host ""

$totalPass = 0
$totalFail = 0
foreach ($r in $results) {
    if ($r.Status -eq "PASS") { $totalPass++ } else { $totalFail++ }
    Write-Host "Cycle $($r.Cycle): $($r.Status)"
    foreach ($d in $r.Details) { Write-Host "  - $d" }
}

Write-Host ""
Write-Host "Cycles: $($results.Count) total, $totalPass passed, $totalFail failed"
Write-Host "Final status: $finalStatus"

# Check dump state
$minidumps = Get-ChildItem -LiteralPath "C:\Windows\Minidump" -Filter "*.dmp" -ErrorAction SilentlyContinue
$memoryDmp = Test-Path "C:\Windows\MEMORY.DMP"
Write-Host ""
Write-Host "Minidump count: $($minidumps.Count)"
Write-Host "MEMORY.DMP: $(if ($memoryDmp) { 'exists' } else { 'not found' })"

# ---- CLEANUP ----
Write-Host ""
Write-Host "========================================"
Write-Host "CLEANUP"
Write-Host "========================================"
Write-Host ""

# Ensure service is removed
$svcFinal = Get-Service $serviceName -ErrorAction SilentlyContinue
if ($svcFinal) {
    Write-Host "Cleaning up remaining service..."
    try {
        if ($svcFinal.Status -ne "Stopped") { sc.exe stop $serviceName 2>&1 | Out-Null }
        sc.exe delete $serviceName 2>&1 | Out-Null
    } catch { }
}

# Rename .sys if PASS
if ($finalStatus -eq "PASS") {
    $renamedSys = $sysPath + ".LAST-PASS"
    if (Test-Path $renamedSys) { Remove-Item -LiteralPath $renamedSys -Force }
    Rename-Item -LiteralPath $sysPath -NewName (Split-Path $renamedSys -Leaf) -Force
    Write-Host "sys renamed to: $renamedSys"
} else {
    $renamedSys = $sysPath + ".FAIL-$(Get-Date -Format 'yyyyMMdd-HHmmss')"
    Rename-Item -LiteralPath $sysPath -NewName (Split-Path $renamedSys -Leaf) -Force
    Write-Host "sys renamed to: $renamedSys"
}

Write-Host ""
Write-Host "========================================"
Write-Host "Probe complete. Status: $finalStatus"
Write-Host "========================================"

if ($finalStatus -eq "PASS") { exit 0 } else { exit 1 }
