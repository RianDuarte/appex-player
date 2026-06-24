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

Write-Host "========================================"
Write-Host " 4.8X Freestanding C Guest Payload     "
Write-Host "========================================"
Write-Host ""

# Step 1: Compile main.c to .obj
Write-Host "[1/4] Compiling main.c (freestanding)..."
& $cl /c /GS- /GR- /EHs-c- /Oi /Zl /nologo /I"$incMSVC" /I"$sdk\shared" /I"$sdk\um" /I"$sdk\ucrt" /Fo"$BuildDir\main.obj" "$SrcDir\main.c" 2>&1
if ($LASTEXITCODE -ne 0) { exit 1 }

# Step 2: Extract .text section from obj -> flat binary
Write-Host "[2/4] Extracting .text section..."
& $PythonPath "$ScriptDir\extract_text.py" "$BuildDir\main.obj" "$BuildDir\text_48x.bin"
if ($LASTEXITCODE -ne 0) { exit 1 }

# Step 3: Build handler.asm
Write-Host "[3/4] Assembling handler.asm..."
& $nasm -f bin "$SrcDir\handler.asm" -o "$BuildDir\handler_48x.bin"
if ($LASTEXITCODE -ne 0) { exit 1 }

# Step 4: Create .data section binary
Write-Host "[4/4] Creating .data section..."
# The data byte 'C' is embedded in the C code's .data section
# For simplicity, create a separate data file with 'C'
[System.IO.File]::WriteAllBytes("$BuildDir\data_48x.bin", @([byte][char]'C'))

# Pack into APXV
Write-Host ""
Write-Host "[pack] Packing APXP v3..."
& $PythonPath "$ScriptDir\..\..\guest_sectioned\tools\pack_apxp_sectioned.py" --text "$BuildDir\text_48x.bin" --handler "$BuildDir\handler_48x.bin" --data "$BuildDir\data_48x.bin" -o "$BuildDir\payload_48x.apxv" --expected-serial "XCPMH"
if ($LASTEXITCODE -ne 0) { exit 1 }

Write-Host ""
Write-Host "[build] Build complete!" -ForegroundColor Green
