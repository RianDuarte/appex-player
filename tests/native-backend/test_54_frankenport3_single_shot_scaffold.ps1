<#
.SYNOPSIS
5.4-FRANKENPORT3 — Source/audit-only test for single-shot scaffold.
No driver load, no VMX, no runtime.
#>

param(
    [string]$Mode = "all",
    [string]$RepoRoot = "C:\Users\Rian\Desktop\appex player"
)

$results = @()

function Assert-File {
    param($Path, $Name)
    $f = Join-Path $RepoRoot $Path
    if (-not (Test-Path $f)) { Write-Host "[FAIL] $Name" -ForegroundColor Red; return $false }
    Write-Host "[PASS] $Name" -ForegroundColor Green; return $true
}

function Assert-True {
    param($Actual, $Name)
    if (-not $Actual) { Write-Host "[FAIL] $Name" -ForegroundColor Red; return $false }
    Write-Host "[PASS] $Name" -ForegroundColor Green; return $true
}

function Get-SourceLines {
    param($Path)
    return Get-Content (Join-Path $RepoRoot $Path)
}

function Get-SourceRaw {
    param($Path)
    return (Get-Content (Join-Path $RepoRoot $Path) -Raw)
}

# ================= TEST FUNCTIONS =================

function Test-HeadersPresent {
    Write-Host "`n=== --headers-present ===" -ForegroundColor Cyan
    $ok = $true
    $ok = (Assert-File "driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h" "scaffold.h") -and $ok
    $ok = (Assert-File "driver\appexhyper\appex_vmx_single_shot_scaffold.c" "scaffold.c") -and $ok
    $results += @{"test" = "--headers-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-ScaffoldSourcePresent {
    Write-Host "`n=== --scaffold-source-present ===" -ForegroundColor Cyan
    $ok = $true
    $ok = (Assert-File "driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h" "scaffold header") -and $ok
    $ok = (Assert-File "driver\appexhyper\appex_vmx_single_shot_scaffold.c" "scaffold source") -and $ok
    $results += @{"test" = "--scaffold-source-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-PlanStructPresent {
    Write-Host "`n=== --plan-struct-present ===" -ForegroundColor Cyan
    $ok = $true
    $h = Get-SourceLines "driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h"
    $ok = (Assert-True (($h | Select-String "APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN").Count -gt 0) "Plan struct defined") -and $ok
    $results += @{"test" = "--plan-struct-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-MetadataHelpersPresent {
    Write-Host "`n=== --metadata-helpers-present ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $h = Get-SourceLines "driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h"
    $fns = @('AppexVmxSingleShotScaffoldBuildPlanMetadataOnly',
             'AppexVmxSingleShotScaffoldValidatePlanMetadataOnly',
             'AppexVmxSingleShotScaffoldPoisonPlanMetadataOnly')
    foreach ($f in $fns) {
        $ok = (Assert-True (($s | Select-String $f).Count -gt 0) "$f impl") -and $ok
        $ok = (Assert-True (($h | Select-String $f).Count -gt 0) "$f decl") -and $ok
    }
    $results += @{"test" = "--metadata-helpers-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-HostStackContractLinked {
    Write-Host "`n=== --host-stack-contract-linked ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceRaw "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True ($s -match 'HostStackPresent\s*=\s*1') "HostStackPresent=1") -and $ok
    $ok = (Assert-True ($s -match 'HostStackValid\s*=\s*1') "HostStackValid=1") -and $ok
    $results += @{"test" = "--host-stack-contract-linked"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-PreparedRspContractLinked {
    Write-Host "`n=== --prepared-rsp-contract-linked ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True (($s | Select-String "PreparedHostRspSource").Count -gt 0) "PreparedRsp source linked") -and $ok
    $results += @{"test" = "--prepared-rsp-contract-linked"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-VmcsWriteHelperNotExecuted {
    Write-Host "`n=== --vmcs-write-helper-not-executed ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True (($s | Select-String "VmcsHostRspWriteHelperAvailable").Count -gt 0) "Helper available flag") -and $ok
    $ok = (Assert-True (($s | Select-String "VmcsHostRspWriteExecuted\s*=\s*0").Count -gt 0) "Write not executed") -and $ok
    $results += @{"test" = "--vmcs-write-helper-not-executed"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-AsmSymbolsNotExecuted {
    Write-Host "`n=== --asm-symbols-not-executed ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $syms = @('AsmSaveGprsSymbolAvailable', 'AsmRestoreGprsSymbolAvailable',
              'AsmEntryStubSymbolAvailable', 'AsmExitStubSymbolAvailable')
    foreach ($sym in $syms) {
        $ok = (Assert-True (($s | Select-String $sym).Count -gt 0) "$sym flag") -and $ok
    }
    $ok = (Assert-True (($s | Select-String "AsmStubExecuted\s*=\s*0").Count -gt 0) "ASM stubs not executed") -and $ok
    $results += @{"test" = "--asm-symbols-not-executed"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-SingleShotPlanContract {
    Write-Host "`n=== --single-shot-plan-contract ===" -ForegroundColor Cyan
    $ok = $true
    $h = Get-SourceLines "driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h"
    $ok = (Assert-True (($h | Select-String "Old54LoopAbsent").Count -gt 0) "Old54LoopAbsent field") -and $ok
    $results += @{"test" = "--single-shot-plan-contract"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-RuntimeForbidden {
    Write-Host "`n=== --runtime-forbidden ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True (($s | Select-String "RuntimeForbidden\s*=\s*1").Count -gt 0) "RuntimeForbidden = 1") -and $ok
    $results += @{"test" = "--runtime-forbidden"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-CallerStackRejected {
    Write-Host "`n=== --caller-stack-rejected ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True (($s | Select-String "CallerStackRejected\s*=\s*1").Count -gt 0) "CallerStackRejected = 1") -and $ok
    $results += @{"test" = "--caller-stack-rejected"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-NoRuntimeCallers {
    Write-Host "`n=== --no-runtime-callers ===" -ForegroundColor Cyan
    $ok = $true
    $rf = @("driver\appexhyper\driver.c", "driver\appexhyper\appex_51v_entry0.c",
            "driver\appexhyper\appex_vcpu_lifecycle.c", "driver\appexhyper\inc\appexhyper.h")
    $syms = @('AppexVmxSingleShotScaffoldBuildPlanMetadataOnly',
              'AppexVmxSingleShotScaffoldValidatePlanMetadataOnly',
              'AppexVmxSingleShotScaffoldPoisonPlanMetadataOnly')
    foreach ($f in $rf) {
        $fp = Join-Path $RepoRoot $f
        if (Test-Path $fp) {
            $c = Get-Content $fp -Raw
            foreach ($s in $syms) {
                if ($c -match $s) {
                    Write-Host "[FAIL] $f calls $s" -ForegroundColor Red
                    $ok = $false
                }
            }
        }
    }
    if ($ok) { Write-Host "[PASS] No runtime callers" -ForegroundColor Green }
    $results += @{"test" = "--no-runtime-callers"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-NoVmxExecution {
    Write-Host "`n=== --no-vmx-execution ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceRaw "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True ($s -match 'VmxonExecuted\s*=\s*0') "Vmxon not executed") -and $ok
    $ok = (Assert-True ($s -match 'VmlaunchExecuted\s*=\s*0') "Vmlaunch not executed") -and $ok
    $ok = (Assert-True ($s -match 'VmresumeExecuted\s*=\s*0') "Vmresume not executed") -and $ok
    $results += @{"test" = "--no-vmx-execution"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-NoVmlaunchVmresume {
    Write-Host "`n=== --no-vmlaunch-vmresume ===" -ForegroundColor Cyan
    $ok = $true
    $s = Get-SourceLines "driver\appexhyper\appex_vmx_single_shot_scaffold.c"
    $ok = (Assert-True (($s | Select-String "VmlaunchExecuted\s*=\s*0").Count -gt 0) "Vmlaunch not executed") -and $ok
    $ok = (Assert-True (($s | Select-String "VmresumeExecuted\s*=\s*0").Count -gt 0) "Vmresume not executed") -and $ok
    $results += @{"test" = "--no-vmlaunch-vmresume"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-NoOld54Loop {
    Write-Host "`n=== --no-old-54-loop ===" -ForegroundColor Cyan
    $ok = $true
    $fs = @("driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h",
            "driver\appexhyper\appex_vmx_single_shot_scaffold.c",
            "driver\appexhyper\driver.c",
            "driver\appexhyper\inc\appexhyper.h")
    $pats = @('g_54pack1AllowVcpuExitLoop', 'IOCTL_54_PACK1', '0x8E0')
    foreach ($f in $fs) {
        $fp = Join-Path $RepoRoot $f
        if (Test-Path $fp) {
            $c = Get-Content $fp -Raw
            foreach ($p in $pats) {
                if ($c -match $p) {
                    Write-Host "[FAIL] $f old 5.4: $p" -ForegroundColor Red
                    $ok = $false
                }
            }
        }
    }
    if ($ok) { Write-Host "[PASS] No old 5.4" -ForegroundColor Green }
    $results += @{"test" = "--no-old-54-loop"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-NoGplCopy {
    Write-Host "`n=== --no-gpl-copy-audit ===" -ForegroundColor Cyan
    $ok = $true
    $fs = @("driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h",
            "driver\appexhyper\appex_vmx_single_shot_scaffold.c")
    $gpl = @('GNU General Public License', 'Free Software Foundation', 'shvvmx', 'HVM_SAVE', 'VMM_STACK_SIZE')
    foreach ($f in $fs) {
        $fp = Join-Path $RepoRoot $f
        if (Test-Path $fp) {
            $c = Get-Content $fp -Raw
            foreach ($k in $gpl) {
                if ($c -match $k) {
                    Write-Host "[FAIL] $f GPL: $k" -ForegroundColor Red
                    $ok = $false
                }
            }
        }
    }
    if ($ok) { Write-Host "[PASS] No GPL code" -ForegroundColor Green }
    $results += @{"test" = "--no-gpl-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

function Test-NoExternalCodeCopy {
    Write-Host "`n=== --no-external-code-copy-audit ===" -ForegroundColor Cyan
    $ok = $true
    $fs = @("driver\appexhyper\inc\appex_vmx_single_shot_scaffold.h",
            "driver\appexhyper\appex_vmx_single_shot_scaffold.c")
    $ext = @('aehd_main', 'ShvVmxEntry', 'AsmVmmEntryPoint', 'entry_host_', 'entry_guest_', 'HvEnterFromGuest')
    foreach ($f in $fs) {
        $fp = Join-Path $RepoRoot $f
        if (Test-Path $fp) {
            $c = Get-Content $fp -Raw
            foreach ($k in $ext) {
                if ($c -match $k) {
                    Write-Host "[FAIL] $f external: $k" -ForegroundColor Red
                    $ok = $false
                }
            }
        }
    }
    if ($ok) { Write-Host "[PASS] No external code" -ForegroundColor Green }
    $results += @{"test" = "--no-external-code-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}
    return $ok
}

# ================= DISPATCH =================

$allTests = @{
    "headers-present"                = ${function:Test-HeadersPresent}
    "scaffold-source-present"        = ${function:Test-ScaffoldSourcePresent}
    "plan-struct-present"            = ${function:Test-PlanStructPresent}
    "metadata-helpers-present"       = ${function:Test-MetadataHelpersPresent}
    "host-stack-contract-linked"     = ${function:Test-HostStackContractLinked}
    "prepared-rsp-contract-linked"   = ${function:Test-PreparedRspContractLinked}
    "vmcs-write-helper-not-executed" = ${function:Test-VmcsWriteHelperNotExecuted}
    "asm-symbols-not-executed"       = ${function:Test-AsmSymbolsNotExecuted}
    "single-shot-plan-contract"      = ${function:Test-SingleShotPlanContract}
    "runtime-forbidden"              = ${function:Test-RuntimeForbidden}
    "caller-stack-rejected"          = ${function:Test-CallerStackRejected}
    "no-runtime-callers"             = ${function:Test-NoRuntimeCallers}
    "no-vmx-execution"               = ${function:Test-NoVmxExecution}
    "no-vmlaunch-vmresume"           = ${function:Test-NoVmlaunchVmresume}
    "no-old-54-loop"                 = ${function:Test-NoOld54Loop}
    "no-gpl-copy-audit"              = ${function:Test-NoGplCopy}
    "no-external-code-copy-audit"    = ${function:Test-NoExternalCodeCopy}
}

if ($Mode -eq "all") {
    foreach ($t in $allTests.Keys) { & $allTests[$t] }
} elseif ($allTests.ContainsKey($Mode)) {
    & $allTests[$Mode]
} else {
    Write-Host "Unknown mode: $Mode"
    exit 1
}

# ================= SUMMARY =================

Write-Host "`n=== SUMMARY ===" -ForegroundColor Cyan
$passed = $true
foreach ($r in $results) {
    $c = if ($r.status -eq "PASS") { "Green" } else { "Red" }
    Write-Host "[$($r.status)] $($r.test)" -ForegroundColor $c
    if ($r.status -ne "PASS") { $passed = $false }
}
if ($passed) {
    Write-Host "`n[PASS] All tests passed." -ForegroundColor Green
} else {
    Write-Host "`n[FAIL] Some tests failed." -ForegroundColor Red
}
if (-not $passed) { exit 1 }
exit 0
