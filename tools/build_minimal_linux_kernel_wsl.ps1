# build_minimal_linux_kernel_wsl.ps1
# Attempts to build a minimal Linux kernel via WSL for APPEXHyper
# Requires: WSL with Ubuntu installed and first-launch completed

Write-Host "=== Build Minimal Linux Kernel for APPEXHyper ===" -ForegroundColor Cyan

# Check WSL
$wslStatus = wsl --status 2>&1
if ($LASTEXITCODE -ne 0 -or $wslStatus -match "instalar|install|help") {
    Write-Host "WSL not properly configured." -ForegroundColor Yellow
    Write-Host "Run: wsl --install -d Ubuntu" -ForegroundColor Yellow
    Write-Host "Then reboot, launch Ubuntu, create user, then run this script again." -ForegroundColor Yellow
    exit 1
}

# Check if WSL distribution exists
$wslList = wsl -l -q 2>&1
if ($LASTEXITCODE -ne 0 -or -not $wslList) {
    Write-Host "No WSL distribution found." -ForegroundColor Yellow
    Write-Host "Install Ubuntu via Windows Store or: wsl --install -d Ubuntu" -ForegroundColor Yellow
    Write-Host "Then reboot and complete first-launch setup." -ForegroundColor Yellow
    exit 1
}

Write-Host "WSL distribution found: $wslList" -ForegroundColor Green

# Install dependencies inside WSL
Write-Host "Installing build dependencies..." -ForegroundColor Cyan
wsl bash -c "
sudo apt-get update -qq && \
sudo apt-get install -y -qq build-essential flex bison libssl-dev libelf-dev bc kmod cpio 2>&1 | tail -5
"
if ($LASTEXITCODE -ne 0) {
    Write-Host "Failed to install dependencies. Check WSL internet access." -ForegroundColor Red
    exit 1
}

# Download Linux kernel source
$kernelVer = "6.6"
$kernelUrl = "https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-${kernelVer}.tar.xz"
Write-Host "Downloading Linux ${kernelVer} source..." -ForegroundColor Cyan
wsl bash -c "
cd ~ && \
wget -q $kernelUrl && \
tar -xf linux-${kernelVer}.tar.xz && \
cd linux-${kernelVer}
" 2>&1 | Out-Null

if ($LASTEXITCODE -ne 0) {
    Write-Host "Failed to download kernel source. Check internet." -ForegroundColor Red
    exit 1
}

# Configure minimal kernel
Write-Host "Configuring minimal kernel (tinyconfig + serial)..." -ForegroundColor Cyan
wsl bash -c "
cd ~/linux-${kernelVer} && \
make tinyconfig && \
cat >> .config << 'EOF'
# Minimal x86_64 config for APPEXHyper
CONFIG_64BIT=y
CONFIG_X86_64=y
CONFIG_PRINTK=y
CONFIG_EARLY_PRINTK=y
CONFIG_SERIAL_8250=y
CONFIG_SERIAL_8250_CONSOLE=y
CONFIG_TTY=y
CONFIG_BLK_DEV_INITRD=y
CONFIG_DEVTMPFS=y
CONFIG_PROC_FS=y
CONFIG_TMPFS=y
CONFIG_BINFMT_ELF=y
CONFIG_RELOCATABLE=n
CONFIG_RANDOMIZE_BASE=n
CONFIG_PHYSICAL_START=0x1000000
CONFIG_PHYSICAL_ALIGN=0x100000
CONFIG_CMDLINE_BOOL=y
CONFIG_CMDLINE=\"console=ttyS0,115200 earlyprintk=serial,ttyS0,115200 panic=-1 ignore_loglevel\"
EOF
make olddefconfig 2>&1 | tail -3
"

# Build kernel
Write-Host "Building kernel (this may take a while)..." -ForegroundColor Cyan
wsl bash -c "cd ~/linux-${kernelVer} && make -j$(nproc) bzImage 2>&1 | tail -5"

if ($LASTEXITCODE -ne 0) {
    Write-Host "Kernel build FAILED." -ForegroundColor Red
    exit 1
}

# Copy kernel to Windows
Write-Host "Copying bzImage to C:\APPEXTest\bzImage-candidate-real..." -ForegroundColor Cyan
wsl bash -c "cp ~/linux-${kernelVer}/arch/x86/boot/bzImage /mnt/c/APPEXTest/bzImage-candidate-real"

if (Test-Path "C:\APPEXTest\bzImage-candidate-real") {
    $size = (Get-Item "C:\APPEXTest\bzImage-candidate-real").Length
    Write-Host "SUCCESS: Kernel built and copied!" -ForegroundColor Green
    Write-Host "File: C:\APPEXTest\bzImage-candidate-real" -ForegroundColor Green
    Write-Host "Size: $size bytes ($([math]::Round($size/1MB, 1)) MiB)" -ForegroundColor Green
    Write-Host ""
    Write-Host "Next steps:" -ForegroundColor Yellow
    Write-Host "  cd C:\Users\Rian\Desktop\appex player\tests\native-backend"
    Write-Host "  test_51e_boot_loader_audit.exe C:\APPEXTest\bzImage-candidate-real"
    Write-Host "  test_51f_kernel_candidate.exe"
    Write-Host "  test_50e_baseline.exe"
} else {
    Write-Host "FAILED to copy kernel to Windows." -ForegroundColor Red
    exit 1
}
