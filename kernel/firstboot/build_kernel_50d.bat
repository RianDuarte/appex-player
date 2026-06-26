@echo off
echo === 5.0D First Kernel Build (ACPI Consume) ===
set NASM="C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
set PACKER=..\..\payloads\guest_sectioned\tools\pack_apxp_sectioned.py
set PYTHON=python

if not exist build mkdir build

echo [1/4] Assembling kernel_main_50d.asm...
%NASM% -f bin src\kernel_main_50d.asm -o build\kernel_text_50d.bin
if %errorlevel% neq 0 goto :error

echo [2/4] Assembling handler.asm...
%NASM% -f bin src\handler.asm -o build\handler.bin
if %errorlevel% neq 0 goto :error

echo [3/4] Creating data sections...
powershell -Command "[System.IO.File]::WriteAllBytes('build\data.bin',@(0x00)*64)"
powershell -Command "[System.IO.File]::WriteAllBytes('build\bss.bin',@(0x00)*64)"
powershell -Command "[System.IO.File]::WriteAllBytes('build\status.bin',@(0x00)*64)"

echo [4/4] Packing APXV...
%PYTHON% %PACKER% --text build\kernel_text_50d.bin --handler build\handler.bin --handler-gpa 0x0400 --data build\data.bin --data-gpa 0x0500 --bss build\bss.bin --bss-gpa 0x0600 --status build\status.bin --status-gpa 0x0640 --stack-gpa 0x6000 --idt-gpa 0x0800 --gdt-gpa 0x0700 --pagetables-gpa 0x1000 -o build\firstboot_kernel_50d.apxv --expected-serial KACPITTTTTDR
if %errorlevel% neq 0 goto :error

echo [OK] Build complete: build\firstboot_kernel_50d.apxv
goto :eof

:error
echo [FAIL] Build failed!
exit /b 1
