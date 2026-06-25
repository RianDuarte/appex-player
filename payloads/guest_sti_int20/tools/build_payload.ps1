param([string]$PythonPath = "python")
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = Resolve-Path "$ScriptDir\..\src"
$BuildDir = "$ScriptDir\..\build"
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }
$BuildDir = Resolve-Path $BuildDir
$nasm = "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
$packer = "$ScriptDir\..\..\..\payloads\guest_sectioned\tools\pack_apxp_sectioned.py"

Write-Host "========================================"
Write-Host " 4.9G STI Safe VM Entry INT20 Injection"
Write-Host "========================================"

& $nasm -f bin "$SrcDir\main.asm" -o "$BuildDir\text_49g.bin" 2>&1
& $nasm -f bin "$SrcDir\pf_handler.asm" -o "$BuildDir\pf_handler_49g.bin" 2>&1
& $nasm -f bin "$SrcDir\timer_handler.asm" -o "$BuildDir\timer_handler_49g.bin" 2>&1
[System.IO.File]::WriteAllBytes("$BuildDir\data_49g.bin", @([byte][char]'T'))
[System.IO.File]::WriteAllBytes("$BuildDir\bss_49g.bin", @(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\status_49g.bin", @(0x00)*64)

Write-Host "[pack] Packing..."
& $PythonPath $packer --text "$BuildDir\text_49g.bin" --handler "$BuildDir\timer_handler_49g.bin" --handler-gpa 0x0400 --data "$BuildDir\data_49g.bin" --data-gpa 0x0500 --bss "$BuildDir\bss_49g.bin" --bss-gpa 0x0600 --status "$BuildDir\status_49g.bin" --status-gpa 0x0640 --stack-gpa 0x6000 --idt-gpa 0x0800 --gdt-gpa 0x0700 --pagetables-gpa 0x1000 -o "$BuildDir\payload_49g.apxv" --expected-serial "ATR"

Write-Host "[build] Complete!" -ForegroundColor Green
