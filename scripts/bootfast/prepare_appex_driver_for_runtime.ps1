param(
    [string]$SourceSys = "C:\Users\Rian\Desktop\appex player\driver\appexhyper\x64\Release\appexhyper.sys",
    [string]$DestDir = "C:\APPEXTest",
    [switch]$Force
)

Write-Host "========================================"
Write-Host "APPEX Driver Build/Deploy Provenance Guard"
Write-Host "========================================"
Write-Host ""

# Validate source .sys exists
if (-not (Test-Path $SourceSys)) {
    Write-Host "ERROR: Source .sys not found at $SourceSys"
    exit 1
}

$srcInfo = Get-Item $SourceSys
$srcHash = (Get-FileHash -LiteralPath $SourceSys -Algorithm SHA256).Hash

Write-Host "Build source:"
Write-Host "  Path  : $SourceSys"
Write-Host "  Size  : $($srcInfo.Length) bytes"
Write-Host "  SHA256: $srcHash"
Write-Host "  Created: $($srcInfo.CreationTime)"
Write-Host "  Modified: $($srcInfo.LastWriteTime)"
Write-Host ""

# Ensure destination directory exists
if (-not (Test-Path $DestDir)) {
    New-Item -ItemType Directory -Path $DestDir -Force | Out-Null
    Write-Host "Created destination: $DestDir"
}

$destPath = Join-Path -Path $DestDir -ChildPath "appexhyper.sys"

# Copy
Write-Host "Copying to $destPath ..."
Copy-Item -LiteralPath $SourceSys -Destination $destPath -Force
Write-Host ""

# Validate destination
if (-not (Test-Path $destPath)) {
    Write-Host "ERROR: Copy failed - destination file not found"
    exit 1
}

$destInfo = Get-Item $destPath
$destHash = (Get-FileHash -LiteralPath $destPath -Algorithm SHA256).Hash

Write-Host "Deployed target:"
Write-Host "  Path  : $destPath"
Write-Host "  Size  : $($destInfo.Length) bytes"
Write-Host "  SHA256: $destHash"
Write-Host "  Created: $($destInfo.CreationTime)"
Write-Host "  Modified: $($destInfo.LastWriteTime)"
Write-Host ""

# Compare
$match = ($srcHash -eq $destHash) -and ($srcInfo.Length -eq $destInfo.Length)
Write-Host "Comparison:"
Write-Host "  Size MATCH : $(if ($srcInfo.Length -eq $destInfo.Length) { '1' } else { '0' }) ($($srcInfo.Length) vs $($destInfo.Length))"
Write-Host "  Hash MATCH : $(if ($match) { '1' } else { '0' })"
Write-Host "  OVERALL    : $(if ($match) { 'PASS' } else { 'FAIL' })"

if (-not $match) {
    Write-Host ""
    Write-Host "ERROR: Binary mismatch! Deployment ABORTED."
    Write-Host "Source and destination files differ."
    exit 1
}

# Write manifest
$manifestPath = Join-Path -Path $DestDir -ChildPath "build_manifest.txt"
$now = Get-Date -Format "yyyy-MM-dd HH:mm:ss"
@"
APPEX Driver Build Manifest
============================
Generated: $now
Source: $SourceSys
Deployed: $destPath
Size: $($srcInfo.Length) bytes
SHA256: $srcHash
BuildPhase: BOOTFAST-5E-BUILD-ID-PROVENANCE1
BuildId: 0.1.0
"@ | Out-File -FilePath $manifestPath -Encoding ascii

Write-Host ""
Write-Host "Manifest written: $manifestPath"
Write-Host ""
Write-Host "MATCH=1 - Deployment verified."
