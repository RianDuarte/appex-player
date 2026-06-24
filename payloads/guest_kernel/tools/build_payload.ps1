param([string]$PythonPath = "python")
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = Resolve-Path "$ScriptDir\..\src"
$BuildDir = "$ScriptDir\..\build"
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }
$BuildDir = Resolve-Path $BuildDir

$cl = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\cl.exe"
$incMSVC = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\include"
$sdk = "C:\Program Files (x86)\Windows Kits\10\Include\10.0.22621.0"
$nasm = "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
$extract = "$ScriptDir\..\..\guest_c\tools\extract_text.py"
$packer = "$ScriptDir\..\..\guest_sectioned\tools\pack_apxp_sectioned.py"

Write-Host "========================================"
Write-Host " 4.8Y Minimal C Guest Kernel Runtime  "
Write-Host "========================================"
Write-Host ""

# Compile single combined C source
Write-Host "[1/4] Compiling all.c (combined)..."
& $cl /c /GS- /GR- /EHs-c- /Oi /Zl /nologo /I"$incMSVC" /I"$sdk\shared" /I"$sdk\um" /I"$sdk\ucrt" /Fo"$BuildDir\all.obj" "$SrcDir\all.c" 2>&1
if ($LASTEXITCODE -ne 0) { exit 1 }

# Extract .text from .obj
Write-Host "[2/4] Extracting .text section..."
& $PythonPath "$ScriptDir\..\..\guest_c\tools\extract_text.py" "$BuildDir\all.obj" "$BuildDir\text_48y.bin"
if ($LASTEXITCODE -ne 0) { exit 1 }

# Assemble handler
Write-Host "[3/4] Assembling handler.asm..."
& $nasm -f bin "$SrcDir\handler.asm" -o "$BuildDir\handler_48y.bin"
if ($LASTEXITCODE -ne 0) { exit 1 }

# Create combined data+scratch section: 'K' at 0x0200, 0x0201-0x0210 for scratch
Write-Host "[4/4] Creating data section..."
$data = @([byte][char]'K') + @(0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00)
[System.IO.File]::WriteAllBytes("$BuildDir\data_48y.bin", $data)

# Pack with 3 sections (data section covers 0x0200-0x0210, scratch area at 0x0300 is within)
Write-Host ""
Write-Host "[pack] Packing APXP v3..."
& $PythonPath $packer --text "$BuildDir\text_48y.bin" --handler "$BuildDir\handler_48y.bin" --handler-gpa 0x0200 --data "$BuildDir\data_48y.bin" -o "$BuildDir\payload_48y.apxv" --data-gpa 0x0300 --expected-serial "YBK-ZPMH"
if ($LASTEXITCODE -ne 0) { exit 1 }

Write-Host ""
Write-Host "[build] Build complete!" -ForegroundColor Green
