<#
.SYNOPSIS
5.4-OSSREBASE2 — Source/Audit-only test for vCPU context and host stack scaffolding.
No driver load, no VMX, no runtime.
#>

param(
    [string]$Mode = "all",
    [string]$RepoRoot = "C:\Users\Rian\Desktop\appex player"
)

$exitCode = 0
$results = @()

function Assert-Equal {
    param($Expected, $Actual, $Name)
    if ($Expected -ne $Actual) {
        Write-Host "[FAIL] $Name : expected $Expected, got $Actual" -ForegroundColor Red
        return $false
    }
    Write-Host "[PASS] $Name" -ForegroundColor Green
    return $true
}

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

function Test-Constants {
    Write-Host "`n=== --constants ===" -ForegroundColor Cyan
    $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")

    $checks = @(
        @{Pattern = 'APPEX_HOST_STACK_SIZE\s+\(16 \* 1024\)'; Name = 'APPEX_HOST_STACK_SIZE = 16KB'},
        @{Pattern = 'APPEX_HOST_STACK_ALIGNMENT\s+16'; Name = 'APPEX_HOST_STACK_ALIGNMENT = 16'},
        @{Pattern = 'APPEX_HOST_STACK_CANARY_LOW\s+0x4150504558535441'; Name = 'APPEX_HOST_STACK_CANARY_LOW defined'},
        @{Pattern = 'APPEX_HOST_STACK_CANARY_HIGH\s+0x4150504558535442'; Name = 'APPEX_HOST_STACK_CANARY_HIGH defined'},
        @{Pattern = 'APPEX_VMX_CONTEXT_VERSION\s+0x0005000400020001'; Name = 'APPEX_VMX_CONTEXT_VERSION defined'},
        @{Pattern = 'APPEX_HOST_STACK_MAGIC\s+0x4B4354534F484058'; Name = 'APPEX_HOST_STACK_MAGIC defined'},
        @{Pattern = 'APPEX_VMX_TRANSITION_CONTEXT_MAGIC\s+0x4E4952544D565058'; Name = 'APPEX_VMX_TRANSITION_CONTEXT_MAGIC defined'},
        @{Pattern = 'APPEX_VCPU_RUN_CONTEXT_MAGIC\s+0x4E55524350565850'; Name = 'APPEX_VCPU_RUN_CONTEXT_MAGIC defined'},
        @{Pattern = 'APPEX_HOST_STACK_MIN_SIZE\s+16384'; Name = 'APPEX_HOST_STACK_MIN_SIZE = 16384'},
        @{Pattern = 'APPEX_VCPU_MODE_AUDIT_ONLY\s+0'; Name = 'APPEX_VCPU_MODE_AUDIT_ONLY = 0'},
        @{Pattern = 'APPEX_VCPU_MODE_SINGLE_SHOT\s+1'; Name = 'APPEX_VCPU_MODE_SINGLE_SHOT = 1'},
        @{Pattern = 'APPEX_VCPU_MODE_LOOP_TWO_EXIT\s+2'; Name = 'APPEX_VCPU_MODE_LOOP_TWO_EXIT = 2'},
        @{Pattern = 'APPEX_VCPU_MODE_LOOP_MULTI\s+3'; Name = 'APPEX_VCPU_MODE_LOOP_MULTI = 3'}
    )

    foreach ($check in $checks) {
        $found = ($hdr | Select-String -Pattern $check.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $check.Name) -and $ok
    }

    $results += @{"test" = "--constants"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-StructLayout {
    Write-Host "`n=== --struct-layout ===" -ForegroundColor Cyan
    $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")

    $structs = @(
        @{Name = 'APPEX_HOST_STACK'; Pattern = 'typedef struct _APPEX_HOST_STACK'},
        @{Name = 'APPEX_VMX_TRANSITION_FLAGS'; Pattern = 'typedef struct _APPEX_VMX_TRANSITION_FLAGS'},
        @{Name = 'APPEX_VMX_TRANSITION_CONTEXT'; Pattern = 'typedef struct _APPEX_VMX_TRANSITION_CONTEXT'},
        @{Name = 'APPEX_VCPU_RUN_FLAGS'; Pattern = 'typedef struct _APPEX_VCPU_RUN_FLAGS'},
        @{Name = 'APPEX_VCPU_RUN_CONTEXT'; Pattern = 'typedef struct _APPEX_VCPU_RUN_CONTEXT'}
    )

    foreach ($s in $structs) {
        $found = ($hdr | Select-String -Pattern $s.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name "$($s.Name) struct defined") -and $ok
    }

    $results += @{"test" = "--struct-layout"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-MetadataInit {
    Write-Host "`n=== --metadata-init ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")

    $fns = @(
        @{Name = 'AppexHostStackInitMetadataOnly'; Pattern = 'AppexHostStackInitMetadataOnly'},
        @{Name = 'AppexHostStackValidateMetadataOnly'; Pattern = 'AppexHostStackValidateMetadataOnly'},
        @{Name = 'AppexHostStackPoisonMetadataOnly'; Pattern = 'AppexHostStackPoisonMetadataOnly'},
        @{Name = 'AppexVmxTransitionContextInitMetadataOnly'; Pattern = 'AppexVmxTransitionContextInitMetadataOnly'},
        @{Name = 'AppexVmxTransitionContextValidateMetadataOnly'; Pattern = 'AppexVmxTransitionContextValidateMetadataOnly'},
        @{Name = 'AppexVcpuRunContextInitMetadataOnly'; Pattern = 'AppexVcpuRunContextInitMetadataOnly'},
        @{Name = 'AppexVcpuRunContextValidateMetadataOnly'; Pattern = 'AppexVcpuRunContextValidateMetadataOnly'}
    )

    foreach ($fn in $fns) {
        $found = ($src | Select-String -Pattern $fn.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name "$($fn.Name) implemented") -and $ok
    }

    $results += @{"test" = "--metadata-init"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoRuntimeReferences {
    Write-Host "`n=== --no-runtime-references ===" -ForegroundColor Cyan
    $ok = $true

    $files = @(
        "driver\appexhyper\inc\appex_vmx_transition.h",
        "driver\appexhyper\inc\appex_host_stack.h",
        "driver\appexhyper\appex_host_stack.c"
    )

    $forbiddenPatterns = @(
        '__vmx_vmlaunch',
        '__vmx_vmresume',
        '\bVMLAUNCH\b',
        '\bVMRESUME\b',
        '\bVMXON\b',
        '\bVMXOFF\b',
        '\bVMPTRLD\b',
        '\bVMCLEAR\b',
        'g_54pack1AllowVcpuExitLoop',
        'IOCTL_APPEX_54_PACK1_VCPU_EXIT_LOOP',
        '0x8E0',
        'g_54pack1HardBlockAfterBsod'
    )

    $allowList = @(
        'VmxonActive',
        'VmcsActive',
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
        Write-Host "[PASS] No runtime/VMX references in new files" -ForegroundColor Green
    }

    $results += @{"test" = "--no-runtime-references"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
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
        'GPL',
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

# Main dispatch
$allTests = @{
    "headers-present" = ${function:Test-HeadersPresent}
    "constants"       = ${function:Test-Constants}
    "struct-layout"   = ${function:Test-StructLayout}
    "metadata-init"   = ${function:Test-MetadataInit}
    "no-runtime-references" = ${function:Test-NoRuntimeReferences}
    "no-gpl-copy-audit" = ${function:Test-NoGplCopy}
}

if ($Mode -eq "all") {
    foreach ($t in $allTests.Keys) { & $allTests[$t] }
} elseif ($allTests.ContainsKey($Mode)) {
    & $allTests[$Mode]
} else {
    Write-Host "Unknown mode: $Mode. Valid modes: all, $($allTests.Keys -join ', ')"
    exit 1
}

$passed = Show-Summary
if (-not $passed) { exit 1 }
exit 0
