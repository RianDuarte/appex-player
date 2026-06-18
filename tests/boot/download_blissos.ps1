# Download BlissOS ISO for APPEXPlayer MVP
# This script downloads the BlissBass Android 13 x86_64 ISO
# and prepares the images for boot.

param(
    [string]$OutputDir = "",
    [int]$TimeoutSec = 1800
)

$ErrorActionPreference = "Stop"

if ($OutputDir -eq "") {
    $OutputDir = "C:\Users\Rian\Desktop\appex player\android-system"
}

# Ensure output directory exists
if (-not (Test-Path $OutputDir)) {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

$isoFile = Join-Path $OutputDir "BlissBass_GO-x86_64-2023101123.iso"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " BlissOS ISO Download" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Source: Sourceforge.net (blissos-dev project)"
Write-Host "File:   BlissBass_GO-x86_64-2023101123.iso"
Write-Host "Size:   ~1.5 GB"
Write-Host "Output: $isoFile"
Write-Host ""

# Check if already downloaded
if (Test-Path $isoFile) {
    $existingSize = (Get-Item $isoFile).Length
    Write-Host "File already exists: $existingSize bytes"
    if ($existingSize -gt 1GB) {
        Write-Host "File seems complete. Skipping download."
        Write-Host "Output: $isoFile"
        exit 0
    } else {
        Write-Host "File incomplete ($([math]::Round($existingSize/1MB, 1)) MB), re-downloading..."
        Remove-Item $isoFile -Force
    }
}

Write-Host "Downloading (timeout: ${TimeoutSec}s)..."
Write-Host "This may take a while depending on your internet speed."
Write-Host ""

$isoUrl = "https://sourceforge.net/projects/blissos-dev/files/BlissBass/x86_64/Go/foss/20231011/BlissBass_GO-x86_64-2023101123.iso/download"

try {
    $wc = New-Object System.Net.WebClient
    $wc.DownloadFile($isoUrl, $isoFile)
    
    if (Test-Path $isoFile) {
        $size = (Get-Item $isoFile).Length
        $sizeGB = [math]::Round($size/1GB, 2)
        Write-Host ""
        Write-Host "Download complete!" -ForegroundColor Green
        Write-Host "  File: $isoFile"
        Write-Host "  Size: $size bytes ($sizeGB GB)"
        exit 0
    }
} catch {
    Write-Host ""
    Write-Host "Download failed: $_" -ForegroundColor Red
    Write-Host ""
    Write-Host "Manual download instructions:" -ForegroundColor Yellow
    Write-Host "  1. Open in browser:"
    Write-Host "     https://sourceforge.net/projects/blissos-dev/files/BlissBass/x86_64/Go/foss/20231011/"
    Write-Host "  2. Download: BlissBass_GO-x86_64-2023101123.iso"
    Write-Host "  3. Save to: $isoFile"
    Write-Host "  4. Re-run this script to proceed with extraction"
    exit 1
}
