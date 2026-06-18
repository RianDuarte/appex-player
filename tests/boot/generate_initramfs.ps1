# APPEXPlayer - Generate Initramfs with BusyBox
param(
    [string]$BusyBoxUrl = "https://busybox.net/downloads/binaries/1.35.0-x86_64-linux-musl/busybox"
)

$OutputDir = Join-Path $PSScriptRoot "..\..\tests\boot"
if (-not (Test-Path $OutputDir)) {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

$OutputFile = Join-Path $OutputDir "initramfs.cpio.gz"
$BusyBoxLocal = Join-Path $OutputDir "busybox"

function Write-CpioHeader {
    param($Writer, [string]$Name, [int]$Mode = 0x81A4, [int]$FileSize = 0,
          [int]$DevMajor = 0, [int]$DevMinor = 0, [int]$RdevMajor = 0, [int]$RdevMinor = 0,
          [int]$UID = 0, [int]$GID = 0, [int]$Nlink = 1, [long]$Mtime = 0, [int]$Ino = 0)

    $nameBytes = [System.Text.Encoding]::ASCII.GetBytes($Name)
    $nameLen = $nameBytes.Length
    $namePad = (4 - ($nameLen % 4)) % 4

    $header = "070701"  # magic
    $header += ("{0:X8}" -f $Ino)
    $header += ("{0:X8}" -f $Mode)
    $header += ("{0:X8}" -f $UID)
    $header += ("{0:X8}" -f $GID)
    $header += ("{0:X8}" -f $Nlink)
    $header += ("{0:X8}" -f $Mtime)
    $header += ("{0:X8}" -f $FileSize)
    $header += ("{0:X8}" -f $DevMajor)
    $header += ("{0:X8}" -f $DevMinor)
    $header += ("{0:X8}" -f $RdevMajor)
    $header += ("{0:X8}" -f $RdevMinor)
    $header += ("{0:X8}" -f ($nameLen + $namePad + 110))
    $header += "00000000"

    $headerBytes = [System.Text.Encoding]::ASCII.GetBytes($header)
    $Writer.Write($headerBytes)
    $Writer.Write($nameBytes)
    for ($i = 0; $i -lt $namePad; $i++) { $Writer.Write([byte]0) }
}

function Write-CpioFile {
    param($Writer, [string]$Name, [byte[]]$Data, [int]$Mode = 0x81A4)
    Write-CpioHeader -Writer $Writer -Name $Name -FileSize $Data.Length -Mode $Mode
    $Writer.Write($Data)
    $pad = (4 - ($Data.Length % 4)) % 4
    for ($i = 0; $i -lt $pad; $i++) { $Writer.Write([byte]0) }
}

function Write-CpioDir {
    param($Writer, [string]$Name, [int]$Mode = 0x41ED)
    Write-CpioHeader -Writer $Writer -Name $Name -Mode $Mode
}

function Write-CpioSymlink {
    param($Writer, [string]$Name, [string]$Target)
    $targetBytes = [System.Text.Encoding]::ASCII.GetBytes($Target)
    Write-CpioHeader -Writer $Writer -Name $Name -Mode 0xA1FF -FileSize $targetBytes.Length
    $Writer.Write($targetBytes)
    $pad = (4 - ($targetBytes.Length % 4)) % 4
    for ($i = 0; $i -lt $pad; $i++) { $Writer.Write([byte]0) }
}

function Write-CpioNode {
    param($Writer, [string]$Name, [int]$Mode, [int]$RdevMajor, [int]$RdevMinor)
    Write-CpioHeader -Writer $Writer -Name $Name -Mode $Mode -RdevMajor $RdevMajor -RdevMinor $RdevMinor
}

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " Initramfs Generator" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

# Try to download BusyBox
$busyboxDownloaded = $false
if (-not (Test-Path $BusyBoxLocal)) {
    Write-Host "[1/3] Downloading BusyBox..."
    try {
        $webClient = New-Object System.Net.WebClient
        $webClient.DownloadFile($BusyBoxUrl, $BusyBoxLocal)
        if ((Get-Item $BusyBoxLocal).Length -gt 100000) {
            $busyboxDownloaded = $true
            Write-Host "  [OK] $((Get-Item $BusyBoxLocal).Length) bytes"
        } else {
            Remove-Item $BusyBoxLocal -Force
        }
    } catch {
        Write-Host "  [WARN] Download failed: $_"
    }
} else {
    $busyboxDownloaded = $true
    Write-Host "  [OK] Cached"
}

Write-Host "[2/3] Creating initramfs..."

$stream = New-Object System.IO.FileStream($OutputFile, [System.IO.FileMode]::Create)
$gzipStream = New-Object System.IO.Compression.GZipStream($stream, [System.IO.Compression.CompressionMode]::Compress)
$writer = New-Object System.IO.BinaryWriter($gzipStream)

Write-CpioDir -Writer $writer -Name "." -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "dev" -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "bin" -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "etc" -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "proc" -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "sys" -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "tmp" -Mode 0x41ED
Write-CpioDir -Writer $writer -Name "root" -Mode 0x41ED

Write-CpioNode -Writer $writer -Name "dev/console" -Mode 0x21B5 -RdevMajor 5 -RdevMinor 1
Write-CpioNode -Writer $writer -Name "dev/null" -Mode 0x21B5 -RdevMajor 1 -RdevMinor 3
Write-CpioNode -Writer $writer -Name "dev/ttyS0" -Mode 0x21B5 -RdevMajor 4 -RdevMinor 64

if ($busyboxDownloaded) {
    $busyboxBytes = [System.IO.File]::ReadAllBytes($BusyBoxLocal)
    Write-CpioFile -Writer $writer -Name "bin/busybox" -Data $busyboxBytes -Mode 0x81ED
    Write-CpioSymlink -Writer $writer -Name "bin/sh" -Target "/bin/busybox"

    # Use single-quoted here-string to prevent PowerShell expansion
    $initContent = @'
#!/bin/busybox sh

# APPEXPlayer - Initramfs boot script
echo "APPEX: initramfs started"
echo "APPEX: mounting filesystems"

mount -t proc none /proc 2>/dev/null
mount -t sysfs none /sys 2>/dev/null
mount -t tmpfs none /tmp 2>/dev/null

echo "APPEX: kernel: $(cat /proc/version 2>/dev/null | head -1)"
echo "APPEX: memory: $(grep MemTotal /proc/meminfo 2>/dev/null)"
echo "APPEX: CPU: $(grep 'model name' /proc/cpuinfo 2>/dev/null | head -1)"
echo "APPEX: cores: $(grep -c processor /proc/cpuinfo 2>/dev/null)"

echo "APPEX: checking virtio devices..."
if [ -d /sys/bus/virtio/devices ]; then
    for d in /sys/bus/virtio/devices/*; do
        if [ -d "$d" ]; then
            echo "APPEX:   virtio device: $(cat $d/device 2>/dev/null)"
        fi
    done
else
    echo "APPEX:   no virtio sysfs"
fi

if ls /dev/vd* >/dev/null 2>&1; then
    echo "APPEX: virtio-blk DETECTED: $(ls /dev/vd* 2>/dev/null)"
else
    echo "APPEX: no virtio-blk devices"
fi

echo ""
echo "========================================"
echo " APPEXPlayer - BusyBox Shell"
echo " Boot Complete"
echo "========================================"
echo ""

exec /bin/busybox sh
'@
    Write-CpioFile -Writer $writer -Name "init" -Data ([System.Text.Encoding]::ASCII.GetBytes($initContent)) -Mode 0x81ED
} else {
    # Fallback init script without BusyBox
    $initFallback = @'
#!/bin/sh

echo_boot_status() {
    echo "$1" > /dev/ttyS0 2>/dev/null
    echo "$1" > /dev/console 2>/dev/null
}

echo_boot_status "APPEX: initramfs started"

mount -t proc none /proc 2>/dev/null
echo_boot_status "APPEX: proc mounted"

echo_boot_status "APPEX: boot sequence initiated"
echo_boot_status "APPEX: waiting..."

while true; do
    echo_boot_status "APPEX: system running"
    i=0
    while [ $i -lt 500000 ]; do i=$((i+1)); done
done
'@
    Write-CpioFile -Writer $writer -Name "init" -Data ([System.Text.Encoding]::ASCII.GetBytes($initFallback)) -Mode 0x81ED
}

Write-CpioHeader -Writer $writer -Name "TRAILER!!!" -FileSize 0

$writer.Flush()
$gzipStream.Flush()
$gzipStream.Close()
$writer.Close()
$stream.Close()

$fileSize = (Get-Item $OutputFile).Length
Write-Host "[3/3] Initramfs generated: $fileSize bytes"

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host " Files ready in: $OutputDir"
Write-Host "========================================"
Get-ChildItem $OutputDir | Where-Object { $_.Extension -in ".bin", ".gz", "" -and $_.Length -gt 0 } | ForEach-Object {
    Write-Host "  $($_.Name): $($_.Length) bytes"
}
Write-Host "========================================"
