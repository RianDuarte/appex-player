param(
    [string]$ManifestPath = "C:\APPEXTest\appex_runtime_manifest.json",
    [string]$SysPath = "C:\APPEXTest\appexhyper.sys",
    [string]$ServiceName = "APPEXHyper"
)

Write-Host "========================================"
Write-Host "APPEX Runtime Binary Verifier"
Write-Host "HARDSTOP - Pre-Runtime Guard v1"
Write-Host "========================================"

$failed = $false

if (-not (Test-Path $ManifestPath)) {
    Write-Host "ERROR: Manifest not found at $ManifestPath"
    Write-Host "HARDSTOP: No manifest - cannot verify binary"
    exit 2
}

Write-Host "Manifest found: $ManifestPath"
$manifest = Get-Content -Raw -LiteralPath $ManifestPath | ConvertFrom-Json
Write-Host ("  ExpectedPhase: " + $manifest.ExpectedPhase)
Write-Host ("  BuildSha256  : " + $manifest.BuildSha256)
Write-Host ("  CopiedSha256 : " + $manifest.CopiedSha256)
Write-Host ("  GitHead      : " + $manifest.GitHead)
Write-Host ("  MATCH        : " + $manifest.MATCH)

if (-not (Test-Path $SysPath)) {
    Write-Host "ERROR: .sys not found at $SysPath"
    Write-Host "HARDSTOP: Binary file missing"
    exit 3
}

$sysInfo = Get-Item $SysPath
$sysHash = (Get-FileHash -LiteralPath $SysPath -Algorithm SHA256).Hash

Write-Host "Current binary:"
Write-Host "  Path  : $SysPath"
Write-Host ("  Size  : " + $sysInfo.Length + " bytes")
Write-Host "  SHA256: $sysHash"

if ($sysHash -ne $manifest.CopiedSha256) {
    Write-Host "ERROR: SHA256 mismatch!"
    Write-Host ("  Manifest CopiedSha256: " + $manifest.CopiedSha256)
    Write-Host ("  Actual SHA256        : " + $sysHash)
    $failed = $true
}

if ($sysInfo.Length -ne $manifest.CopiedSize) {
    Write-Host "ERROR: Size mismatch!"
    Write-Host ("  Manifest CopiedSize: " + $manifest.CopiedSize)
    Write-Host ("  Actual Size        : " + $sysInfo.Length)
    $failed = $true
}

$svcCheck = sc.exe query $ServiceName 2>&1
if ($LASTEXITCODE -eq 0) {
    $qc = sc.exe qc $ServiceName 2>&1
    $binaryPathLine = $qc | Select-String "BINARY_PATH_NAME"
    if ($binaryPathLine) {
        $parts = $binaryPathLine -split ":", 2
        if ($parts.Count -ge 2) {
            $binaryPath = $parts[1].Trim()
            Write-Host ("Service BINARY_PATH_NAME: " + $binaryPath)
            $expectedPath = "\??\" + $SysPath
            if ($binaryPath -ne $expectedPath) {
                Write-Host "ERROR: BINARY_PATH_NAME mismatch!"
                Write-Host ("  Expected: " + $expectedPath)
                Write-Host ("  Actual  : " + $binaryPath)
                $failed = $true
            } else {
                Write-Host "  BINARY_PATH_NAME verified OK"
            }
        }
    }
} else {
    Write-Host ("Service " + $ServiceName + " does not exist (exit code " + $LASTEXITCODE + ")")
}

if ($failed) {
    Write-Host "VERIFIED=0"
    Write-Host "HARDSTOP: Binary verification failed - do not proceed with runtime"
    exit 1
}

Write-Host "VERIFIED=1"
Write-Host "HARDSTOP: Binary verification PASSED - safe to proceed"
exit 0
