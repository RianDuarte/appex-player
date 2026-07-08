# run_appexhyper_official_clean.ps1
# APPEXHyper Official Clean — BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1
# Full runtime probe using the official APPEXHyper service name.

$ErrorActionPreference = "Stop"
$scriptPath = Split-Path -Parent $MyInvocation.MyCommand.Path
$deployDir = "C:\APPEXTest"
$sysPath = Join-Path $deployDir "appexhyper.sys"
$serviceName = "APPEXHyper"
$testExe = Join-Path (Join-Path (Split-Path $scriptPath -Parent | Split-Path -Parent) "tests") "native-backend\test_appexhyper_official_clean_extended_ping.exe"
$buildSys = Join-Path $scriptPath "build\appexhyper.sys"
$maxCycles = 3

$results = @()
$finalStatus = "PASS"

Write-Host "========================================"
Write-Host "APPEXHyper Official Clean - Runtime Probe"
Write-Host "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1"
Write-Host "========================================"
Write-Host ""

# Precheck: TestSigning
Write-Host "[PRECHECK] TestSigning..."
$bcd = bcdedit.exe /enum 2>&1 | Out-String
if ($bcd -match "testsigning\s+Yes") { Write-Host "  TestSigning: ON" }
else { Write-Error "TestSigning OFF"; exit 1 }

# Precheck: deployed sys (copy from build if missing)
if (-not (Test-Path $sysPath)) {
    if (-not (Test-Path $buildSys)) { Write-Error "Build sys not found: $buildSys"; exit 1 }
    Copy-Item -LiteralPath $buildSys -Destination $sysPath -Force
    Write-Host "  sys deployed from build."
}
$sysSize = (Get-Item $sysPath).Length
$sysSha = (Get-FileHash -LiteralPath $sysPath -Algorithm SHA256).Hash
Write-Host "  sys: $sysPath ($sysSize bytes) SHA256: $sysSha"
Write-Host ""

# Precheck: test exe
if (-not (Test-Path $testExe)) { Write-Error "Test exe not found: $testExe"; exit 1 }

