param([string]$PythonPath = "python")
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = Resolve-Path "$ScriptDir\..\src"
$BuildDir = "$ScriptDir\..\build"
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }
$BuildDir = Resolve-Path $BuildDir
$nasm = "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
$packer = "$ScriptDir\..\..\..\payloads\guest_sectioned\tools\pack_apxp_sectioned.py"

Write-Host "========================================"
Write-Host " 4.9K Programmable Virtual Timer       "
Write-Host "========================================"

& $nasm -f bin "$SrcDir\main.asm" -o "$BuildDir\text_49k.bin" 2>&1
& $nasm -f bin "$SrcDir\pf_handler.asm" -o "$BuildDir\pf_handler_49k.bin" 2>&1
& $nasm -f bin "$SrcDir\timer_handler.asm" -o "$BuildDir\timer_handler_49k.bin" 2>&1
[System.IO.File]::WriteAllBytes("$BuildDir\data_49k.bin", @(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\bss_49k.bin", @(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\status_49k.bin", @(0x00)*64)

Write-Host "[pack] Packing..."
& $PythonPath $packer --text "$BuildDir\text_49k.bin" --handler "$BuildDir\timer_handler_49k.bin" --handler-gpa 0x0400 --data "$BuildDir\data_49k.bin" --data-gpa 0x0500 --bss "$BuildDir\bss_49k.bin" --bss-gpa 0x0600 --status "$BuildDir\status_49k.bin" --status-gpa 0x0640 --stack-gpa 0x6000 --idt-gpa 0x0800 --gdt-gpa 0x0700 --pagetables-gpa 0x1000 -o "$BuildDir\payload_49k.apxv" --expected-serial "ATTTTTLR"

# Bake target_ticks=5 at GPA 0x0510 (DATA section offset 0x10, file offset = 104+110+39+16 = 269)
$apxv = [System.IO.File]::ReadAllBytes("$BuildDir\payload_49k.apxv")
[System.BitConverter]::GetBytes([UInt64]5).CopyTo($apxv, 269)
# Recompute HeaderChecksum (sum of bytes 104..444, store at offset 100)
$sum = 0; for ($k = 104; $k -lt 445; $k++) { $sum += $apxv[$k] }
[System.BitConverter]::GetBytes([UInt32]($sum -band 0xFFFFFFFF)).CopyTo($apxv, 100)
# Recompute DATA section per-section Checksum32 (section table entry 2, offset 24 within entry)
# Section table at offset 445, DATA entry at 445+2*32=509, Checksum32 at 509+24=533
$dataOff = 253; $dataSz = 64; $dcs = 0
for ($k = $dataOff; $k -lt ($dataOff + $dataSz); $k++) { $dcs += $apxv[$k] }
[System.BitConverter]::GetBytes([UInt32]($dcs -band 0xFFFFFFFF)).CopyTo($apxv, 533)
[System.IO.File]::WriteAllBytes("$BuildDir\payload_49k.apxv", $apxv)
Write-Host "[bake] target_ticks=5 at GPA 0x0510, both checksums updated"

Write-Host "[build] Complete!" -ForegroundColor Green
