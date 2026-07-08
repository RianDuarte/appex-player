# verify_appexhyper_clean_driver.ps1
# APPEXHyperClean — Isolated Clean Core Driver Scaffold
# BOOTFAST-CORE-CLEAN-SCAFFOLD1
# Verifies deployed driver integrity, SHA256 match, and signature.
# OFFLINE ONLY: Does NOT create service or load driver.

$ErrorActionPreference = "Stop"
$deployDir = "C:\APPEXHyperCleanTest"
$manifestPath = Join-Path $deployDir "appexhyper_clean_manifest.json"
$sysPath = Join-Path $deployDir "appexhyper_clean.sys"
$pdbPath = Join-Path $deployDir "appexhyper_clean.pdb"
$mapPath = Join-Path $deployDir "appexhyper_clean.map"

Write-Host "========================================"
Write-Host "APPEXHyperClean - Verify Deployed Driver"
Write-Host "BOOTFAST-CORE-CLEAN-SCAFFOLD1"
Write-Host "========================================"
Write-Host ""

if (-not (Test-Path $manifestPath)) {
    Write-Error "Manifest not found at: $manifestPath. Deploy first."
    exit 1
}
if (-not (Test-Path $sysPath)) {
    Write-Error "sys not found at: $sysPath. Deploy first."
    exit 1
}

$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
Write-Host "Manifest loaded:"
Write-Host "  PhaseName: $($manifest.PhaseName)"
Write-Host "  GitHead: $($manifest.GitHead)"
Write-Host "  MATCH: $($manifest.MATCH)"
Write-Host ""

# Recalculate SHA256 of deployed sys
$currentSha = (Get-FileHash -LiteralPath $sysPath -Algorithm SHA256).Hash
$manifestSha = $manifest.CopiedSysSha256
$MATCH = if ($currentSha -eq $manifestSha) { 1 } else { 0 }

Write-Host "SHA256 comparison:"
Write-Host "  Manifest: $manifestSha"
Write-Host "  Current:  $currentSha"
Write-Host "  MATCH: $MATCH"

if ($MATCH -eq 0) {
    Write-Error "VERIFIED=0 - SHA256 mismatch! Binary modified after deploy."
    exit 1
}

# Confirm PDB and MAP exist
if (-not (Test-Path $pdbPath)) { Write-Error "pdb not found!"; exit 1 }
else { Write-Host "PDB: present ($((Get-Item $pdbPath).Length) bytes)" }

if (-not (Test-Path $mapPath)) { Write-Error "map not found!"; exit 1 }
else { Write-Host "MAP: present ($((Get-Item $mapPath).Length) bytes)" }

# Verify signature
try {
    $sig = Get-AuthenticodeSignature -LiteralPath $sysPath -ErrorAction SilentlyContinue
    if ($sig -and ($sig.Status -eq "Valid")) {
        Write-Host ""
        Write-Host "Signature: VALID"
        Write-Host "  Subject: $($sig.SignerCertificate.Subject)"
        Write-Host "  Thumbprint: $($sig.SignerCertificate.Thumbprint)"
        Write-Host "  NotAfter: $($sig.SignerCertificate.NotAfter)"
        $signed = 1
    } else {
        Write-Host ""
        Write-Host "Signature: NOT VALID or NOT FOUND"
        if ($sig) { Write-Host "  Status: $($sig.Status)" }
        $signed = 0
    }
} catch {
    Write-Host ""
    Write-Host "Signature check failed: $_"
    $signed = 0
}

# Also try signtool verify
$signtool = Get-Command "signtool.exe" -ErrorAction SilentlyContinue
if (-not $signtool) {
    $signtoolPath = "C:\Program Files (x86)\Windows Kits\10\bin\10.0.28000.0\x64\signtool.exe"
    if (-not (Test-Path $signtoolPath)) {
        $signtoolPath = "C:\Program Files (x86)\Windows Kits\10\bin\x64\signtool.exe"
    }
} else {
    $signtoolPath = $signtool.Source
}

if (Test-Path $signtoolPath) {
    Write-Host ""
    Write-Host "signtool /pa verify:"
    & $signtoolPath verify /pa /v $sysPath 2>&1 | ForEach-Object { Write-Host "  $_" }
    $paExit = $LASTEXITCODE
    Write-Host ""
    Write-Host "signtool /kp verify:"
    & $signtoolPath verify /kp /v $sysPath 2>&1 | ForEach-Object { Write-Host "  $_" }
    $kpExit = $LASTEXITCODE
} else {
    Write-Host "signtool not available."
    $paExit = -1
    $kpExit = -1
}

# Check that APPEXHyper service is NOT touched
$hyperSvc = Get-Service "APPEXHyper" -ErrorAction SilentlyContinue
if ($hyperSvc) {
    Write-Host ""
    Write-Host "NOTE: APPEXHyper service exists (status: $($hyperSvc.Status)) but will NOT be touched."
} else {
    Write-Host ""
    Write-Host "OK: APPEXHyper service does not exist (1060)."
}

# Confirm APPEXHyperClean service does NOT exist
$cleanSvc = Get-Service "APPEXHyperClean" -ErrorAction SilentlyContinue
if ($cleanSvc) {
    Write-Host ""
    Write-Host "WARNING: APPEXHyperClean service already exists! It should not exist in this phase."
    Write-Host "  Will NOT start it."
} else {
    Write-Host ""
    Write-Host "OK: APPEXHyperClean service does not exist (1060)."
}

Write-Host ""
Write-Host "========================================"
Write-Host "VERIFIED=$MATCH"
Write-Host "Signed=$signed"
Write-Host "========================================"

if ($MATCH -eq 1) {
    exit 0
} else {
    exit 1
}
