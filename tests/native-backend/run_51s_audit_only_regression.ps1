param(
    [switch]$IncludeEnabled51s,
    [switch]$IncludeCr4Audit
)

$ErrorActionPreference = 'Stop'

# 5.1S audit-only regression allowlist.
# No VMLAUNCH, VMRESUME, guest entry, Linux, Android, EPT runtime, INVEPT,
# unlocked 0x8B1, or legacy 0x8C3 path is allowed here.
#
# Called tests and IOCTLs:
# - test_51r_vmcs3_full_setup_audit.exe --blocked                 => 0x8CE / 0x222338
# - test_51s_vmcs4_entry_preflight.exe --blocked                  => 0x8CF / 0x22233C
# - test_51s_vmcs4_entry_preflight.exe --enable-entry-preflight-once
#                                                                 => 0x8CF / 0x22233C (only with -IncludeEnabled51s)
# - test_51oss_refcore2_fix6_cr4_vmxe_smoke.exe --enable-cr4-smoke-once
#                                                                 => 0x8C8 / 0x222320 (only with -IncludeCr4Audit)
# - test_51q_vmcs1_clear_load_smoke.exe                           => 0x8CC / 0x222330
# - test_51q_vmcs2_write_read_smoke.exe                           => 0x8CD / 0x222334
# - Direct blocked validation of legacy 0x8B1                     => 0x8B1 / 0x2222C4

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Invoke-AuditStep {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][string]$Exe,
        [string[]]$Args = @()
    )

    $Path = Join-Path $ScriptDir $Exe
    if (!(Test-Path -LiteralPath $Path)) {
        throw "Missing required test executable: $Path"
    }

    Write-Host ""
    Write-Host "== $Name =="
    Write-Host "$Exe $($Args -join ' ')"
    & $Path @Args
    if ($LASTEXITCODE -ne 0) {
        throw "$Name failed with exit code $LASTEXITCODE"
    }
}

function Assert-AppexHyperRunning {
    $Query = sc.exe query APPEXHyper | Out-String
    Write-Host $Query
    if ($Query -notmatch 'RUNNING') {
        throw "APPEXHyper is not RUNNING; start the signed test driver before running this regression."
    }
}

function Test-Ioctl8b1Blocked {
    Write-Host ""
    Write-Host "== Legacy 0x8B1 blocked validation =="

    Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public static class Appex51sAuditKernel32
{
    public const uint FILE_SHARE_READ = 0x00000001;
    public const uint FILE_SHARE_WRITE = 0x00000002;
    public const uint OPEN_EXISTING = 3;
    public static readonly IntPtr INVALID_HANDLE_VALUE = new IntPtr(-1);

    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    public static extern IntPtr CreateFile(
        string lpFileName,
        uint dwDesiredAccess,
        uint dwShareMode,
        IntPtr lpSecurityAttributes,
        uint dwCreationDisposition,
        uint dwFlagsAndAttributes,
        IntPtr hTemplateFile);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool DeviceIoControl(
        IntPtr hDevice,
        uint dwIoControlCode,
        byte[] lpInBuffer,
        uint nInBufferSize,
        byte[] lpOutBuffer,
        uint nOutBufferSize,
        out uint lpBytesReturned,
        IntPtr lpOverlapped);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool CloseHandle(IntPtr hObject);
}
"@

    $Handle = [Appex51sAuditKernel32]::CreateFile(
        "\\.\AppexHyper",
        0,
        [Appex51sAuditKernel32]::FILE_SHARE_READ -bor [Appex51sAuditKernel32]::FILE_SHARE_WRITE,
        [IntPtr]::Zero,
        [Appex51sAuditKernel32]::OPEN_EXISTING,
        0,
        [IntPtr]::Zero)

    if ($Handle -eq [Appex51sAuditKernel32]::INVALID_HANDLE_VALUE) {
        $Err = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
        throw "CreateFile(\\.\AppexHyper) failed: $Err"
    }

    try {
        $Ioctl8b1 = 0x2222C4
        $In = New-Object byte[] 8
        $Out = New-Object byte[] 8
        $Returned = 0
        $Ok = [Appex51sAuditKernel32]::DeviceIoControl(
            $Handle, $Ioctl8b1, $In, [uint32]$In.Length, $Out, [uint32]$Out.Length,
            [ref]$Returned, [IntPtr]::Zero)
        $Err = [Runtime.InteropServices.Marshal]::GetLastWin32Error()

        Write-Host ("IOCTL_0x8B1 ok={0} err={1} returned={2} code=0x{3:X}" -f $Ok, $Err, $Returned, $Ioctl8b1)
        if ($Ok -or $Err -ne 5) {
            throw "Expected IOCTL 0x8B1 to be blocked with ERROR_ACCESS_DENIED (5)."
        }
    }
    finally {
        [void][Appex51sAuditKernel32]::CloseHandle($Handle)
    }
}

Write-Host "5.1S-VMCS4 audit-only regression"
Assert-AppexHyperRunning

Invoke-AuditStep "5.1R VMCS3 blocked gate" "test_51r_vmcs3_full_setup_audit.exe" @("--blocked")
Invoke-AuditStep "5.1S VMCS4 blocked gate" "test_51s_vmcs4_entry_preflight.exe" @("--blocked")
if ($IncludeCr4Audit) {
    Invoke-AuditStep "5.1OSS FIX6 CR4 VMXE audit" "test_51oss_refcore2_fix6_cr4_vmxe_smoke.exe" @("--enable-cr4-smoke-once")
}
if ($IncludeEnabled51s) {
    Invoke-AuditStep "5.1S VMCS4 enabled entry preflight" "test_51s_vmcs4_entry_preflight.exe" @("--enable-entry-preflight-once")
}
Invoke-AuditStep "5.1Q VMCS1 blocked preflight" "test_51q_vmcs1_clear_load_smoke.exe"
Invoke-AuditStep "5.1Q VMCS2 blocked preflight" "test_51q_vmcs2_write_read_smoke.exe"
Test-Ioctl8b1Blocked

Write-Host ""
Write-Host "AUDIT-ONLY REGRESSION PASS"
Write-Host "VMLAUNCH attempted: 0"
Write-Host "VMRESUME attempted: 0"
Write-Host "GuestEntered: 0"
Write-Host "INVEPT executed: 0"
Write-Host "Linux/Android/runtime guest paths: skipped"
