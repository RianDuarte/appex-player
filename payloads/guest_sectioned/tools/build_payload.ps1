param([string]$NasmPath = "", [string]$PythonPath = "python")
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = Resolve-Path "$ScriptDir\..\src"
$BuildDir = "$ScriptDir\..\build"
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null }
$BuildDir = Resolve-Path $BuildDir

$nasm = $NasmPath
if (-not $nasm) {
    $candidates = @("nasm.exe", "C:\Program Files\CodeBlocks\MinGW\bin\nasm.exe")
    foreach ($c in $candidates) { $r = Get-Command $c -ErrorAction SilentlyContinue; if ($r) { $nasm = $r.Source; break } }
}
if (-not $nasm) { Write-Host "ERROR: NASM not found" -ForegroundColor Red; exit 1 }

Write-Host "========================================"
Write-Host " 4.8W Sectioned Payload (with .data)"
Write-Host "========================================"
Write-Host ""

& $nasm -f bin "$SrcDir\text.asm" -o "$BuildDir\text_48w.bin" -i "$SrcDir"
if ($LASTEXITCODE -ne 0) { exit 1 }

& $nasm -f bin "$SrcDir\handler.asm" -o "$BuildDir\handler_48w.bin" -i "$SrcDir"
if ($LASTEXITCODE -ne 0) { exit 1 }

Copy-Item "$SrcDir\data.bin" "$BuildDir\data_48w.bin" -Force

Write-Host "[build] NASM compilation OK"

& $PythonPath "$ScriptDir\pack_apxp_sectioned.py" --text "$BuildDir\text_48w.bin" --handler "$BuildDir\handler_48w.bin" --data "$BuildDir\data_48w.bin" -o "$BuildDir\payload_48w.apxv" --expected-serial "WDCMH"

Write-Host ""
Write-Host "[build] Build complete!" -ForegroundColor Green
