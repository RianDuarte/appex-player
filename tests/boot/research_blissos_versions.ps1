# Research BlissOS versions available on Sourceforge
$ErrorActionPreference = "Continue"

Write-Host "=== BlissOS Sourceforge: All directories ==="
try {
    $r = Invoke-WebRequest -Uri "https://sourceforge.net/projects/blissos-dev/files/" -UseBasicParsing -TimeoutSec 20
    $content = $r.Content

    # Find all folder links
    $folders = [regex]::Matches($content, 'title="([^"]+/)"')
    Write-Host "Directories:"
    foreach ($f in $folders) {
        $name = $f.Groups[1].Value -replace '/$', ''
        Write-Host "  $name"
    }
}
catch {
    Write-Host "  ERRO: $_"
}

Write-Host ""
Write-Host "=== BlissBass subdirectory ==="
try {
    $r2 = Invoke-WebRequest -Uri "https://sourceforge.net/projects/blissos-dev/files/BlissBass/" -UseBasicParsing -TimeoutSec 15
    $c2 = $r2.Content
    $dirs = [regex]::Matches($c2, 'title="([^"]+/)"')
    foreach ($d in $dirs) {
        Write-Host "  $($d.Groups[1].Value)"
    }
}
catch {
    Write-Host "  ERRO: $_"
}

Write-Host ""
Write-Host "=== BlissOS 14 subdirectory ==="
try {
    $r3 = Invoke-WebRequest -Uri "https://sourceforge.net/projects/blissos-dev/files/BlissOS_14/" -UseBasicParsing -TimeoutSec 15
    $c3 = $r3.Content
    Write-Host "  Status: 200 (directory exists)"
    $dirs = [regex]::Matches($c3, 'title="([^"]+/)"')
    foreach ($d in $dirs) {
        Write-Host "  $($d.Groups[1].Value)"
    }
    # Find any files
    $files = [regex]::Matches($c3, '([^"]*\.iso[^"]*)')
    foreach ($f in $files) {
        Write-Host "  ISO: $($f.Groups[1].Value)"
    }
}
catch {
    Write-Host "  ERRO: $_"
}

Write-Host ""
Write-Host "=== BlissOS 15 subdirectory ==="
try {
    $r4 = Invoke-WebRequest -Uri "https://sourceforge.net/projects/blissos-dev/files/BlissOS_15/" -UseBasicParsing -TimeoutSec 15
    Write-Host "  Exists: YES"
    $c4 = $r4.Content
    $dirs = [regex]::Matches($c4, 'title="([^"]+/)"')
    foreach ($d in $dirs) {
        Write-Host "  $($d.Groups[1].Value)"
    }
}
catch {
    Write-Host "  Exists: NO (404)"
}

Write-Host ""
Write-Host "=== Oscar64 subdirectory ==="
try {
    $r5 = Invoke-WebRequest -Uri "https://sourceforge.net/projects/blissos-dev/files/Oscar64/" -UseBasicParsing -TimeoutSec 15
    Write-Host "  Exists: YES"
    $c5 = $r5.Content
    $files = [regex]::Matches($c5, '([^"]*\.iso[^"]*)')
    foreach ($f in $files) {
        Write-Host "  $($f.Groups[1].Value)"
    }
}
catch {
    Write-Host "  Exists: NO"
}
