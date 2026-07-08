# verify_coreprobe_driver.ps1
# APPEXCoreProbe — Isolated Minimal Signed Driver Probe
# BOOTFAST-CORE-MICRODRIVER-PROBE1
# Verifies deployed driver integrity, SHA256 match, and signature.

$ErrorActionPreference = "Stop"
$deployDir = "C:\APPEXCoreProbeTest"
$manifestPath = Join-Path $deployDir "coreprobe_manifest.json"
$sysPath = Join-Path $deployDir "appexcoreprobe.sys"

Write-Host "========================================"
Write-Host "APPEXCoreProbe - Verify Deployed Driver"
Write-Host "BOOTFAST-CORE-MICRODRIVER-PROBE1"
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
    Write-Host "signtool not available for verification."
    $paExit = -1
    $kpExit = -1
}

# Check if APPEXCoreProbe service already exists
$svc = Get-Service "APPEXCoreProbe" -ErrorAction SilentlyContinue
if ($svc) {
    Write-Host ""
    Write-Host "WARNING: APPEXCoreProbe service already exists."
    Write-Host "  Status: $($svc.Status)"
    Write-Host "  Will be removed/recreated by the run script."
}

# Check that APPEXHyper is NOT touched
$hyperSvc = Get-Service "APPEXHyper" -ErrorAction SilentlyContinue
if ($hyperSvc) {
    Write-Host ""
    Write-Host "NOTE: APPEXHyper service exists but will NOT be touched."
} else {
    Write-Host ""
    Write-Host "OK: APPEXHyper service does not exist (1060)."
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
