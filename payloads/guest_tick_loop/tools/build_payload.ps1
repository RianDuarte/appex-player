param([string]$PythonPath = "python")
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = Resolve-Path "$ScriptDir\..\src"
$BuildDir = "$ScriptDir\..\build"
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }
$BuildDir = Resolve-Path $BuildDir
$nasm = "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
$packer = "$ScriptDir\..\..\..\payloads\guest_sectioned\tools\pack_apxp_sectioned.py"

Write-Host "========================================"
Write-Host " 4.9I Tick Driven Guest Loop           "
Write-Host "========================================"

& $nasm -f bin "$SrcDir\main.asm" -o "$BuildDir\text_49i.bin" 2>&1
& $nasm -f bin "$SrcDir\pf_handler.asm" -o "$BuildDir\pf_handler_49i.bin" 2>&1
& $nasm -f bin "$SrcDir\timer_handler.asm" -o "$BuildDir\timer_handler_49i.bin" 2>&1
[System.IO.File]::WriteAllBytes("$BuildDir\data_49i.bin", @(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\bss_49i.bin", @(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\status_49i.bin", @(0x00)*64)

Write-Host "[pack] Packing..."
& $PythonPath $packer --text "$BuildDir\text_49i.bin" --handler "$BuildDir\timer_handler_49i.bin" --handler-gpa 0x0400 --data "$BuildDir\data_49i.bin" --data-gpa 0x0500 --bss "$BuildDir\bss_49i.bin" --bss-gpa 0x0600 --status "$BuildDir\status_49i.bin" --status-gpa 0x0640 --stack-gpa 0x6000 --idt-gpa 0x0800 --gdt-gpa 0x0700 --pagetables-gpa 0x1000 -o "$BuildDir\payload_49i.apxv" --expected-serial "ATTTLR"

Write-Host "[build] Complete!" -ForegroundColor Green
