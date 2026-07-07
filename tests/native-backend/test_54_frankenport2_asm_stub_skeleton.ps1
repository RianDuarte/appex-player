<#
.SYNOPSIS
5.4-FRANKENPORT2 — Source/audit-only test for VMX ASM stub skeleton.
No driver load, no VMX, no runtime.
#>

param(
    [string]$Mode = "all",
    [string]$RepoRoot = "C:\Users\Rian\Desktop\appex player"
)

$results = @()

function AF {
    param($Path, $Name)
    $f = Join-Path $RepoRoot $Path
    if (-not (Test-Path $f)) { Write-Host "[FAIL] $Name" -ForegroundColor Red; return $false }
    Write-Host "[PASS] $Name" -ForegroundColor Green; return $true
}

function AT {
    param($Actual, $Name)
    if (-not $Actual) { Write-Host "[FAIL] $Name" -ForegroundColor Red; return $false }
    Write-Host "[PASS] $Name" -ForegroundColor Green; return $true
}

function Test-HeadersPresent {
    Write-Host "`n=== --headers-present ===" -ForegroundColor Cyan; $ok = $true
    $ok = (AF "driver\appexhyper\inc\appex_vmx_frame_offsets.h" "appex_vmx_frame_offsets.h") -and $ok
    $ok = (AF "driver\appexhyper\inc\appex_vmx_transition_asm.h" "appex_vmx_transition_asm.h") -and $ok
    $ok = (AF "driver\appexhyper\appex_vmx_transition_stub.asm" "appex_vmx_transition_stub.asm") -and $ok
    $results += @{"test" = "--headers-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-OffsetsPresent {
    Write-Host "`n=== --offsets-present ===" -ForegroundColor Cyan; $ok = $true
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_frame_offsets.h")
    $regs = @('RAX','RBX','RCX','RDX','RSI','RDI','RBP','RSP','R8','R9','R10','R11','R12','R13','R14','R15','RFLAGS')
    foreach ($r in $regs) {
        $ok = (AT (($hdr | Select-String "APPEX_GPR_${r}_OFFSET").Count -gt 0) "Offset $r") -and $ok
    }
    $results += @{"test" = "--offsets-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-AsmFilePresent {
    Write-Host "`n=== --asm-file-present ===" -ForegroundColor Cyan; $ok = $true
    $ok = (AF "driver\appexhyper\appex_vmx_transition_stub.asm" "ASM stub file") -and $ok
    $results += @{"test" = "--asm-file-present"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-AsmSymbolsExported {
    Write-Host "`n=== --asm-symbols-exported ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm")
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition_asm.h")
    $syms = @('AppexVmxSaveGprsToFrameAsm','AppexVmxRestoreGprsFromFrameAsm','AppexVmxExitFrameStubDraftAsm','AppexVmxEntryFrameStubDraftAsm')
    foreach ($s in $syms) {
        $ok = (AT (($asm | Select-String "$s PROC").Count -gt 0) "$s in ASM") -and $ok
        $ok = (AT (($hdr | Select-String $s).Count -gt 0) "$s in header") -and $ok
    }
    $results += @{"test" = "--asm-symbols-exported"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-SaveGprsContract {
    Write-Host "`n=== --save-gprs-contract ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm") -Raw
    $regs = @('rax','rbx','rcx','rdx','rsi','rdi','rbp','rsp','r8','r9','r10','r11','r12','r13','r14','r15')
    foreach ($g in $regs) {
        $match = $asm -match "mov\s+qword\s+ptr\s+\[rcx.*$g" -or $asm -match "mov.*$g,.*\[rcx" -or $asm -match "\[rcx.*\].*$g"
        if ($g -eq 'rsp') { $match = $asm -match 'rsp' -and $asm -match '56' }
        $ok = (AT $match "Save $g") -and $ok
    }
    $ok = (AT ($asm -match 'pushfq' -and $asm -match 'Rflags') "Save RFLAGS") -and $ok
    $results += @{"test" = "--save-gprs-contract"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-RestoreGprsContract {
    Write-Host "`n=== --restore-gprs-contract ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm") -Raw
    $regs = @('rax','rbx','rdx','rsi','rdi','rbp','r8','r9','r10','r11','r12','r13','r14','r15')
    foreach ($g in $regs) {
        $ok = (AT ($asm -match "mov\s+$g,.*\[rcx") "Restore $g") -and $ok
    }
    $ok = (AT ($asm -match 'popfq' -or $asm -match 'Rflags') "Restore RFLAGS") -and $ok
    $ok = (AT ($asm -match 'rcx.*\[rcx') "Restore RCX last") -and $ok
    $results += @{"test" = "--restore-gprs-contract"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-EntryExitStubDraft {
    Write-Host "`n=== --entry-exit-stub-draft ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm") -Raw
    $ok = (AT ($asm -match 'Draft' -and $asm -match 'SKELETON') "Entry/exit marked as draft") -and $ok
    $results += @{"test" = "--entry-exit-stub-draft"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoRuntimeCallers {
    Write-Host "`n=== --no-runtime-callers ===" -ForegroundColor Cyan; $ok = $true
    $rf = @("driver\appexhyper\driver.c","driver\appexhyper\appex_51v_entry0.c","driver\appexhyper\appex_vcpu_lifecycle.c","driver\appexhyper\inc\appexhyper.h")
    $syms = @('AppexVmxSaveGprsToFrameAsm','AppexVmxRestoreGprsFromFrameAsm','AppexVmxExitFrameStubDraftAsm','AppexVmxEntryFrameStubDraftAsm')
    foreach ($f in $rf) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($s in $syms) { if ($c -match $s) { Write-Host "[FAIL] $f calls $s" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No runtime callers" -ForegroundColor Green }
    $results += @{"test" = "--no-runtime-callers"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoVmxInstructions {
    Write-Host "`n=== --no-vmx-instructions ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm")
    $allText = $asm -join "`n"
    $instructionLines = $asm | Where-Object { $_ -notmatch '^\s*;' -and $_ -notmatch '^\s*$' }
    foreach ($p in @('VMXON','VMLAUNCH','VMRESUME','VMWRITE','VMCLEAR','VMPTRLD','VMXOFF','INVEPT','INVVPID')) {
        $found = $false
        foreach ($line in $instructionLines) {
            if ($line -match $p) { $found = $true; break }
        }
        $ok = (AT (-not $found) "No $p instruction") -and $ok
    }
    $results += @{"test" = "--no-vmx-instructions"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoVmlaunchVmresume {
    Write-Host "`n=== --no-vmlaunch-vmresume ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm")
    $instText = ($asm | Where-Object { $_ -notmatch '^\s*;' -and $_ -notmatch '^\s*$' }) -join "`n"
    $ok = (AT ($instText -inotmatch 'VMLAUNCH' -and $instText -inotmatch 'VMRESUME') "No VMLAUNCH/VMRESUME") -and $ok
    $results += @{"test" = "--no-vmlaunch-vmresume"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoVmcsWrite {
    Write-Host "`n=== --no-vmcs-write ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm")
    $instText = ($asm | Where-Object { $_ -notmatch '^\s*;' -and $_ -notmatch '^\s*$' }) -join "`n"
    $ok = (AT ($instText -inotmatch 'vmwrite' -and $instText -inotmatch 'VMWRITE') "No VMWRITE in ASM") -and $ok
    $results += @{"test" = "--no-vmcs-write"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoOld54Loop {
    Write-Host "`n=== --no-old-54-loop ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame_offsets.h","driver\appexhyper\inc\appex_vmx_transition_asm.h","driver\appexhyper\appex_vmx_transition_stub.asm","driver\appexhyper\driver.c","driver\appexhyper\inc\appexhyper.h")
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($p in @('g_54pack1AllowVcpuExitLoop','IOCTL_54_PACK1','0x8E0')) { if ($c -match $p) { Write-Host "[FAIL] $f old 5.4: $p" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No old 5.4" -ForegroundColor Green }
    $results += @{"test" = "--no-old-54-loop"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-HvppReferenceOnly {
    Write-Host "`n=== --hvpp-reference-only ===" -ForegroundColor Cyan; $ok = $true
    $asm = Get-Content (Join-Path $RepoRoot "driver\appexhyper\appex_vmx_transition_stub.asm") -Raw
    $hdr = Get-Content (Join-Path $RepoRoot "driver\appexhyper\inc\appex_vmx_transition_asm.h") -Raw
    foreach ($k in @('entry_host_','entry_guest_','vcpu_t','wbenny')) {
        $ok = (AT (($asm + $hdr) -inotmatch $k) "No HVPP code: $k") -and $ok
    }
    $ok = (AT ($asm -match 'HVPP-style' -or $hdr -match 'HVPP') "HVPP reference acknowledged") -and $ok
    $results += @{"test" = "--hvpp-reference-only"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoGplCopy {
    Write-Host "`n=== --no-gpl-copy-audit ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame_offsets.h","driver\appexhyper\inc\appex_vmx_transition_asm.h","driver\appexhyper\appex_vmx_transition_stub.asm")
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($k in @('GNU General Public License','Free Software Foundation','SimpleVisor','shvvmx','HVM_SAVE','VMM_STACK_SIZE')) { if ($c -match $k) { Write-Host "[FAIL] $f GPL: $k" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No GPL code" -ForegroundColor Green }
    $results += @{"test" = "--no-gpl-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Test-NoExternalCodeCopy {
    Write-Host "`n=== --no-external-code-copy-audit ===" -ForegroundColor Cyan; $ok = $true
    $files = @("driver\appexhyper\inc\appex_vmx_frame_offsets.h","driver\appexhyper\inc\appex_vmx_transition_asm.h","driver\appexhyper\appex_vmx_transition_stub.asm")
    foreach ($f in $files) { $fp = Join-Path $RepoRoot $f; if (Test-Path $fp) { $c = Get-Content $fp -Raw; foreach ($k in @('aehd_main','ShvVmxEntry','AsmVmmEntryPoint','VmpSetupVmcs','entry_host_','entry_guest_','HvEnterFromGuest')) { if ($c -match $k) { Write-Host "[FAIL] $f external: $k" -ForegroundColor Red; $ok = $false } } } }
    if ($ok) { Write-Host "[PASS] No external code" -ForegroundColor Green }
    $results += @{"test" = "--no-external-code-copy-audit"; "status" = if ($ok) { "PASS" } else { "FAIL" }}; return $ok
}

function Show-Summary {
    Write-Host "`n=== SUMMARY ===" -ForegroundColor Cyan; $all = $true
    foreach ($r in $results) { $c = if ($r.status -eq "PASS") { "Green" } else { "Red" }; Write-Host "[$($r.status)] $($r.test)" -ForegroundColor $c; if ($r.status -ne "PASS") { $all = $false } }
    if ($all) { Write-Host "`n[PASS] All tests passed." -ForegroundColor Green } else { Write-Host "`n[FAIL] Some tests failed." -ForegroundColor Red }; return $all
}

$allTests = @{
    "headers-present" = ${function:Test-HeadersPresent}
    "offsets-present" = ${function:Test-OffsetsPresent}
    "asm-file-present" = ${function:Test-AsmFilePresent}
    "asm-symbols-exported" = ${function:Test-AsmSymbolsExported}
    "save-gprs-contract" = ${function:Test-SaveGprsContract}
    "restore-gprs-contract" = ${function:Test-RestoreGprsContract}
    "entry-exit-stub-draft" = ${function:Test-EntryExitStubDraft}
    "no-runtime-callers" = ${function:Test-NoRuntimeCallers}
    "no-vmx-instructions" = ${function:Test-NoVmxInstructions}
    "no-vmlaunch-vmresume" = ${function:Test-NoVmlaunchVmresume}
    "no-vmcs-write" = ${function:Test-NoVmcsWrite}
    "no-old-54-loop" = ${function:Test-NoOld54Loop}
    "hvpp-reference-only" = ${function:Test-HvppReferenceOnly}
    "no-gpl-copy-audit" = ${function:Test-NoGplCopy}
    "no-external-code-copy-audit" = ${function:Test-NoExternalCodeCopy}
}

if ($Mode -eq "all") { foreach ($t in $allTests.Keys) { & $allTests[$t] } }
elseif ($allTests.ContainsKey($Mode)) { & $allTests[$Mode] }
else { Write-Host "Unknown mode: $Mode"; exit 1 }

$passed = Show-Summary
if (-not $passed) { exit 1 }
exit 0
