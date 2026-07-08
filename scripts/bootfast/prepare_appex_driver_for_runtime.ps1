param(
    [string]$SourceSys = "C:\Users\Rian\Desktop\appex player\driver\appexhyper\x64\Release\appexhyper.sys",
    [string]$DestDir = "C:\APPEXTest",
    [string]$ExpectedPhase = "BOOTFAST-5E-BUILD-ID-PROVENANCE1",
    [switch]$Force
)

Write-Host "========================================"
Write-Host "APPEX Driver Build/Deploy Provenance Guard"
Write-Host "HARDSTOP - Deploy Guard v1"
Write-Host "========================================"

if (-not (Test-Path $SourceSys)) {
    Write-Host "ERROR: Source .sys not found at $SourceSys"
    exit 1
}

$srcInfo = Get-Item $SourceSys
$srcHash = (Get-FileHash -LiteralPath $SourceSys -Algorithm SHA256).Hash

Write-Host "Build source:"
Write-Host "  Path  : $SourceSys"
Write-Host ("  Size  : " + $srcInfo.Length + " bytes")
Write-Host "  SHA256: $srcHash"
Write-Host ("  Modified: " + $srcInfo.LastWriteTime)

if (-not (Test-Path $DestDir)) {
    New-Item -ItemType Directory -Path $DestDir -Force | Out-Null
    Write-Host "Created destination: $DestDir"
}

$destPath = Join-Path -Path $DestDir -ChildPath "appexhyper.sys"

if (Test-Path $destPath) {
    Write-Host "Removing old deployment: $destPath"
    Remove-Item -LiteralPath $destPath -Force
}

Write-Host "Copying to $destPath ..."
Copy-Item -LiteralPath $SourceSys -Destination $destPath -Force

if (-not (Test-Path $destPath)) {
    Write-Host "ERROR: Copy failed - destination file not found"
    exit 1
}

$destInfo = Get-Item $destPath
$destHash = (Get-FileHash -LiteralPath $destPath -Algorithm SHA256).Hash

Write-Host "Deployed target:"
Write-Host "  Path  : $destPath"
Write-Host ("  Size  : " + $destInfo.Length + " bytes")
Write-Host "  SHA256: $destHash"
Write-Host ("  Modified: " + $destInfo.LastWriteTime)

$sizeMatch = ($srcInfo.Length -eq $destInfo.Length)
$hashMatch = ($srcHash -eq $destHash)
$match = $sizeMatch -and $hashMatch

Write-Host "Comparison:"
$sizeMatchStr = if ($sizeMatch) { '1' } else { '0' }
Write-Host ("  Size MATCH : " + $sizeMatchStr + " (" + $srcInfo.Length + " vs " + $destInfo.Length + ")")
$hashMatchStr = if ($hashMatch) { '1' } else { '0' }
Write-Host ("  Hash MATCH : " + $hashMatchStr)
$overallStr = if ($match) { 'PASS' } else { 'FAIL' }
Write-Host ("  OVERALL    : " + $overallStr)

if (-not $match) {
    Write-Host "HARDSTOP: Binary mismatch! Deployment ABORTED."
    Write-Host "Deleting corrupted target: $destPath"
    Remove-Item -LiteralPath $destPath -Force -ErrorAction SilentlyContinue
    Write-Host "MATCH=0 HARDSTOP"
    exit 2
}

$gitHead = "unknown"
try {
    $gitHead = git -C (Split-Path -Parent (Split-Path -Parent $SourceSys)) rev-parse --short HEAD 2>$null
    if (-not $gitHead) { $gitHead = "unknown" }
} catch { $gitHead = "unknown" }

$manifest = @{
    SchemaVersion  = 1
    BuildSysPath   = $SourceSys
    BuildSize      = $srcInfo.Length
    BuildSha256    = $srcHash
    CopiedSysPath  = $destPath
    CopiedSize     = $destInfo.Length
    CopiedSha256   = $destHash
    Timestamp      = (Get-Date -Format "yyyy-MM-dd HH:mm:ss")
    GitHead        = $gitHead
    ExpectedPhase  = $ExpectedPhase
    MATCH          = 1
}

$manifestPath = Join-Path -Path $DestDir -ChildPath "appex_runtime_manifest.json"
$manifest | ConvertTo-Json | Out-File -FilePath $manifestPath -Encoding ascii

Write-Host "Manifest written: $manifestPath"

$legacyManifestPath = Join-Path -Path $DestDir -ChildPath "build_manifest.txt"
$now = Get-Date -Format "yyyy-MM-dd HH:mm:ss"
$legacyContent = @"
APPEX Driver Build Manifest
============================
Generated: $now
Source: $SourceSys
Deployed: $destPath
Size: $($srcInfo.Length) bytes
SHA256: $srcHash
BuildPhase: $ExpectedPhase
BuildId: 0.1.0
GitHead: $gitHead
MATCH: 1
"@
$legacyContent | Out-File -FilePath $legacyManifestPath -Encoding ascii

Write-Host "Legacy manifest written: $legacyManifestPath"
Write-Host "MATCH=1 - Deployment verified."
