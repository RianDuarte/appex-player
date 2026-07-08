# deploy_appexhyper_official_clean.ps1
# APPEXHyper Official Clean — BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1
# Deploys the official clean driver to C:\APPEXTest\appexhyper.sys

$ErrorActionPreference = "Stop"
$scriptPath = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $scriptPath "build"
$deployDir = "C:\APPEXTest"

$sysFile = "appexhyper.sys"
$pdbFile = "appexhyper.pdb"
$mapFile = "appexhyper.map"

Write-Host "========================================"
Write-Host "APPEXHyper Official Clean - Deploy"
Write-Host "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1"
Write-Host "========================================"
Write-Host ""

$srcSys = Join-Path $buildDir $sysFile
$srcPdb = Join-Path $buildDir $pdbFile
$srcMap = Join-Path $buildDir $mapFile

if (-not (Test-Path $srcSys)) { Write-Error "sys not found: $srcSys"; exit 1 }
if (-not (Test-Path $srcPdb)) { Write-Error "pdb not found: $srcPdb"; exit 1 }
if (-not (Test-Path $srcMap)) { Write-Error "map not found: $srcMap"; exit 1 }

# Create deploy directory
if (-not (Test-Path $deployDir)) {
    New-Item -ItemType Directory -Path $deployDir -Force | Out-Null
    Write-Host "Created: $deployDir"
}

# Rename existing appexhyper.sys if it exists
$destSys = Join-Path $deployDir $sysFile
if (Test-Path $destSys) {
    $stamp = (Get-Date -Format "yyyyMMdd-HHmmss")
    $renamed = "$destSys.STALE-BEFORE-OFFICIAL-CLEAN.$stamp"
    Rename-Item -LiteralPath $destSys -NewName (Split-Path $renamed -Leaf) -Force
    Write-Host "Renamed existing sys to: $renamed"
}

# Copy files
Copy-Item -LiteralPath $srcSys -Destination $destSys -Force
Copy-Item -LiteralPath $srcPdb -Destination (Join-Path $deployDir $pdbFile) -Force
Copy-Item -LiteralPath $srcMap -Destination (Join-Path $deployDir $mapFile) -Force
Write-Host "Copied: $sysFile, $pdbFile, $mapFile -> $deployDir"

# SHA256 checks
$sha256 = (Get-FileHash -LiteralPath $destSys -Algorithm SHA256).Hash
$origSha256 = (Get-FileHash -LiteralPath $srcSys -Algorithm SHA256).Hash
$MATCH = if ($origSha256 -eq $sha256) { 1 } else { 0 }

$gitHead = "unknown"
try {
    $gitHead = & git -C (Join-Path $scriptPath "..\..") rev-parse HEAD 2>$null
} catch { }

$certThumbprint = "unknown"
try {
    $sig = Get-AuthenticodeSignature -LiteralPath $destSys -ErrorAction SilentlyContinue
    if ($sig -and $sig.SignerCertificate) {
        $certThumbprint = $sig.SignerCertificate.Thumbprint
    }
} catch { }

$manifest = @{
    PhaseName = "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1"
    GitHead = $gitHead
    BuildSysPath = $srcSys
    BuildSysSha256 = $origSha256
    CopiedSysPath = $destSys
    CopiedSysSha256 = $sha256
    Size = (Get-Item $destSys).Length
    Timestamp = (Get-Date -Format "yyyy-MM-dd HH:mm:ss")
    Signed = if ($certThumbprint -ne "unknown") { 1 } else { 0 }
    CertThumbprint = $certThumbprint
    MATCH = $MATCH
}

$manifestPath = Join-Path $deployDir "appex_official_clean_manifest.json"
$manifest | ConvertTo-Json | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Write-Host "Manifest: $manifestPath"

Write-Host ""
Write-Host "========================================"
Write-Host "Deploy summary:"
Write-Host "  sys: $destSys"
Write-Host "  size: $((Get-Item $destSys).Length) bytes"
Write-Host "  SHA256: $sha256"
Write-Host "  MATCH: $MATCH"
Write-Host "  Signed: $(if ($certThumbprint -ne 'unknown') { 'yes' } else { 'no' })"
Write-Host "  Thumbprint: $certThumbprint"
Write-Host "========================================"

if ($MATCH -eq 0) {
    Write-Error "MATCH=0 - SHA256 mismatch!"
    exit 1
}

Write-Host ""
Write-Host "Deploy complete. MATCH=1."
exit 0
