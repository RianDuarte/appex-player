param(
    [switch]$IncludeEnabled51z
)

$ErrorActionPreference = 'Stop'

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Invoke-Step {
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

public static class Appex51zKernel32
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

    $Handle = [Appex51zKernel32]::CreateFile(
        "\\.\AppexHyper",
        0,
        [Appex51zKernel32]::FILE_SHARE_READ -bor [Appex51zKernel32]::FILE_SHARE_WRITE,
        [IntPtr]::Zero,
        [Appex51zKernel32]::OPEN_EXISTING,
        0,
        [IntPtr]::Zero)

    if ($Handle -eq [Appex51zKernel32]::INVALID_HANDLE_VALUE) {
        $Err = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
        throw "CreateFile(\\.\AppexHyper) failed: $Err"
    }

    try {
        $Ioctl8b1 = 0x2222C4
        $In = New-Object byte[] 8
        $Out = New-Object byte[] 8
        $Returned = 0
        $Ok = [Appex51zKernel32]::DeviceIoControl(
            $Handle, $Ioctl8b1, $In, [uint32]$In.Length, $Out, [uint32]$Out.Length,
            [ref]$Returned, [IntPtr]::Zero)
        $Err = [Runtime.InteropServices.Marshal]::GetLastWin32Error()

        Write-Host ("IOCTL_0x8B1 ok={0} err={1} returned={2} code=0x{3:X}" -f $Ok, $Err, $Returned, $Ioctl8b1)
        if ($Ok -or $Err -ne 5) {
            throw "Expected IOCTL 0x8B1 to be blocked with ERROR_ACCESS_DENIED (5)."
        }
    }
    finally {
        [void][Appex51zKernel32]::CloseHandle($Handle)
    }
}

Write-Host "5.1Z-VCPU1 persistent context regression"
Assert-AppexHyperRunning

Invoke-Step "5.1Z blocked gate" "test_51z_vcpu1_persistent_context.exe" @("--blocked")
Invoke-Step "5.1Z audit-only persistent context" "test_51z_vcpu1_persistent_context.exe" @("--audit-only")
Test-Ioctl8b1Blocked

if ($IncludeEnabled51z) {
    Invoke-Step "5.1Z enabled persistent context single-shot" "test_51z_vcpu1_persistent_context.exe" @("--enable-vcpu1-single-shot")
}

Write-Host ""
Write-Host "5.1Z-VCPU1 PASS"
Write-Host "Default runner enabled included: $IncludeEnabled51z"
Write-Host "Legacy 0x8B1: blocked"
Write-Host "QEMU/Android: not used"