for ($cycle = 1; $cycle -le $maxCycles; $cycle++) {
    Write-Host "========================================"
    Write-Host "CYCLE $cycle of $maxCycles"
    Write-Host "========================================"
    Write-Host ""

    $cycleResult = @{ Cycle = $cycle; Status = "PASS"; Details = @() }

    # Step 0: Deploy fresh sys from build
    Write-Host "[CYCLE $cycle] Step 0: Deploy fresh sys..."
    if (-not (Test-Path $buildSys)) { Write-Error "Build sys not found: $buildSys"; exit 1 }
    if (Test-Path $sysPath) { Remove-Item -LiteralPath $sysPath -Force }
    Copy-Item -LiteralPath $buildSys -Destination $sysPath -Force
    Write-Host "  sys deployed."

    # Step 1: Cleanup previous service
    Write-Host "[CYCLE $cycle] Step 1: Cleanup..."
    $existingSvc = Get-Service $serviceName -ErrorAction SilentlyContinue
    if ($existingSvc) {
        try {
            if ($existingSvc.Status -ne "Stopped") { sc.exe stop $serviceName 2>&1 | Out-Null }
            sc.exe delete $serviceName 2>&1 | Out-Null
            Write-Host "  Removed existing service."
        } catch { Write-Host "  Cleanup warning: $_" }
    }
    Start-Sleep -Milliseconds 500
    $check = sc.exe query $serviceName 2>&1
    if ($check -match "1060") { Write-Host "  Service confirmed removed (1060)." }

    # Step 2: Create service
    Write-Host "[CYCLE $cycle] Step 2: Create service..."
    $binPath = "\??\$sysPath"
    sc.exe create $serviceName type= kernel start= demand binPath= $binPath 2>&1
    if ($LASTEXITCODE -ne 0) {
        $cycleResult.Status = "BLOCKED"; $cycleResult.Details += "Create failed"
        $results += $cycleResult; break
    }
    Write-Host "  Service created."

    $qcOutput = sc.exe qc $serviceName 2>&1 | Out-String
    if ($qcOutput -notmatch [regex]::Escape($sysPath)) {
        $cycleResult.Status = "BLOCKED"; $cycleResult.Details += "BINARY_PATH_NAME mismatch"
        $results += $cycleResult; sc.exe delete $serviceName 2>&1 | Out-Null; break
    }
    Write-Host "  BINARY_PATH_NAME confirmed."

    # Step 3: Start service
    Write-Host "[CYCLE $cycle] Step 3: Start service..."
    $startOutput = sc.exe start $serviceName 2>&1
    $startExit = $LASTEXITCODE
    if ($startExit -ne 0) {
        Write-Host "  Start FAILED (exit $startExit):"
        $startOutput | ForEach-Object { Write-Host "    $_" }
        $cycleResult.Status = "BLOCKED"; $cycleResult.Details += "Start failed"
        $results += $cycleResult; sc.exe delete $serviceName 2>&1 | Out-Null; break
    }
    Write-Host "  Start SUCCESS."
    Start-Sleep -Seconds 1

    # Step 4: Run IOCTL test
    Write-Host "[CYCLE $cycle] Step 4: Run IOCTL test..."
    try {
        $testOutput = & $testExe 2>&1
        $testExit = $LASTEXITCODE
        $testOutput | ForEach-Object { Write-Host "    $_" }
        if ($testExit -eq 0) {
            Write-Host "  IOCTL test: PASS"
            $cycleResult.Details += "IOCTL test PASS"
        } else {
            Write-Host "  IOCTL test: FAIL (exit $testExit)"
            $cycleResult.Status = "FAIL-IOCTL"; $cycleResult.Details += "IOCTL test FAIL"
        }
    } catch {
        Write-Host "  IOCTL test threw: $_"
        $cycleResult.Status = "FAIL-IOCTL"; $cycleResult.Details += "Exception: $_"
    }

    # Step 5: Stop service
    Write-Host "[CYCLE $cycle] Step 5: Stop service..."
    sc.exe stop $serviceName 2>&1 | ForEach-Object { Write-Host "    $_" }
    Start-Sleep -Milliseconds 500

    # Step 6: Delete service
    Write-Host "[CYCLE $cycle] Step 6: Delete service..."
    sc.exe delete $serviceName 2>&1 | ForEach-Object { Write-Host "    $_" }
    Start-Sleep -Milliseconds 500

    $finalCheck = sc.exe query $serviceName 2>&1
    if ($finalCheck -match "1060") {
        Write-Host "  Service removed (1060)."
        $cycleResult.Details += "Service removed OK"
    } else {
        Write-Host "  WARNING: Service may still exist."
    }

    # Rename .sys
    $renamedSys = $sysPath + ".LAST-PASS-EXTENDED1-CYCLE$cycle"
    if (Test-Path $renamedSys) { Remove-Item -LiteralPath $renamedSys -Force }
    Rename-Item -LiteralPath $sysPath -NewName (Split-Path $renamedSys -Leaf) -Force
    Write-Host "  sys renamed to: $renamedSys"

    $results += $cycleResult
    Write-Host ""
    Write-Host "Cycle $cycle complete: $($cycleResult.Status)"

    if ($cycleResult.Status -ne "PASS") {
        $finalStatus = "FAIL"; break
    }
}

# Final summary
Write-Host ""
Write-Host "========================================"
Write-Host "FINAL PROBE SUMMARY"
Write-Host "========================================"
$totalPass = 0; $totalFail = 0
foreach ($r in $results) {
    if ($r.Status -eq "PASS") { $totalPass++ } else { $totalFail++ }
    Write-Host "Cycle $($r.Cycle): $($r.Status)"
    foreach ($d in $r.Details) { Write-Host "  - $d" }
}
Write-Host "Cycles: $($results.Count) total, $totalPass passed, $totalFail failed"
Write-Host "Final status: $finalStatus"

$minidumps = Get-ChildItem "C:\Windows\Minidump" -Filter "*.dmp" -ErrorAction SilentlyContinue
$memoryDmp = Test-Path "C:\Windows\MEMORY.DMP"
Write-Host "Minidump count: $($minidumps.Count)"
Write-Host "MEMORY.DMP: $(if ($memoryDmp) { 'exists' } else { 'not found' })"

if ($finalStatus -eq "PASS") { exit 0 } else { exit 1 }
