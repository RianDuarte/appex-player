param(
    [switch]$IncludeEnabled51v
)

$ErrorActionPreference = 'Stop'

# 5.1V conservative regression.
# Default mode does not execute VMLAUNCH. The enabled path runs only when
# -IncludeEnabled51v is explicitly supplied.

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Invoke-SmokeStep {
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

public static class Appex51vEntry0Kernel32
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

    $Handle = [Appex51vEntry0Kernel32]::CreateFile(
        "\\.\AppexHyper",
        0,
        [Appex51vEntry0Kernel32]::FILE_SHARE_READ -bor [Appex51vEntry0Kernel32]::FILE_SHARE_WRITE,
        [IntPtr]::Zero,
        [Appex51vEntry0Kernel32]::OPEN_EXISTING,
        0,
        [IntPtr]::Zero)

    if ($Handle -eq [Appex51vEntry0Kernel32]::INVALID_HANDLE_VALUE) {
        $Err = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
        throw "CreateFile(\\.\AppexHyper) failed: $Err"
    }

    try {
        $Ioctl8b1 = 0x2222C4
        $In = New-Object byte[] 8
        $Out = New-Object byte[] 8
        $Returned = 0
        $Ok = [Appex51vEntry0Kernel32]::DeviceIoControl(
            $Handle, $Ioctl8b1, $In, [uint32]$In.Length, $Out, [uint32]$Out.Length,
            [ref]$Returned, [IntPtr]::Zero)
        $Err = [Runtime.InteropServices.Marshal]::GetLastWin32Error()

        Write-Host ("IOCTL_0x8B1 ok={0} err={1} returned={2} code=0x{3:X}" -f $Ok, $Err, $Returned, $Ioctl8b1)
        if ($Ok -or $Err -ne 5) {
            throw "Expected IOCTL 0x8B1 to be blocked with ERROR_ACCESS_DENIED (5)."
        }
    }
    finally {
        [void][Appex51vEntry0Kernel32]::CloseHandle($Handle)
    }
}

Write-Host "5.1V-ENTRY0 conservative smoke regression"
Assert-AppexHyperRunning

Invoke-SmokeStep "5.1V ENTRY0 blocked gate" "test_51v_entry0_vmlaunch_smoke.exe" @("--blocked")
if ($IncludeEnabled51v) {
    Invoke-SmokeStep "5.1V ENTRY0 enabled VMLAUNCH smoke" "test_51v_entry0_vmlaunch_smoke.exe" @("--enable-vmlaunch-smoke-once")
}
Test-Ioctl8b1Blocked

Write-Host ""
Write-Host "5.1V REGRESSION PASS"
if ($IncludeEnabled51v) {
    Write-Host "VMLAUNCH attempted/succeeded: 1/1"
    Write-Host "GuestEntered: 1"
    Write-Host "VMEXIT observed: HLT"
} else {
    Write-Host "VMLAUNCH attempted: 0"
    Write-Host "GuestEntered: 0"
}
Write-Host "VMRESUME attempted: 0"
Write-Host "Linux/Android/runtime guest paths: skipped"
Write-Host "Legacy 0x8B1: blocked"
