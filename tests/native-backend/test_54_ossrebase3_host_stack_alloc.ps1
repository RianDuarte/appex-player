<#
.SYNOPSIS
5.4-OSSREBASE3 — Source/Audit-only test for dedicated host stack allocation.
No driver load, no VMX, no runtime.
#>

param(
    [string]$Mode = "all",
    [string]$RepoRoot = "C:\Users\Rian\Desktop\appex player"
)

$exitCode = 0
$results = @()

function Assert-True {
    param($Actual, $Name)
    if (-not $Actual) {
        Write-Host "[FAIL] $Name" -ForegroundColor Red
        return $false
    }
    Write-Host "[PASS] $Name" -ForegroundColor Green
    return $true
}

function Assert-FileExists {
    param($Path, $Name)
    $fullPath = Join-Path $RepoRoot $Path
    if (-not (Test-Path $fullPath)) {
        Write-Host "[FAIL] $Name : $fullPath not found" -ForegroundColor Red
        return $false
    }
    Write-Host "[PASS] $Name : $fullPath exists" -ForegroundColor Green
    return $true
}

function Test-HeadersPresent {
    Write-Host "`n=== --headers-present ===" -ForegroundColor Cyan
    $ok = $true
    $ok = (Assert-FileExists "driver\appexhyper\inc\appex_vmx_transition.h" "appex_vmx_transition.h") -and $ok
    $ok = (Assert-FileExists "driver\appexhyper\inc\appex_host_stack.h" "appex_host_stack.h") -and $ok
    $ok = (Assert-FileExists "driver\appexhyper\appex_host_stack.c" "appex_host_stack.c") -and $ok
    $results += @{"test" = "--headers-present"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-AllocationFunctionsPresent {
    Write-Host "`n=== --allocation-functions-present ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_host_stack.h")

    $functions = @(
        'AppexHostStackAllocateDedicated',
        'AppexHostStackValidateDedicated',
        'AppexHostStackFreeDedicated',
        'AppexHostStackGetVmcsHostRspCandidate',
        'AppexHostStackValidateRspCandidate'
    )

    foreach ($fn in $functions) {
        $inSrc = ($src | Select-String -Pattern $fn).Count -gt 0
        $inHdr = ($hdr | Select-String -Pattern $fn).Count -gt 0
        $ok = (Assert-True -Actual ($inSrc -and $inHdr) -Name "$fn declared+implemented") -and $ok
    }

    $results += @{"test" = "--allocation-functions-present"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-BoundsAndAlignment {
    Write-Host "`n=== --bounds-and-alignment ===" -ForegroundColor Cyan
    $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")

    $checks = @(
        @{Pattern = 'APPEX_HOST_STACK_MIN_SIZE\s+16384'; Name = 'MIN_SIZE = 16384'},
        @{Pattern = 'APPEX_HOST_STACK_MAX_SIZE\s+65536'; Name = 'MAX_SIZE = 65536'},
        @{Pattern = 'APPEX_HOST_STACK_DEFAULT_SIZE\s+16384'; Name = 'DEFAULT_SIZE = 16384'},
        @{Pattern = 'APPEX_HOST_STACK_ALIGNMENT\s+16'; Name = 'ALIGNMENT = 16'},
        @{Pattern = 'alignedStackBottom'; Name = 'StackBottom alignment in alloc'},
        @{Pattern = 'alignedStackTop'; Name = 'StackTop alignment in alloc'},
        @{Pattern = 'StackBottom.*>=.*StackTop'; Name = 'StackBottom < StackTop check'},
        @{Pattern = 'StackTop.*0xF.*!=.*0'; Name = 'StackTop 16-byte alignment check'}
    )

    foreach ($check in $checks) {
        $found = (($hdr + $src) | Select-String -Pattern $check.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $check.Name) -and $ok
    }

    $results += @{"test" = "--bounds-and-alignment"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-CanaryContract {
    Write-Host "`n=== --canary-contract ===" -ForegroundColor Cyan
    $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")

    $checks = @(
        @{Pattern = 'APPEX_HOST_STACK_CANARY_LOW\s+0x4150504558535441'; Name = 'CANARY_LOW defined'},
        @{Pattern = 'APPEX_HOST_STACK_CANARY_HIGH\s+0x4150504558535442'; Name = 'CANARY_HIGH defined'},
        @{Pattern = 'CanaryOffsetLow\s*=\s*alignedStackBottom'; Name = 'CanaryLow written in alloc'},
        @{Pattern = 'CanaryOffsetHigh\s*=\s*alignedStackTop'; Name = 'CanaryHigh written in alloc'},
        @{Pattern = 'volatile UINT64\*\)Stack->CanaryOffsetLow'; Name = 'CanaryLow memory write'},
        @{Pattern = 'volatile UINT64\*\)Stack->CanaryOffsetHigh'; Name = 'CanaryHigh memory write'},
        @{Pattern = 'CanaryOffsetLow.*!=.*StackBottom'; Name = 'CanaryLow offset validate'},
        @{Pattern = 'CanaryOffsetHigh.*!=.*StackTop'; Name = 'CanaryHigh offset validate'}
    )

    foreach ($check in $checks) {
        $found = (($hdr + $src) | Select-String -Pattern $check.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $check.Name) -and $ok
    }

    $results += @{"test" = "--canary-contract"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-FreePoisonContract {
    Write-Host "`n=== --free-poison-contract ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")

    $checks = @(
        @{Pattern = 'AppexHostStackFreeDedicated'; Name = 'Free function exists'},
        @{Pattern = 'RtlFillMemory.*APPEX_HOST_STACK_POISON_PATTERN'; Name = 'Memory poisoned on free'},
        @{Pattern = 'Poisoned\s*=\s*1'; Name = 'Poisoned flag set'},
        @{Pattern = 'Freed\s*=\s*1'; Name = 'Freed flag set'},
        @{Pattern = 'ExFreePoolWithTag'; Name = 'Pool freed'},
        @{Pattern = 'Freed.*!=.*0'; Name = 'Double-free guard'}
    )

    foreach ($check in $checks) {
        $found = ($src | Select-String -Pattern $check.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $check.Name) -and $ok
    }

    $results += @{"test" = "--free-poison-contract"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-VmcsRspCandidateOnly {
    Write-Host "`n=== --vmcs-rsp-candidate-only ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")

    $checks = @(
        @{Pattern = 'AppexHostStackGetVmcsHostRspCandidate'; Name = 'GetVmcsHostRspCandidate exists'},
        @{Pattern = 'return Stack->StackTop'; Name = 'Candidate returns StackTop'},
        @{Pattern = 'AppexHostStackValidateRspCandidate'; Name = 'ValidateRspCandidate exists'}
    )

    foreach ($check in $checks) {
        $found = ($src | Select-String -Pattern $check.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $check.Name) -and $ok
    }

    $forbidden = @('__vmx_vmwrite', 'vmwrite', 'VMCS_HOST_RSP', 'HOST_RSP')
    foreach ($pat in $forbidden) {
        if ($src -cmatch $pat) {
            Write-Host "[FAIL] Candidate function contains VMCS write: $pat" -ForegroundColor Red
            $ok = $false
        }
    }
    if ($ok) {
        Write-Host "[PASS] No VMCS write in candidate functions" -ForegroundColor Green
    }

    $results += @{"test" = "--vmcs-rsp-candidate-only"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoRuntimeCallers {
    Write-Host "`n=== --no-runtime-callers ===" -ForegroundColor Cyan
    $ok = $true

    $runtimeFiles = @(
        "driver\appexhyper\driver.c",
        "driver\appexhyper\appex_51v_entry0.c",
        "driver\appexhyper\appex_vcpu_lifecycle.c",
        "driver\appexhyper\inc\appexhyper.h"
    )

    $newFunctions = @(
        'AppexHostStackAllocateDedicated',
        'AppexHostStackFreeDedicated',
        'AppexHostStackValidateDedicated',
        'AppexHostStackGetVmcsHostRspCandidate',
        'AppexHostStackValidateRspCandidate'
    )

    foreach ($file in $runtimeFiles) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw
        foreach ($fn in $newFunctions) {
            if ($content -match $fn) {
                Write-Host "[FAIL] $file calls $fn (runtime isolation broken)" -ForegroundColor Red
                $ok = $false
            }
        }
    }

    if ($ok) {
        Write-Host "[PASS] No runtime callers of new allocation helpers" -ForegroundColor Green
    }

    $results += @{"test" = "--no-runtime-callers"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoVmxReferences {
    Write-Host "`n=== --no-vmx-references ===" -ForegroundColor Cyan
    $ok = $true

    $files = @(
        "driver\appexhyper\inc\appex_vmx_transition.h",
        "driver\appexhyper\inc\appex_host_stack.h",
        "driver\appexhyper\appex_host_stack.c"
    )

    $forbiddenPatterns = @(
        '__vmx_vmlaunch',
        '__vmx_vmresume',
        '__vmx_vmwrite',
        '\bVMLAUNCH\b',
        '\bVMRESUME\b',
        '\bVMXOFF\b',
        '\bVMPTRLD\b',
        '\bVMCLEAR\b',
        'g_54pack1AllowVcpuExitLoop',
        'IOCTL_APPEX_54_PACK1_VCPU_EXIT_LOOP',
        '0x8E0',
        'g_54pack1HardBlockAfterBsod'
    )

    $allowList = @(
        'VmEntryInProgress',
        'VmExitObserved',
        'VmcsHostRspPrepared',
        'LastVmInstructionError'
    )

    foreach ($file in $files) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw

        foreach ($pattern in $forbiddenPatterns) {
            $matches = [regex]::Matches($content, $pattern)
            foreach ($m in $matches) {
                $matched = $false
                foreach ($allow in $allowList) {
                    if ($m.Value -eq $allow) { $matched = $true; break }
                }
                if (-not $matched) {
                    Write-Host "[FAIL] $file contains forbidden reference: $($m.Value)" -ForegroundColor Red
                    $ok = $false
                }
            }
        }
    }

    if ($ok) {
        Write-Host "[PASS] No VMX instruction references in new files" -ForegroundColor Green
    }

    $results += @{"test" = "--no-vmx-references"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoGplCopy {
    Write-Host "`n=== --no-gpl-copy-audit ===" -ForegroundColor Cyan
    $ok = $true

    $files = @(
        "driver\appexhyper\inc\appex_vmx_transition.h",
        "driver\appexhyper\inc\appex_host_stack.h",
        "driver\appexhyper\appex_host_stack.c"
    )

    $gplKeywords = @(
        'GNU General Public License',
        'Free Software Foundation',
        'aehd_main',
        'aehdDeviceControl',
        'vmx_vcpu_run',
        '__asm_vmx_vcpu_run',
        'ret_from_nonroot',
        'vmx_return',
        'KVM',
        'kvm_vcpu',
        'vcpu_vmx',
        'kvm_run',
        'kvm_main',
        'kvm_host',
        'AEHD'
    )

    foreach ($file in $files) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw

        foreach ($keyword in $gplKeywords) {
            if ($content -match $keyword) {
                Write-Host "[FAIL] $file may contain GPL/copied code: matched '$keyword'" -ForegroundColor Red
                $ok = $false
            }
        }
    }

    if ($ok) {
        Write-Host "[PASS] No GPL/copied code detected in new files" -ForegroundColor Green
    }

    $results += @{"test" = "--no-gpl-copy-audit"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Show-Summary {
    Write-Host "`n=== SUMMARY ===" -ForegroundColor Cyan
    $allPass = $true
    foreach ($r in $results) {
        $color = if ($r.status -eq "PASS") { "Green" } else { "Red" }
        Write-Host "[$($r.status)] $($r.test)" -ForegroundColor $color
        if ($r.status -ne "PASS") { $allPass = $false }
    }

    if ($allPass) {
        Write-Host "`n[PASS] All tests passed." -ForegroundColor Green
    } else {
        Write-Host "`n[FAIL] Some tests failed." -ForegroundColor Red
    }
    return $allPass
}

$allTests = @{
    "headers-present"           = ${function:Test-HeadersPresent}
    "allocation-functions-present" = ${function:Test-AllocationFunctionsPresent}
    "bounds-and-alignment"      = ${function:Test-BoundsAndAlignment}
    "canary-contract"           = ${function:Test-CanaryContract}
    "free-poison-contract"      = ${function:Test-FreePoisonContract}
    "vmcs-rsp-candidate-only"   = ${function:Test-VmcsRspCandidateOnly}
    "no-runtime-callers"        = ${function:Test-NoRuntimeCallers}
    "no-vmx-references"         = ${function:Test-NoVmxReferences}
    "no-gpl-copy-audit"         = ${function:Test-NoGplCopy}
}

if ($Mode -eq "all") {
    foreach ($t in $allTests.Keys) { & $allTests[$t] }
} elseif ($allTests.ContainsKey($Mode)) {
    & $allTests[$Mode]
} else {
    Write-Host "Unknown mode: $Mode."
    exit 1
}

$passed = Show-Summary
if (-not $passed) { exit 1 }
exit 0
