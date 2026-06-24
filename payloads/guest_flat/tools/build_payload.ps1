<#
.SYNOPSIS
    Build 4.8U Guest Payload - compile ASM, pack APXP, print hashes.
.DESCRIPTION
    Compiles payload_main.asm using NASM, packs the resulting .bin with
    pack_apxg.py into an .apxg container, and prints SHA256 for both files.
.PARAMETER NasmPath
    Path to NASM executable. If not specified, searches PATH and common locations.
.PARAMeter PythonPath
    Path to Python executable. Defaults to 'python'.
.PARAMETER SourceDir
    Source directory (default: ../src relative to tools).
.PARAMETER BuildDir
    Build directory (default: ../build relative to tools).
.PARAMETER NasmFallback
    If set, use hardcoded bytes fallback when NASM is not found (for development only).
#>

param(
    [string]$NasmPath = "",
    [string]$PythonPath = "python",
    [string]$SourceDir = "",
    [string]$BuildDir = "",
    [switch]$NasmFallback
)

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $SourceDir) { $SourceDir = Join-Path $ScriptDir "..\src" }
if (-not $BuildDir) { $BuildDir = Join-Path $ScriptDir "..\build" }

$SourceAsm = Join-Path $SourceDir "payload_main.asm"
$SourceInc  = Join-Path $SourceDir "payload_defs.inc"
$OutputBin  = Join-Path $BuildDir "payload_48u.bin"
$OutputApxg = Join-Path $BuildDir "payload_48u.apxg"
$PackerPy   = Join-Path $ScriptDir "pack_apxg.py"

Write-Host "========================================"
Write-Host " 4.8U Buildable Guest Payload Toolchain "
Write-Host "========================================"
Write-Host ""

# Create build directory
if (-not (Test-Path -LiteralPath $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null
}

# Find NASM
$nasmFound = $false
$nasmExe = ""

if ($NasmPath -and (Test-Path -LiteralPath $NasmPath)) {
    $nasmExe = $NasmPath
    $nasmFound = $true
} else {
    # Search PATH and common locations
    $nasmCandidates = @(
        "nasm.exe",
        "nasm",
        "C:\Program Files\NASM\nasm.exe",
        "C:\Program Files (x86)\NASM\nasm.exe",
        "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe",
        "C:\nasm\nasm.exe"
    )
    foreach ($candidate in $nasmCandidates) {
        $res = Get-Command $candidate -ErrorAction SilentlyContinue
        if ($res) {
            $nasmExe = $res.Source
            $nasmFound = $true
            break
        }
    }
}

if ($nasmFound) {
    Write-Host "[build] NASM found: $nasmExe"
    Write-Host "[build] Compiling: $SourceAsm -> $OutputBin"
    & $nasmExe -f bin "$SourceAsm" -o "$OutputBin" -i "$SourceDir"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[build] NASM compilation FAILED (exit code $LASTEXITCODE)" -ForegroundColor Red
        exit 1
    }
    Write-Host "[build] NASM compilation OK" -ForegroundColor Green
} elseif ($NasmFallback) {
    Write-Host "[build] NASM not found, using hardcoded bytes fallback (DEV ONLY)" -ForegroundColor Yellow
    # Hardcoded 4.8U payload: same as 4.8T but with 'U' (0x55) instead of 'L' (0x4C)
    $bytes = @(
        0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x55, 0xEE,  # mov dx,0x3F8; mov al,'U'; out dx,al
        0x31, 0xC0, 0x0F, 0xA2,                      # xor eax,eax; cpuid
        0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x43, 0xEE,  # mov dx,0x3F8; mov al,'C'; out dx,al
        0xB9, 0x80, 0x00, 0x00, 0xC0, 0x0F, 0x32,  # mov ecx,0xC0000080; rdmsr
        0xB9, 0x80, 0x00, 0x00, 0xC0, 0xB8, 0x01, 0x0D, 0x00, 0x00,  # mov ecx,0xC0000080; mov eax,0xD01
        0x31, 0xD2, 0x0F, 0x30,                      # xor edx,edx; wrmsr
        0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x4D, 0xEE,  # mov dx,0x3F8; mov al,'M'; out dx,al
        0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  # mov rax,0x7000
        0x48, 0x8B, 0x00,                            # mov rax,[rax]
        0xF4                                         # hlt
    )
    [System.IO.File]::WriteAllBytes($OutputBin, $bytes)
    Write-Host "[build] Fallback binary written: $OutputBin ($($bytes.Length) bytes)" -ForegroundColor Yellow
    Write-Host "[build] WARNING: Install NASM for a real build pipeline" -ForegroundColor Yellow
} else {
    Write-Host "[build] ERROR: NASM not found!" -ForegroundColor Red
    Write-Host "[build] Install NASM from https://www.nasm.us/" -ForegroundColor Red
    Write-Host "[build]" -ForegroundColor Red
    Write-Host "[build] To use fallback (dev only), re-run with: -NasmFallback" -ForegroundColor Red
    exit 1
}

# Verify .bin exists
if (-not (Test-Path -LiteralPath $OutputBin)) {
    Write-Host "[build] ERROR: Output binary not found: $OutputBin" -ForegroundColor Red
    exit 1
}

$binBytes = [System.IO.File]::ReadAllBytes($OutputBin)
$binSize = $binBytes.Length
$sha256Provider = New-Object System.Security.Cryptography.SHA256Managed
$binSha256 = $sha256Provider.ComputeHash($binBytes)
$binSha256Hex = [System.BitConverter]::ToString($binSha256) -replace '-', ''
$sha256Provider.Dispose()
Write-Host "[build] Binary size:  $binSize bytes"
Write-Host "[build] SHA256 (.bin): $binSha256Hex"

Write-Host ""
Write-Host "[build] Packing APXP..."
Write-Host ""

# Run packer
if (Get-Command $PythonPath -ErrorAction SilentlyContinue) {
    & $PythonPath $PackerPy $OutputBin $OutputApxg --expected-serial "UCMH"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[build] Packer FAILED (exit code $LASTEXITCODE)" -ForegroundColor Red
        exit 1
    }
} else {
    Write-Host "[build] ERROR: Python not found at '$PythonPath'" -ForegroundColor Red
    exit 1
}

# Verify .apxg exists
if (-not (Test-Path -LiteralPath $OutputApxg)) {
    Write-Host "[build] ERROR: Output .apxg not found: $OutputApxg" -ForegroundColor Red
    exit 1
}

$apxgBytes = [System.IO.File]::ReadAllBytes($OutputApxg)
$sha256Provider = New-Object System.Security.Cryptography.SHA256Managed
$apxgSha256 = $sha256Provider.ComputeHash($apxgBytes)
$apxgSha256Hex = [System.BitConverter]::ToString($apxgSha256) -replace '-', ''
$sha256Provider.Dispose()

Write-Host ""
Write-Host "[build] SHA256 (.apxg): $apxgSha256Hex"
Write-Host ""
Write-Host "[build] Build complete!" -ForegroundColor Green
Write-Host "[build] Outputs:"
Write-Host "        $OutputBin"
Write-Host "        $OutputApxg"
