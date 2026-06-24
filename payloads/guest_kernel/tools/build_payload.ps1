param([string]$PythonPath = "python")
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = Resolve-Path "$ScriptDir\..\src"
$BuildDir = "$ScriptDir\..\build"
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }
$BuildDir = Resolve-Path $BuildDir

$cl = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\cl.exe"
$link = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\link.exe"
$incMSVC = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\include"
$sdk = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22621.0"
$libVC = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\lib\x64"
$libSDK = "C:\Program Files (x86)\Windows Kits\10\Lib\10.0.22621.0"
$nasm = "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
$packer = "$ScriptDir\..\..\guest_sectioned\tools\pack_apxp_sectioned.py"

Write-Host "========================================"
Write-Host " 4.8Z Guest Kernel BSS Stack Runtime  "
Write-Host "========================================"

Write-Host "[1/5] Compiling all.c..."
& $cl /c /GS- /GR- /EHs-c- /Oi /Zl /nologo /I"$incMSVC" /I"$sdk\shared" /I"$sdk\um" /I"$sdk\ucrt" /Fo"$BuildDir\all.obj" "$SrcDir\all.c" 2>&1
if ($LASTEXITCODE -ne 0) { exit 1 }

# Use COFF .obj extraction (flat binary, no relocations)
Write-Host "[2/5] Extracting .text from .obj..."
$extract = "$ScriptDir\..\..\guest_c\tools\extract_text.py"
python $extract "$BuildDir\all.obj" "$BuildDir\text_48z.bin" 2>&1
if ($LASTEXITCODE -ne 0) { exit 1 }

Write-Host "[4/5] Assembling handler.asm..."
& $nasm -f bin "$SrcDir\handler.asm" -o "$BuildDir\handler_48z.bin"
if ($LASTEXITCODE -ne 0) { exit 1 }

Write-Host "[5/5] Creating sections..."
[System.IO.File]::WriteAllBytes("$BuildDir\data_48z.bin", @([byte][char]'K'))
[System.IO.File]::WriteAllBytes("$BuildDir\bss_48z.bin", @(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\status_48z.bin", @(0x00)*64)

Write-Host "[pack] Packing APXP v3 5-section..."
& $PythonPath $packer --text "$BuildDir\text_48z.bin" --handler "$BuildDir\handler_48z.bin" --handler-gpa 0x0300 --data "$BuildDir\data_48z.bin" --data-gpa 0x0400 --bss "$BuildDir\bss_48z.bin" --bss-gpa 0x0500 --status "$BuildDir\status_48z.bin" --status-gpa 0x0600 -o "$BuildDir\payload_48z.apxv" --expected-serial "ZB-KZCMH"

Write-Host "[build] Build complete!" -ForegroundColor Green
