<#
.SYNOPSIS
5.4-OSSREBASE4 — Source/audit-only test for PrepareHostRsp helper.
No driver load, no VMX, no VMCS write.
#>

param(
    [string]$Mode = "all",
    [string]$RepoRoot = "C:\Users\Rian\Desktop\appex player"
)

$results = @()

function Assert-True {
    param($Actual, $Name)
    if (-not $Actual) { Write-Host "[FAIL] $Name" -ForegroundColor Red; return $false }
    Write-Host "[PASS] $Name" -ForegroundColor Green; return $true
}

function Assert-FileExists {
    param($Path, $Name)
    $fullPath = Join-Path $RepoRoot $Path
    if (-not (Test-Path $fullPath)) { Write-Host "[FAIL] $Name : $fullPath not found" -ForegroundColor Red; return $false }
    Write-Host "[PASS] $Name : $fullPath exists" -ForegroundColor Green; return $true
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

function Test-PrepareHelperPresent {
    Write-Host "`n=== --prepare-helper-present ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_host_stack.h")
    $ok = (Assert-True -Actual (($src | Select-String "AppexPrepareVmcsHostRspMetadataOnly").Count -gt 0) -Name "Impl in appex_host_stack.c") -and $ok
    $ok = (Assert-True -Actual (($hdr | Select-String "AppexPrepareVmcsHostRspMetadataOnly").Count -gt 0) -Name "Decl in appex_host_stack.h") -and $ok
    $results += @{"test" = "--prepare-helper-present"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-SimpleVisorReferenceRecorded {
    Write-Host "`n=== --simplevisor-reference-recorded ===" -ForegroundColor Cyan
    $ok = $true
    $doc = Get-Content (Join-Path $RepoRoot "docs\5.4-OSSREBASE1B-windows-vtx-source-transplant-audit.md") -Raw
    $ok = (Assert-True -Actual ($doc -match "SimpleVisor.*HOST_RSP" -or $doc -match "SimpleVisor.*HostRsp") -Name "SimpleVisor HOST_RSP reference in audit doc") -and $ok
    $results += @{"test" = "--simplevisor-reference-recorded"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-DedicatedStackSourceOnly {
    Write-Host "`n=== --dedicated-stack-source-only ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $checks = @(
        @{Pattern = 'PreparedHostRspSource.*DEDICATED_STACK'; Name = 'Source set to DEDICATED_STACK'},
        @{Pattern = 'AppexHostStackGetVmcsHostRspCandidate'; Name = 'Candidate from GetVmcsHostRspCandidate'},
        @{Pattern = 'AppexHostStackValidateRspCandidate'; Name = 'Candidate validated'},
        @{Pattern = 'PreparedHostRsp\s*=\s*candidateRsp'; Name = 'PreparedHostRsp = candidate'},
        @{Pattern = 'LastHostRsp\s*=\s*candidateRsp'; Name = 'LastHostRsp updated'}
    )
    foreach ($c in $checks) {
        $found = ($src | Select-String -Pattern $c.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $c.Name) -and $ok
    }
    $results += @{"test" = "--dedicated-stack-source-only"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-CallerStackRejected {
    Write-Host "`n=== --caller-stack-rejected ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")
    $checks = @(
        @{Pattern = 'CallerRspRejected\s*=\s*1'; Name = 'CallerRspRejected flag set'},
        @{Pattern = 'APPEX_HOST_RSP_SOURCE_CALLER_STACK'; Name = 'CALLER_STACK constant defined'}
    )
    foreach ($c in $checks) {
        $found = (($src + $hdr) | Select-String -Pattern $c.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $c.Name) -and $ok
    }
    $forbidden = @('__readrsp.*PreparedHostRsp', 'caller.*RSP.*PreparedHostRsp')
    foreach ($p in $forbidden) {
        if ($src -cmatch $p) { Write-Host "[FAIL] Caller RSP used as PreparedHostRsp source" -ForegroundColor Red; $ok = $false }
    }
    $results += @{"test" = "--caller-stack-rejected"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-VmcsWriteForbidden {
    Write-Host "`n=== --vmcs-write-forbidden ===" -ForegroundColor Cyan
    $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")
    $checks = @(
        @{Pattern = 'VmcsHostRspWriteForbidden'; Name = 'VmcsHostRspWriteForbidden flag defined/used'}
    )
    foreach ($c in $checks) {
        $found = (($src + $hdr) | Select-String -Pattern $c.Pattern).Count -gt 0
        $ok = (Assert-True -Actual $found -Name $c.Name) -and $ok
    }
    $forbidden = @('__vmx_vmwrite', 'vmwrite', 'VMCS_HOST_RSP')
    foreach ($p in $forbidden) {
        if ($src -cmatch $p) { Write-Host "[FAIL] VMCS write found in appex_host_stack.c" -ForegroundColor Red; $ok = $false }
    }
    $results += @{"test" = "--vmcs-write-forbidden"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoRuntimeCallers {
    Write-Host "`n=== --no-runtime-callers ===" -ForegroundColor Cyan
    $ok = $true
    $runtimeFiles = @("driver\appexhyper\driver.c","driver\appexhyper\appex_51v_entry0.c","driver\appexhyper\appex_vcpu_lifecycle.c","driver\appexhyper\inc\appexhyper.h")
    foreach ($file in $runtimeFiles) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw
        if ($content -match 'AppexPrepareVmcsHostRspMetadataOnly') {
            Write-Host "[FAIL] $file calls AppexPrepareVmcsHostRspMetadataOnly" -ForegroundColor Red; $ok = $false
        }
    }
    if ($ok) { Write-Host "[PASS] No runtime callers of PrepareVmcsHostRsp" -ForegroundColor Green }
    $results += @{"test" = "--no-runtime-callers"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoAsmChanges {
    Write-Host "`n=== --no-asm-changes ===" -ForegroundColor Cyan
    $ok = $true
    $asmFiles = Get-ChildItem (Join-Path $RepoRoot "driver\appexhyper") -Filter "*.asm" -Name
    $gitDiff = git -C $RepoRoot diff --name-only
    foreach ($asm in $asmFiles) {
        if ($gitDiff -match [regex]::Escape($asm)) {
            Write-Host "[FAIL] ASM file changed: $asm" -ForegroundColor Red; $ok = $false
        }
    }
    if ($ok) { Write-Host "[PASS] No ASM file changes" -ForegroundColor Green }
    $results += @{"test" = "--no-asm-changes"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoVmxReferences {
    Write-Host "`n=== --no-vmx-references ===" -ForegroundColor Cyan
    $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c")
    $forbidden = @('\bVMLAUNCH\b','\bVMRESUME\b','\bVMXON\b','\bVMXOFF\b','\bVMPTRLD\b','\bVMCLEAR\b','g_54pack1AllowVcpuExitLoop','IOCTL_54_PACK1','0x8E0')
    $allowList = @('VmEntryInProgress','VmExitObserved','VmcsHostRspPrepared','LastVmInstructionError','VmxonActive','VmcsActive')
    foreach ($file in $files) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw
        foreach ($pattern in $forbidden) {
            $matches = [regex]::Matches($content, $pattern)
            foreach ($m in $matches) {
                $matched = $false
                foreach ($allow in $allowList) { if ($m.Value -eq $allow) { $matched = $true; break } }
                if (-not $matched) { Write-Host "[FAIL] $file contains forbidden: $($m.Value)" -ForegroundColor Red; $ok = $false }
            }
        }
    }
    if ($ok) { Write-Host "[PASS] No VMX instruction references" -ForegroundColor Green }
    $results += @{"test" = "--no-vmx-references"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoGplCopy {
    Write-Host "`n=== --no-gpl-copy-audit ===" -ForegroundColor Cyan
    $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c")
    $gpl = @('GNU General Public License','Free Software Foundation','shvvmx','shvvmxhv','SimpleVisor','HVM_SAVE','VmxExitHandler','doVmxExitHandler','StartVMX','VMM_STACK_SIZE')
    foreach ($file in $files) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw
        foreach ($k in $gpl) { if ($content -match $k) { Write-Host "[FAIL] $file matched GPL/copied: $k" -ForegroundColor Red; $ok = $false } }
    }
    if ($ok) { Write-Host "[PASS] No GPL/copied code detected" -ForegroundColor Green }
    $results += @{"test" = "--no-gpl-copy-audit"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Test-NoExternalCodeCopy {
    Write-Host "`n=== --no-external-code-copy-audit ===" -ForegroundColor Cyan
    $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c")
    $extCode = @('aehd_main','aehdDeviceControl','vmx_vcpu_run','__asm_vmx_vcpu_run','ret_from_nonroot','vmx_return','ShvVmxEntry','AsmVmmEntryPoint','VmpSetupVmcs','entry_host_','entry_guest_','HvEnterFromGuest')
    foreach ($file in $files) {
        $fullPath = Join-Path $RepoRoot $file
        if (-not (Test-Path $fullPath)) { continue }
        $content = Get-Content $fullPath -Raw
        foreach ($k in $extCode) { if ($content -match $k) { Write-Host "[FAIL] $file contains external code reference: $k" -ForegroundColor Red; $ok = $false } }
    }
    if ($ok) { Write-Host "[PASS] No external code copied into driver" -ForegroundColor Green }
    $results += @{"test" = "--no-external-code-copy-audit"; "status" = if ($ok) {"PASS"} else {"FAIL"}}
    return $ok
}

function Show-Summary {
    Write-Host "`n=== SUMMARY ===" -ForegroundColor Cyan
    $allPass = $true
    foreach ($r in $results) {
        $c = if ($r.status -eq "PASS") {"Green"} else {"Red"}
        Write-Host "[$($r.status)] $($r.test)" -ForegroundColor $c
        if ($r.status -ne "PASS") { $allPass = $false }
    }
    if ($allPass) { Write-Host "`n[PASS] All tests passed." -ForegroundColor Green } else { Write-Host "`n[FAIL] Some tests failed." -ForegroundColor Red }
    return $allPass
}

$allTests = @{
    "headers-present" = ${function:Test-HeadersPresent}
    "prepare-helper-present" = ${function:Test-PrepareHelperPresent}
    "simplevisor-reference-recorded" = ${function:Test-SimpleVisorReferenceRecorded}
    "dedicated-stack-source-only" = ${function:Test-DedicatedStackSourceOnly}
    "caller-stack-rejected" = ${function:Test-CallerStackRejected}
    "vmcs-write-forbidden" = ${function:Test-VmcsWriteForbidden}
    "no-runtime-callers" = ${function:Test-NoRuntimeCallers}
    "no-asm-changes" = ${function:Test-NoAsmChanges}
    "no-vmx-references" = ${function:Test-NoVmxReferences}
    "no-gpl-copy-audit" = ${function:Test-NoGplCopy}
    "no-external-code-copy-audit" = ${function:Test-NoExternalCodeCopy}
}

if ($Mode -eq "all") { foreach ($t in $allTests.Keys) { & $allTests[$t] } }
elseif ($allTests.ContainsKey($Mode)) { & $allTests[$Mode] }
else { Write-Host "Unknown mode: $Mode"; exit 1 }

$passed = Show-Summary
if (-not $passed) { exit 1 }
exit 0
