# deploy_coreprobe_driver.ps1
# APPEXCoreProbe — Isolated Minimal Signed Driver Probe
# BOOTFAST-CORE-MICRODRIVER-PROBE1
# Deploys the built and signed driver to C:\APPEXCoreProbeTest

$ErrorActionPreference = "Stop"
$scriptPath = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $scriptPath "build"
$deployDir = "C:\APPEXCoreProbeTest"

$sysFile = "appexcoreprobe.sys"
$pdbFile = "appexcoreprobe.pdb"
$mapFile = "appexcoreprobe.map"

Write-Host "========================================"
Write-Host "APPEXCoreProbe - Deploy Driver"
Write-Host "BOOTFAST-CORE-MICRODRIVER-PROBE1"
Write-Host "========================================"
Write-Host ""

# Check build artifacts exist
$sysPath = Join-Path $buildDir $sysFile
$pdbPath = Join-Path $buildDir $pdbFile
$mapPath = Join-Path $buildDir $mapFile

if (-not (Test-Path $sysPath)) { Write-Error "sys not found: $sysPath"; exit 1 }
if (-not (Test-Path $pdbPath)) { Write-Error "pdb not found: $pdbPath"; exit 1 }
if (-not (Test-Path $mapPath)) { Write-Error "map not found: $mapPath"; exit 1 }

# Create deploy directory
if (-not (Test-Path $deployDir)) {
    New-Item -ItemType Directory -Path $deployDir -Force | Out-Null
    Write-Host "Created: $deployDir"
}

# Copy files
Copy-Item -LiteralPath $sysPath -Destination (Join-Path $deployDir $sysFile) -Force
Copy-Item -LiteralPath $pdbPath -Destination (Join-Path $deployDir $pdbFile) -Force
Copy-Item -LiteralPath $mapPath -Destination (Join-Path $deployDir $mapFile) -Force
Write-Host "Copied: $sysFile, $pdbFile, $mapFile -> $deployDir"

# Get SHA256 of copied sys
$copiedSysPath = Join-Path $deployDir $sysFile
$sha256 = (Get-FileHash -LiteralPath $copiedSysPath -Algorithm SHA256).Hash

# Get original SHA256 from build
$origSha256 = (Get-FileHash -LiteralPath $sysPath -Algorithm SHA256).Hash
$MATCH = if ($origSha256 -eq $sha256) { 1 } else { 0 }

# Get git head
$gitHead = "unknown"
try {
    $gitHead = & git -C (Join-Path $scriptPath "..\..") rev-parse HEAD 2>$null
} catch { }

# Get certificate thumbprint from the sys
$certThumbprint = "unknown"
try {
    $sig = Get-AuthenticodeSignature -LiteralPath $copiedSysPath -ErrorAction SilentlyContinue
    if ($sig -and $sig.SignerCertificate) {
        $certThumbprint = $sig.SignerCertificate.Thumbprint
    }
} catch { }

# Create manifest
$manifest = @{
    PhaseName = "BOOTFAST-CORE-MICRODRIVER-PROBE1"
    GitHead = $gitHead
    BuildSysPath = $sysPath
    BuildSysSha256 = $origSha256
    CopiedSysPath = $copiedSysPath
    CopiedSysSha256 = $sha256
    Size = (Get-Item $copiedSysPath).Length
    Timestamp = (Get-Date -Format "yyyy-MM-dd HH:mm:ss")
    Signed = if ($certThumbprint -ne "unknown") { 1 } else { 0 }
    CertThumbprint = $certThumbprint
    MATCH = $MATCH
}

$manifestPath = Join-Path $deployDir "coreprobe_manifest.json"
$manifest | ConvertTo-Json | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Write-Host "Manifest: $manifestPath"

Write-Host ""
Write-Host "========================================"
Write-Host "Deploy summary:"
Write-Host "  sys: $copiedSysPath"
Write-Host "  size: $((Get-Item $copiedSysPath).Length) bytes"
Write-Host "  SHA256: $sha256"
Write-Host "  MATCH: $MATCH"
Write-Host "  Signed: $(if ($certThumbprint -ne 'unknown') { 'yes' } else { 'no' })"
Write-Host "  Thumbprint: $certThumbprint"
Write-Host "========================================"

if ($MATCH -eq 0) {
    Write-Error "MATCH=0 - SHA256 mismatch between build and deploy!"
    exit 1
}

Write-Host ""
Write-Host "Deploy complete. MATCH=1."
exit 0
