# Extract BlissOS ISO and prepare Android images for WHPX boot
# Extracts: kernel, ramdisk.img, system.img, vendor.img

param(
    [string]$IsoPath = "",
    [string]$OutputDir = ""
)

$ErrorActionPreference = "Stop"

if ($OutputDir -eq "") {
    $OutputDir = "C:\Users\Rian\Desktop\appex player\android-system\blissos_images"
}
if (-not (Test-Path $OutputDir)) {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " BlissOS ISO Extractor" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Find ISO
if ($IsoPath -eq "" -or -not (Test-Path $IsoPath)) {
    $searchPath = "C:\Users\Rian\Desktop\appex player\android-system\*.iso"
    $found = Get-ChildItem $searchPath -ErrorAction SilentlyContinue
    if ($found) {
        $IsoPath = $found[0].FullName
        Write-Host "Found ISO: $IsoPath"
    } else {
        Write-Host "ISO not found. Please specify path:"
        Write-Host "  .\extract_blissos.ps1 -IsoPath C:\path\to\BlissBass.iso"
        exit 1
    }
}

Write-Host "ISO: $IsoPath"
Write-Host "Output: $OutputDir"
Write-Host ""

# Mount the ISO
$mountDrive = $null
try {
    Write-Host "[1] Mounting ISO..."
    $mountResult = Mount-DiskImage -ImagePath $IsoPath -PassThru -ErrorAction Stop
    $mountDrive = ($mountResult | Get-Volume).DriveLetter + ":"
    Write-Host "  Mounted at: $mountDrive"
    Write-Host ""

    # List ISO contents
    Write-Host "[2] ISO contents:"
    Get-ChildItem "$mountDrive\" -Recurse -Depth 2 | ForEach-Object {
        $type = if ($_.PSIsContainer) { "[DIR]" } else { "     " }
        $size = if ($_.PSIsContainer) { "" } else { "{0,10:N0}" -f $_.Length }
        Write-Host "  $type $size $($_.Name)"
    }
    Write-Host ""

    # Extract files
    Write-Host "[3] Extracting boot images..."
    
    # Common locations in Android-x86/BlissOS ISOs:
    #   /kernel          - Linux kernel (bzImage)
    #   /initrd.img      - Initial ramdisk (gzipped cpio)
    #   /ramdisk.img     - Alternative ramdisk name
    #   /system.sfs      - SquashFS system image
    #   /system.img      - Raw system image
    #   /vendor.img      - Vendor partition
    
    $filesToExtract = @(
        @{Source="kernel"; Dest="kernel"},
        @{Source="initrd.img"; Dest="initrd.img"},
        @{Source="ramdisk.img"; Dest="ramdisk.img"},
        @{Source="system.sfs"; Dest="system.sfs"},
        @{Source="system.img"; Dest="system.img"},
        @{Source="vendor.img"; Dest="vendor.img"},
        @{Source="data.img"; Dest="data.img"}
    )
    
    foreach ($file in $filesToExtract) {
        $srcPath = Join-Path "$mountDrive\" $file.Source
        $dstPath = Join-Path $OutputDir $file.Dest
        
        if (Test-Path $srcPath) {
            Copy-Item $srcPath $dstPath -Force
            $size = (Get-Item $dstPath).Length
            Write-Host "  [OK] $($file.Source) -> $($file.Dest) ($([math]::Round($size/1MB, 1)) MB)"
        } else {
            Write-Host "  [--] $($file.Source) not found in ISO"
        }
    }
    
    Write-Host ""
    Write-Host "[4] Extraction summary:"
    Get-ChildItem $OutputDir | ForEach-Object {
        $sizeMB = [math]::Round($_.Length/1MB, 1)
        Write-Host "  $($_.Name): $sizeMB MB"
    }
    
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Green
    Write-Host " Extraction complete!" -ForegroundColor Green
    Write-Host " Files ready in: $OutputDir"
    Write-Host "========================================"
}
catch {
    Write-Host "ERROR: $_" -ForegroundColor Red
}
finally {
    # Dismount ISO
    if ($mountDrive) {
        Write-Host ""
        Write-Host "[5] Dismounting ISO..."
        try {
            Dismount-DiskImage -ImagePath $IsoPath -ErrorAction SilentlyContinue
            Write-Host "  Done"
        } catch {
            Write-Host "  Warning: $_"
        }
    }
}
