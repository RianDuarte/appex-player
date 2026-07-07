<#
.SYNOPSIS
5.4-FRANKENPORT1 — Source/audit-only test for VMX transition frame contract.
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
    $ok = (Assert-FileExists "driver\appexhyper\inc\appex_vmx_frame.h" "appex_vmx_frame.h") -and $ok
    $ok = (Assert-FileExists "driver\appexhyper\appex_vmx_frame.c" "appex_vmx_frame.c") -and $ok
    $results += @{"test" = "--headers-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-FrameStructsPresent {
    Write-Host "`n=== --frame-structs-present ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h")
    $structs = @('APPEX_VMX_GPR_FRAME','APPEX_VMX_EXIT_FRAME','APPEX_VMX_ENTRY_FRAME','APPEX_VMX_TRANSITION_FRAME_LAYOUT')
    foreach ($s in $structs) {
        $ok = (Assert-True (($hdr | Select-String "typedef struct _$s").Count -gt 0) "$s struct defined") -and $ok
    }
    $results += @{"test" = "--frame-structs-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-GprFrameComplete {
    Write-Host "`n=== --gpr-frame-complete ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h")
    $gprs = @('Rax','Rbx','Rcx','Rdx','Rsi','Rdi','Rbp','Rsp','R8','R9','R10','R11','R12','R13','R14','R15','Rflags')
    foreach ($r in $gprs) {
        $ok = (Assert-True (($hdr | Select-String "$r;").Count -gt 0) "GPR $r") -and $ok
    }
    $results += @{"test" = "--gpr-frame-complete"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-EntryFrameContract {
    Write-Host "`n=== --entry-frame-contract ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h")
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_frame.c")
    $ok = (Assert-True (($hdr | Select-String "PreparedHostRsp").Count -gt 0) "Entry has PreparedHostRsp") -and $ok
    $ok = (Assert-True (($hdr | Select-String "CallerRspRejected").Count -gt 0) "Entry has CallerRspRejected") -and $ok
    $ok = (Assert-True (($src | Select-String "HostRspFromDedicatedStack").Count -gt 0) "Init sets HostRspFromDedStack") -and $ok
    $results += @{"test" = "--entry-frame-contract"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-ExitFrameContract {
    Write-Host "`n=== --exit-frame-contract ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h")
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_frame.c")
    $ok = (Assert-True (($hdr | Select-String "FrameOnDedicatedStack").Count -gt 0) "Exit has FrameOnDedicatedStack") -and $ok
    $ok = (Assert-True (($hdr | Select-String "CanaryLow").Count -gt 0) "Exit has canaries") -and $ok
    $ok = (Assert-True (($src | Select-String "FrameOnDedicatedStack\s*=\s*1").Count -gt 0) "Init sets FrameOnDedicatedStack=1") -and $ok
    $ok = (Assert-True (($src | Select-String "CallerStackRejected\s*=\s*1").Count -gt 0) "Init sets CallerStackRejected=1") -and $ok
    $results += @{"test" = "--exit-frame-contract"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-LayoutContract {
    Write-Host "`n=== --layout-contract ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h")
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_frame.c")
    $ok = (Assert-True (($hdr | Select-String "HostStackVa").Count -gt 0) "Layout has HostStackVa") -and $ok
    $ok = (Assert-True (($hdr | Select-String "FrameTotalSize").Count -gt 0) "Layout has FrameTotalSize") -and $ok
    $ok = (Assert-True (($src | Select-String "HostStackVa\s*=\s*Stack->StackVa").Count -gt 0) "Layout uses StackVa") -and $ok
    $results += @{"test" = "--layout-contract"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-DedicatedStackFrameOnly {
    Write-Host "`n=== --dedicated-stack-frame-only ===" -ForegroundColor Cyan; $ok = $true
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_frame.c") -Raw
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h") -Raw
    $ok = (Assert-True ($src -match "Stack->Allocated" -or $src -match "Stack->StackVa") "Layout validates stack allocation") -and $ok
    $ok = (Assert-True ($hdr -match "FrameOnDedicatedStack") "FrameOnDedicatedStack flag present") -and $ok
    $results += @{"test" = "--dedicated-stack-frame-only"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-CallerStackRejected {
    Write-Host "`n=== --caller-stack-rejected ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame.h") -Raw
    $src = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_frame.c") -Raw
    $ok = (Assert-True ($src -match "CallerRspRejected") "CallerRspRejected checked in code") -and $ok
    $ok = (Assert-True ($hdr -match "CallerRspRejected") "CallerRspRejected in header") -and $ok
    $results += @{"test" = "--caller-stack-rejected"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-HvppReferenceRecorded {
    Write-Host "`n=== --hvpp-reference-recorded ===" -ForegroundColor Cyan; $ok = $true
    $doc = Get-Content (Join-Path $RepoRoot "docs\5.4-OSSREBASE1B-windows-vtx-source-transplant-audit.md") -Raw
    $ok = (Assert-True ($doc -match "HVPP" -and $doc -match "VM-exit") "HVPP reference in audit doc") -and $ok
    $results += @{"test" = "--hvpp-reference-recorded"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoAsmChanges {
    Write-Host "`n=== --no-asm-changes ===" -ForegroundColor Cyan; $ok = $true
    $asmFiles = Get-ChildItem (Join-Path $RepoRoot "driver\appexhyper") -Filter "*.asm" -Name
    $gitDiff = git -C $RepoRoot diff --name-only
    foreach ($a in $asmFiles) { if ($gitDiff -match [regex]::Escape($a)) { Write-Host "[FAIL] ASM changed: $a" -ForegroundColor Red; $ok = $false } }
    if ($ok) { Write-Host "[PASS] No ASM changes" -ForegroundColor Green }
    $results += @{"test" = "--no-asm-changes"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoVmxReferences {
    Write-Host "`n=== --no-vmx-references ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame.h","driver\appexhyper\appex_vmx_frame.c")
    $forbidden = @('\bVMLAUNCH\b','\bVMRESUME\b','\bVMXON\b','\bVMXOFF\b','\bVMPTRLD\b','\bVMCLEAR\b')
    $allowList = @('VmxonActive','VmcsActive')
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($p in $forbidden) { $m = [regex]::Matches($c, $p); foreach ($x in $m) { $match = $false; foreach ($a in $allowList) { if ($x.Value -eq $a) { $match = $true; break } }; if (-not $match) { Write-Host "[FAIL] $f contains: $($x.Value)" -ForegroundColor Red; $ok = $false } } } } }
    if ($ok) { Write-Host "[PASS] No VMX references" -ForegroundColor Green }
    $results += @{"test" = "--no-vmx-references"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoRuntimeCallers {
    Write-Host "`n=== --no-runtime-callers ===" -ForegroundColor Cyan; $ok = $true
    $runtimeFiles = @("driver\appexhyper\driver.c","driver\appexhyper\appex_51v_entry0.c","driver\appexhyper\appex_vcpu_lifecycle.c","driver\appexhyper\inc\appexhyper.h")
    $functions = @('AppexVmxFrameInitLayout','AppexVmxFrameValidateLayout','AppexVmxFrameInitEntryFrame','AppexVmxFrameValidateEntryFrame','AppexVmxFrameInitExitFrame','AppexVmxFrameValidateExitFrame')
    foreach ($f in $runtimeFiles) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($fn in $functions) { if ($c -match $fn) { Write-Host "[FAIL] $f calls $fn" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No runtime callers of frame helpers" -ForegroundColor Green }
    $results += @{"test" = "--no-runtime-callers"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoOld54Loop {
    Write-Host "`n=== --no-old-54-loop ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame.h","driver\appexhyper\appex_vmx_frame.c","driver\appexhyper\driver.c","driver\appexhyper\inc\appexhyper.h")
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($p in @('g_54pack1AllowVcpuExitLoop','IOCTL_54_PACK1','0x8E0')) { if ($c -match $p) { Write-Host "[FAIL] $f contains old 5.4: $p" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No old 5.4 references" -ForegroundColor Green }
    $results += @{"test" = "--no-old-54-loop"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoGplCopy {
    Write-Host "`n=== --no-gpl-copy-audit ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame.h","driver\appexhyper\appex_vmx_frame.c")
    $gplKeywords = @('GNU General Public License','Free Software Foundation','entry_host_','entry_guest_','hvpp','wbenny')
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($k in $gplKeywords) { if ($c -match $k) { Write-Host "[FAIL] $f matched GPL: $k" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No GPL/copied code" -ForegroundColor Green }
    $results += @{"test" = "--no-gpl-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoExternalCodeCopy {
    Write-Host "`n=== --no-external-code-copy-audit ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame.h","driver\appexhyper\appex_vmx_frame.c")
    $extCode = @('aehd_main','ShvVmxEntry','AsmVmmEntryPoint','VmpSetupVmcs','entry_host_','entry_guest_','HvEnterFromGuest')
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($k in $extCode) { if ($c -match $k) { Write-Host "[FAIL] $f contains external: $k" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No external code copied" -ForegroundColor Green }
    $results += @{"test" = "--no-external-code-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Show-Summary {
    Write-Host "`n=== SUMMARY ===" -ForegroundColor Cyan; $all = $true
    foreach ($r in $results) { $c = if ($r.status -eq "PASS") { "Green" } else { "Red" }; Write-Host "[$($r.status)] $($r.test)" -ForegroundColor $c; if ($r.status -ne "PASS") { $all = $false } }
    if ($all) { Write-Host "`n[PASS] All tests passed." -ForegroundColor Green } else { Write-Host "`n[FAIL] Some tests failed." -ForegroundColor Red }; return $all
}

$allTests = @{
    "headers-present" = ${function:Test-HeadersPresent}
    "frame-structs-present" = ${function:Test-FrameStructsPresent}
    "gpr-frame-complete" = ${function:Test-GprFrameComplete}
    "entry-frame-contract" = ${function:Test-EntryFrameContract}
    "exit-frame-contract" = ${function:Test-ExitFrameContract}
    "layout-contract" = ${function:Test-LayoutContract}
    "dedicated-stack-frame-only" = ${function:Test-DedicatedStackFrameOnly}
    "caller-stack-rejected" = ${function:Test-CallerStackRejected}
    "hvpp-reference-recorded" = ${function:Test-HvppReferenceRecorded}
    "no-asm-changes" = ${function:Test-NoAsmChanges}
    "no-vmx-references" = ${function:Test-NoVmxReferences}
    "no-runtime-callers" = ${function:Test-NoRuntimeCallers}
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
