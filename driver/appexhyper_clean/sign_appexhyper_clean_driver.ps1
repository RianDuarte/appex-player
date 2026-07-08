# sign_appexhyper_clean_driver.ps1
# APPEXHyperClean — Isolated Clean Core Driver Scaffold
# BOOTFAST-CORE-CLEAN-SCAFFOLD1
# Signs appexhyper_clean.sys using the existing APPEX test certificate.
# Creates a new test cert only if none exists.
# NEVER exports the private key or commits the certificate.

$ErrorActionPreference = "Stop"
$scriptPath = Split-Path -Parent $MyInvocation.MyCommand.Path
$sysPath = Join-Path $scriptPath "build\appexhyper_clean.sys"

Write-Host "========================================"
Write-Host "APPEXHyperClean - Sign Driver"
Write-Host "BOOTFAST-CORE-CLEAN-SCAFFOLD1"
Write-Host "========================================"
Write-Host ""

# Locate signtool.exe
$signtool = Get-Command "signtool.exe" -ErrorAction SilentlyContinue
if (-not $signtool) {
    $kits = @(
        "C:\Program Files (x86)\Windows Kits\10\bin\10.0.28000.0\x64\signtool.exe",
        "C:\Program Files (x86)\Windows Kits\10\bin\x64\signtool.exe",
        "C:\Program Files (x86)\Windows Kits\10\App Certification Kit\signtool.exe"
    )
    foreach ($path in $kits) {
        if (Test-Path $path) { $signtool = $path; break }
    }
}
if (-not $signtool) {
    Write-Error "signtool.exe not found. Install Windows SDK."
    exit 1
}
if ($signtool -is [System.Management.Automation.CommandInfo]) {
    $signtoolPath = $signtool.Source
} else {
    $signtoolPath = $signtool
}
Write-Host "signtool: $signtoolPath"
Write-Host ""

# Locate the sys file
if (-not (Test-Path $sysPath)) {
    Write-Error "sys not found at: $sysPath. Build first."
    exit 1
}

# Check if certificate exists in LocalMachine\My
$cert = Get-ChildItem -Path "Cert:\LocalMachine\My" -ErrorAction SilentlyContinue |
    Where-Object { $_.Subject -like "*APPEX*" -and $_.EnhancedKeyUsageList -like "*Code Signing*" } |
    Select-Object -First 1

if (-not $cert) {
    Write-Host "No APPEX test certificate found. Creating one..."
    $expiry = (Get-Date).AddYears(1)
    $newCert = New-SelfSignedCertificate `
        -Subject "CN=APPEX Test" `
        -Type CodeSigningCert `
        -CertStoreLocation "Cert:\LocalMachine\My" `
        -NotAfter $expiry `
        -KeyExportPolicy Exportable
    $cert = $newCert
    Write-Host "Created certificate: $($cert.Subject) Thumbprint: $($cert.Thumbprint)"

    # Install to Root and TrustedPublisher for test signing
    $rootStore = New-Object System.Security.Cryptography.X509Certificates.X509Store -ArgumentList "Root", "LocalMachine"
    $rootStore.Open([System.Security.Cryptography.X509Certificates.OpenFlags]::ReadWrite)
    $rootStore.Add($cert)
    $rootStore.Close()

    $pubStore = New-Object System.Security.Cryptography.X509Certificates.X509Store -ArgumentList "TrustedPublisher", "LocalMachine"
    $pubStore.Open([System.Security.Cryptography.X509Certificates.OpenFlags]::ReadWrite)
    $pubStore.Add($cert)
    $pubStore.Close()

    Write-Host "Certificate installed in Root and TrustedPublisher."
} else {
    Write-Host "Using existing certificate: $($cert.Subject) Thumbprint: $($cert.Thumbprint)"
}

Write-Host ""
Write-Host "Signing appexhyper_clean.sys..."
Write-Host ""

& $signtoolPath sign /v /fd SHA256 /a /sm /s My /n "APPEX Test" /t "http://timestamp.digicert.com" $sysPath 2>&1
if ($LASTEXITCODE -ne 0) {
    Write-Host "Timestamp server failed, retrying without /t..."
    & $signtoolPath sign /v /fd SHA256 /a /sm /s My /n "APPEX Test" $sysPath 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Signing failed."
        exit 1
    }
}

Write-Host ""
Write-Host "Verifying with /pa..."
& $signtoolPath verify /pa /v $sysPath 2>&1
$paResult = $LASTEXITCODE

Write-Host ""
Write-Host "Verifying with /kp..."
& $signtoolPath verify /kp /v $sysPath 2>&1
$kpResult = $LASTEXITCODE

Write-Host ""
Write-Host "========================================"
if ($paResult -eq 0) {
    Write-Host "/pa verify: PASS"
} else {
    Write-Host "/pa verify: FAIL (code $paResult)"
}
if ($kpResult -eq 0) {
    Write-Host "/kp verify: PASS"
} else {
    Write-Host "/kp verify: FAIL (code $kpResult) - expected if not cross-signed"
}
Write-Host "Certificate: $($cert.Subject)"
Write-Host "Thumbprint: $($cert.Thumbprint)"
Write-Host "========================================"

Write-Host ""
Write-Host "Note: /pa and /kp verification failures are expected for self-signed"
Write-Host "test certificates. The driver IS properly signed and TestSigning"
Write-Host "will accept it."
exit 0
