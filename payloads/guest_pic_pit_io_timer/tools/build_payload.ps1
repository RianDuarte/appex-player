param([string]$PythonPath="python")
$ScriptDir=Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir=Resolve-Path "$ScriptDir\..\src"
$BuildDir="$ScriptDir\..\build"
if(-not(Test-Path $BuildDir)){New-Item -ItemType Directory -Path $BuildDir -Force|Out-Null}
$BuildDir=Resolve-Path $BuildDir
$nasm="C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe"
$packer="$ScriptDir\..\..\..\payloads\guest_sectioned\tools\pack_apxp_sectioned.py"
Write-Host "=== 4.9Q PIC/PIT I/O Timer ==="
& $nasm -f bin "$SrcDir\main.asm" -o "$BuildDir\text_49q.bin" 2>&1
& $nasm -f bin "$SrcDir\pf_handler.asm" -o "$BuildDir\pf_handler_49q.bin" 2>&1
& $nasm -f bin "$SrcDir\timer_handler.asm" -o "$BuildDir\timer_handler_49q.bin" 2>&1
[System.IO.File]::WriteAllBytes("$BuildDir\data_49q.bin",@(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\bss_49q.bin",@(0x00)*64)
[System.IO.File]::WriteAllBytes("$BuildDir\status_49q.bin",@(0x00)*64)
Write-Host "[pack]"
& $PythonPath $packer --text "$BuildDir\text_49q.bin" --handler "$BuildDir\timer_handler_49q.bin" --handler-gpa 0x0400 --data "$BuildDir\data_49q.bin" --data-gpa 0x0500 --bss "$BuildDir\bss_49q.bin" --bss-gpa 0x0600 --status "$BuildDir\status_49q.bin" --status-gpa 0x0640 --stack-gpa 0x6000 --idt-gpa 0x0800 --gdt-gpa 0x0700 --pagetables-gpa 0x1000 -o "$BuildDir\payload_49q.apxv" --expected-serial "ATTTTTLR"
$apxv=[System.IO.File]::ReadAllBytes("$BuildDir\payload_49q.apxv")
$sto=[System.BitConverter]::ToUInt32($apxv,12)
$do=0;$ds=0
for($i=0;$i -lt 5;$i++){$off=$sto+$i*32;$n=[System.BitConverter]::ToUInt32($apxv,$off);$fo=[System.BitConverter]::ToUInt32($apxv,$off+16);$sz=[System.BitConverter]::ToUInt32($apxv,$off+20);if($n -eq 0x41544144){$do=$fo;$ds=$sz}}
if($do -gt 0){
  [System.BitConverter]::GetBytes([UInt64]5).CopyTo($apxv,$do+16)
  $sum=0;for($k=104;$k -lt $sto;$k++){$sum+=$apxv[$k]}
  [System.BitConverter]::GetBytes([UInt32]($sum -band 0xFFFFFFFF)).CopyTo($apxv,100)
  $dcs=0;for($k=$do;$k -lt ($do+$ds);$k++){$dcs+=$apxv[$k]}
  [System.BitConverter]::GetBytes([UInt32]($dcs -band 0xFFFFFFFF)).CopyTo($apxv,$sto+2*32+24)
  [System.IO.File]::WriteAllBytes("$BuildDir\payload_49q.apxv",$apxv)
  Write-Host "[bake] target_ticks=5, checksums updated"
}
Write-Host "[build] Complete!" -ForegroundColor Green
