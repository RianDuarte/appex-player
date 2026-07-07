<#
.SYNOPSIS
5.4-OSSREBASE5 — Source/audit-only test for VMCS HOST_RSP write helper.
No driver load, no VMX, no runtime.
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
    Write-Host "`n=== --headers-present ===" -ForegroundColor Cyan; $ok = $true
    $ok = (Assert-FileExists "driver\appexhyper\inc\appex_vmx_transition.h" "appex_vmx_transition.h") -and $ok
    $ok = (Assert-FileExists "driver\appexhyper\inc\appex_host_stack.h" "appex_host_stack.h") -and $ok
    $ok = (Assert-FileExists "driver\appexhyper\appex_host_stack.c" "appex_host_stack.c") -and $ok
    $results += @{"test" = "--headers-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-VmcsFieldConstant {
    Write-Host "`n=== --vmcs-field-constant ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition.h")
    $ok = (Assert-True (($hdr | Select-String "APPEX_VMCS_HOST_RSP_FIELD\s+0x00006C14").Count -gt 0) "APPEX_VMCS_HOST_RSP_FIELD = 0x6C14") -and $ok
    $results += @{"test" = "--vmcs-field-constant"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-WriteHelperPresent {
    Write-Host "`n=== --write-helper-present ===" -ForegroundColor Cyan; $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_host_stack.h")
    $ok = (Assert-True (($src | Select-String "AppexWriteVmcsHostRspPreparedValueIsolated").Count -gt 0) "Impl in .c") -and $ok
    $ok = (Assert-True (($hdr | Select-String "AppexWriteVmcsHostRspPreparedValueIsolated").Count -gt 0) "Decl in .h") -and $ok
    $results += @{"test" = "--write-helper-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-PreparedRspOnly {
    Write-Host "`n=== --prepared-rsp-only ===" -ForegroundColor Cyan; $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $checks = @(
        @{P = 'PreparedHostRspValid'; N = 'Validates PreparedHostRspValid' },
        @{P = 'PreparedHostRsp\s*==\s*0'; N = 'Rejects zero PreparedHostRsp' },
        @{P = 'hostRspValue\s*=\s*Context->PreparedHostRsp'; N = 'Uses PreparedHostRsp as value' },
        @{P = 'LastVmcsHostRspWriteValue\s*=\s*hostRspValue'; N = 'Records write value' }
    )
    foreach ($c in $checks) { $ok = (Assert-True (($src | Select-String $c.P).Count -gt 0) $c.N) -and $ok }
    $results += @{"test" = "--prepared-rsp-only"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-DedicatedStackSourceRequired {
    Write-Host "`n=== --dedicated-stack-source-required ===" -ForegroundColor Cyan; $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $ok = (Assert-True (($src | Select-String "PreparedHostRspSource.*DEDICATED_STACK").Count -gt 0) "Requires DEDICATED_STACK source") -and $ok
    $results += @{"test" = "--dedicated-stack-source-required"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-CallerStackRejected {
    Write-Host "`n=== --caller-stack-rejected ===" -ForegroundColor Cyan; $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $ok = (Assert-True (($src | Select-String "CallerRspRejected.*!=.*1").Count -gt 0) "Rejects if CallerRspRejected != 1") -and $ok
    $results += @{"test" = "--caller-stack-rejected"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-VmwriteIsolated {
    Write-Host "`n=== --vmwrite-isolated ===" -ForegroundColor Cyan; $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_host_stack.c")
    $checks = @(
        @{P = '__vmx_vmwrite'; N = '__vmx_vmwrite called in helper' },
        @{P = 'VmcsHostRspWriteHelperIsolated'; N = 'HelperIsolated flag set' },
        @{P = 'LastVmcsHostRspField.*APPEX_VMCS_HOST_RSP_FIELD'; N = 'Field encoding recorded' },
        @{P = 'STATUS_ACCESS_DENIED'; N = 'RuntimeForbidden returns ACCESS_DENIED' }
    )
    foreach ($c in $checks) { $ok = (Assert-True (($src | Select-String $c.P).Count -gt 0) $c.N) -and $ok }
    $results += @{"test" = "--vmwrite-isolated"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoRuntimeCallers {
    Write-Host "`n=== --no-runtime-callers ===" -ForegroundColor Cyan; $ok = $true
    $rf = @("driver\appexhyper\driver.c","driver\appexhyper\appex_51v_entry0.c","driver\appexhyper\appex_vcpu_lifecycle.c","driver\appexhyper\inc\appexhyper.h")
    foreach ($f in $rf) {
        $p = Join-Path $RepoRoot $f
        if (Test-Path $p) { $c = Get-Content $p -Raw; if ($c -match 'AppexWriteVmcsHostRspPreparedValueIsolated') { Write-Host "[FAIL] $f calls the helper" -ForegroundColor Red; $ok = $false } }
    }
    if ($ok) { Write-Host "[PASS] No runtime callers of write helper" -ForegroundColor Green }
    $results += @{"test" = "--no-runtime-callers"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoAsmChanges {
    Write-Host "`n=== --no-asm-changes ===" -ForegroundColor Cyan; $ok = $true
    $af = Get-ChildItem (Join-Path $RepoRoot "driver\appexhyper") -Filter "*.asm" -Name
    $gd = git -C $RepoRoot diff --name-only
    foreach ($a in $af) { if ($gd -match [regex]::Escape($a)) { Write-Host "[FAIL] ASM changed: $a" -ForegroundColor Red; $ok = $false } }
    if ($ok) { Write-Host "[PASS] No ASM changes" -ForegroundColor Green }
    $results += @{"test" = "--no-asm-changes"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoVmlaunchVmresume {
    Write-Host "`n=== --no-vmlaunch-vmresume ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c")
    $fb = @('\bVMLAUNCH\b','\bVMRESUME\b','\bVMXON\b','\bVMXOFF\b','\bVMPTRLD\b','\bVMCLEAR\b')
    $al = @('VmxonActive','VmcsActive','VmEntryInProgress','VmExitObserved')
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($pat in $fb) { $m = [regex]::Matches($c, $pat); foreach ($x in $m) { $match = $false; foreach ($a in $al) { if ($x.Value -eq $a) { $match = $true; break } }; if (-not $match) { Write-Host "[FAIL] $f contains: $($x.Value)" -ForegroundColor Red; $ok = $false } } } } }
    if ($ok) { Write-Host "[PASS] No VMLAUNCH/VMRESUME references" -ForegroundColor Green }
    $results += @{"test" = "--no-vmlaunch-vmresume"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoOld54Loop {
    Write-Host "`n=== --no-old-54-loop ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c","driver\appexhyper\driver.c","driver\appexhyper\inc\appexhyper.h")
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($pat in @('g_54pack1AllowVcpuExitLoop','IOCTL_54_PACK1','0x8E0','g_54pack1HardBlockAfterBsod')) { if ($c -match $pat) { Write-Host "[FAIL] $f contains old 5.4 ref: $pat" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No old 5.4 loop references" -ForegroundColor Green }
    $results += @{"test" = "--no-old-54-loop"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoGplCopy {
    Write-Host "`n=== --no-gpl-copy-audit ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c")
    $gpl = @('GNU General Public License','Free Software Foundation','shvvmx','shvvmxhv','SimpleVisor','HVM_SAVE','VmxExitHandler','doVmxExitHandler','VMM_STACK_SIZE')
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($k in $gpl) { if ($c -match $k) { Write-Host "[FAIL] $f matched GPL: $k" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No GPL/copied code detected" -ForegroundColor Green }
    $results += @{"test" = "--no-gpl-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoExternalCodeCopy {
    Write-Host "`n=== --no-external-code-copy-audit ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_transition.h","driver\appexhyper\inc\appex_host_stack.h","driver\appexhyper\appex_host_stack.c")
    $ext = @('aehd_main','aehdDeviceControl','vmx_vcpu_run','__asm_vmx_vcpu_run','ret_from_nonroot','vmx_return','ShvVmxEntry','AsmVmmEntryPoint','VmpSetupVmcs','entry_host_','entry_guest_','HvEnterFromGuest')
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($k in $ext) { if ($c -match $k) { Write-Host "[FAIL] $f contains external: $k" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No external code copied into driver" -ForegroundColor Green }
    $results += @{"test" = "--no-external-code-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Show-Summary {
    Write-Host "`n=== SUMMARY ===" -ForegroundColor Cyan; $all = $true
    foreach ($r in $results) { $c = if ($r.status -eq "PASS") { "Green" } else { "Red" }; Write-Host "[$($r.status)] $($r.test)" -ForegroundColor $c; if ($r.status -ne "PASS") { $all = $false } }
    if ($all) { Write-Host "`n[PASS] All tests passed." -ForegroundColor Green } else { Write-Host "`n[FAIL] Some tests failed." -ForegroundColor Red }; return $all
}

$allTests = @{
    "headers-present" = ${function:Test-HeadersPresent}
    "vmcs-field-constant" = ${function:Test-VmcsFieldConstant}
    "write-helper-present" = ${function:Test-WriteHelperPresent}
    "prepared-rsp-only" = ${function:Test-PreparedRspOnly}
    "dedicated-stack-source-required" = ${function:Test-DedicatedStackSourceRequired}
    "caller-stack-rejected" = ${function:Test-CallerStackRejected}
    "vmwrite-isolated" = ${function:Test-VmwriteIsolated}
    "no-runtime-callers" = ${function:Test-NoRuntimeCallers}
    "no-asm-changes" = ${function:Test-NoAsmChanges}
    "no-vmlaunch-vmresume" = ${function:Test-NoVmlaunchVmresume}
    "no-old-54-loop" = ${function:Test-NoOld54Loop}
    "no-gpl-copy-audit" = ${function:Test-NoGplCopy}
    "no-external-code-copy-audit" = ${function:Test-NoExternalCodeCopy}
}

if ($Mode -eq "all") { foreach ($t in $allTests.Keys) { & $allTests[$t] } }
elseif ($allTests.ContainsKey($Mode)) { & $allTests[$Mode] }
else { Write-Host "Unknown mode: $Mode"; exit 1 }

$passed = Show-Summary
if (-not $passed) { exit 1 }
exit 0
