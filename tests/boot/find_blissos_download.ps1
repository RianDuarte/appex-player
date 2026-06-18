# Find BlissOS 14 download link

$url = "https://sourceforge.net/projects/blissos-dev/files/BlissOS_14/"

try {
    Write-Host "Fetching $url ..."
    $response = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec 30
    $content = $response.Content
    Write-Host "Page content: $($content.Length) bytes"
    Write-Host ""

    # Find ISO links
    $pattern = 'href="/projects/blissos-dev/files/BlissOS_14/[^"]*\.iso[^"]*"'
    $matches = [regex]::Matches($content, $pattern)

    if ($matches.Count -gt 0) {
        Write-Host "ISOs found:" -ForegroundColor Green
        foreach ($m in $matches) {
            $cleanUrl = $m.Value -replace 'href="', '' -replace '"$', ''
            $fullUrl = "https://sourceforge.net$cleanUrl"
            Write-Host "  $fullUrl"
        }
    } else {
        Write-Host "No ISO links found with primary pattern"
        # Try alternative patterns
        $pattern2 = 'Bliss.*?\.iso'
        $matches2 = [regex]::Matches($content, $pattern2)
        if ($matches2.Count -gt 0) {
            Write-Host "ISOs found (alt):" -ForegroundColor Yellow
            foreach ($m in $matches2) {
                Write-Host "  $($m.Value)"
            }
        }

        # Show all hrefs with iso
        $isoHrefs = [regex]::Matches($content, 'href="([^"]*\.iso[^"]*)"')
        if ($isoHrefs.Count -gt 0) {
            Write-Host "All ISO links:" -ForegroundColor Yellow
            foreach ($m in $isoHrefs) {
                Write-Host "  $($m.Groups[1].Value)"
            }
        } else {
            Write-Host "No ISO links found in page"
            Write-Host "Page sample (first 5000 chars):"
            Write-Host $content.Substring(0, [Math]::Min(5000, $content.Length))
        }
    }
}
catch {
    Write-Host "ERROR: $_" -ForegroundColor Red
}
