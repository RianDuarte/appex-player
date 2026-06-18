# Find exact download links for BlissOS
$ErrorActionPreference = "Continue"

Write-Host "=== Sourceforge Files Page ==="
$sfUrl = "https://sourceforge.net/projects/blissos-dev/files/"
try {
    $resp = Invoke-WebRequest -Uri $sfUrl -UseBasicParsing -TimeoutSec 20
    $content = $resp.Content
    Write-Host "Page loaded: $($content.Length) bytes"
    Write-Host ""

    # Find all folder/file links
    $titleMatches = [regex]::Matches($content, 'title="([^"]*\/)"')
    Write-Host "Directories:"
    foreach ($m in $titleMatches) {
        $t = $m.Groups[1].Value
        if ($t -match 'Bliss|bliss|Android|android|x86') {
            Write-Host "  $t"
        }
    }

    Write-Host ""
    Write-Host "ISO files:"
    $isoMatches = [regex]::Matches($content, '([^"]*\.iso[^"]*)')
    foreach ($m in $isoMatches) {
        Write-Host "  $($m.Groups[1].Value)"
    }
}
catch {
    Write-Host "ERROR: $_"
}
