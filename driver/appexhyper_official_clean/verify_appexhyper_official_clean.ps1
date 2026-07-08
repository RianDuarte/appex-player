# verify_appexhyper_official_clean.ps1
# APPEXHyper Official Clean — BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1
# Verifies deployed official clean driver.

$ErrorActionPreference = "Stop"
$deployDir = "C:\APPEXTest"
$manifestPath = Join-Path $deployDir "appex_official_clean_manifest.json"
$sysPath = Join-Path $deployDir "appexhyper.sys"
$pdbPath = Join-Path $deployDir "appexhyper.pdb"
$mapPath = Join-Path $deployDir "appexhyper.map"

Write-Host "========================================"
Write-Host "APPEXHyper Official Clean - Verify"
Write-Host "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1"
Write-Host "========================================"
Write-Host ""

if (-not (Test-Path $manifestPath)) { Write-Error "Manifest not found."; exit 1 }
if (-not (Test-Path $sysPath)) { Write-Error "sys not found."; exit 1 }

$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
Write-Host "Manifest loaded: PhaseName=$($manifest.PhaseName) MATCH=$($manifest.MATCH)"

$currentSha = (Get-FileHash -LiteralPath $sysPath -Algorithm SHA256).Hash
$manifestSha = $manifest.CopiedSysSha256
$MATCH = if ($currentSha -eq $manifestSha) { 1 } else { 0 }

Write-Host "SHA256: Manifest=$manifestSha Current=$currentSha MATCH=$MATCH"

if ($MATCH -eq 0) { Write-Error "VERIFIED=0"; exit 1 }

if (-not (Test-Path $pdbPath)) { Write-Error "pdb not found!"; exit 1 }
else { Write-Host "PDB: $((Get-Item $pdbPath).Length) bytes" }

if (-not (Test-Path $mapPath)) { Write-Error "map not found!"; exit 1 }
else { Write-Host "MAP: $((Get-Item $mapPath).Length) bytes" }

try {
    $sig = Get-AuthenticodeSignature -LiteralPath $sysPath -ErrorAction SilentlyContinue
    if ($sig -and ($sig.Status -eq "Valid")) {
        Write-Host "Signature: VALID ($($sig.SignerCertificate.Subject))"
        $signed = 1
    } else {
        Write-Host "Signature: NOT VALID"
        $signed = 0
    }
} catch {
    Write-Host "Signature check failed: $_"
    $signed = 0
}

# Check APPEXHyper service does not exist before test
$svc = Get-Service "APPEXHyper" -ErrorAction SilentlyContinue
if ($svc) {
    Write-Host "WARNING: APPEXHyper service exists (status=$($svc.Status)). Will replace."
} else {
    Write-Host "OK: APPEXHyper service does not exist (1060)."
}

Write-Host ""
Write-Host "VERIFIED=$MATCH Signed=$signed"
if ($MATCH -eq 1) { exit 0 } else { exit 1 }
