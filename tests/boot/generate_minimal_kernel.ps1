# APPEXPlayer - Generate Minimal Flat Binary Kernel
# Creates a raw x86 flat binary that boots in 32-bit protected mode,
# writes "APPEX BOOT OK\n" to serial port, and halts.
#
# No compiler needed - this script creates the binary directly.
#
# Output: tests/boot/minimal_kernel.bin (flat binary loaded at 0x100000)
#
# The kernel:
#   1. Sets up segment registers
#   2. Writes message to COM1 (0x3F8)
#   3. Halts

$OutputDir = Join-Path $PSScriptRoot "..\..\tests\boot"
if (-not (Test-Path $OutputDir)) {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

$OutputFile = Join-Path $OutputDir "minimal_kernel.bin"

# Message to output
$message = "APPEX BOOT OK - Kernel executou em modo protegido 32-bit`r`n"
$messageBytes = [System.Text.Encoding]::ASCII.GetBytes($message)

# 32-bit x86 code (runs at 0x100000, entered in protected mode CS=0x08, DS=0x10)
# This is raw machine code, assembled for the entry point at 0x100000
#
# The VCPU will enter protected mode with:
#   CS = 0x08 (code segment, base=0, limit=4GB, 32-bit)
#   DS = 0x10 (data segment, base=0, limit=4GB)
#   RIP = 0x100000
#   CR0.PE = 1 (protected mode enabled)
#
# Note: We enter directly at 0x100000 (skipping setup sectors).
# The official bzImage protocol isn't followed here - this is a flat binary.
#
# Limitations:
#   - No GDT set up by this code (relies on host-set GDT at 0x800)
#   - No paging
#   - Just serial output + HLT

$code = New-Object System.Collections.ArrayList

# === Step 1: Set up data segments ===
$code.AddRange(@(   # mov ax, 0x10 (data segment selector)
    0x66, 0xB8, 0x10, 0x00, 0x00, 0x00
))
$code.AddRange(@(   # mov ds, ax
    0x66, 0x8E, 0xD8
))
$code.AddRange(@(   # mov es, ax
    0x66, 0x8E, 0xC0
))
$code.AddRange(@(   # mov ss, ax
    0x66, 0x8E, 0xD0
))

# === Step 2: Set up stack (at 0x7C00, growing down) ===
$code.AddRange(@(   # mov esp, 0x7C00
    0x66, 0xBC, 0x00, 0x7C, 0x00, 0x00
))

# === Step 3: Set up serial port (COM1 at 0x3F8) ===
$code.AddRange(@(   # mov dx, 0x3F8 (COM1 base)
    0x66, 0xBA, 0xF8, 0x03, 0x00, 0x00
))
$code.AddRange(@(   # add dx, 1 (0x3F9 - interrupt enable register)
    0x66, 0x83, 0xC2, 0x01
))
$code.AddRange(@(   # mov al, 0 (disable all interrupts)
    0xB0, 0x00
))
$code.AddRange(@(   # out dx, al
    0xEE
))
$code.AddRange(@(   # sub dx, 1 (back to 0x3F8)
    0x66, 0x83, 0xEA, 0x01
))

# Step 3b: Set baud rate (115200)
$code.AddRange(@(   # add dx, 3 (0x3FB - line control register)
    0x66, 0x83, 0xC2, 0x03
))
$code.AddRange(@(   # mov al, 0x80 (set DLAB = 1)
    0xB0, 0x80
))
$code.AddRange(@(   # out dx, al
    0xEE
))
$code.AddRange(@(   # sub dx, 3 (back to 0x3F8 - divisor latch LSB)
    0x66, 0x83, 0xEA, 0x03
))
$code.AddRange(@(   # mov al, 1 (divisor = 1 => 115200 baud)
    0xB0, 0x01
))
$code.AddRange(@(   # out dx, al
    0xEE
))
$code.AddRange(@(   # add dx, 1 (0x3F9 - divisor latch MSB)
    0x66, 0x83, 0xC2, 0x01
))
$code.AddRange(@(   # mov al, 0
    0xB0, 0x00
))
$code.AddRange(@(   # out dx, al
    0xEE
))
$code.AddRange(@(   # add dx, 2 (0x3FB - line control register, DLAB=0)
    0x66, 0x83, 0xC2, 0x02
))
$code.AddRange(@(   # mov al, 3 (8N1)
    0xB0, 0x03
))
$code.AddRange(@(   # out dx, al
    0xEE
))
$code.AddRange(@(   # sub dx, 2 (back to 0x3F8 - data register)
    0x66, 0x83, 0xEA, 0x02
))

# === Step 4: Write message to serial port ===
# We'll embed the message right after the code and reference it
$messageAddr = 0x100000 + $code.Count + 40  # Approximate address after code
# Actually, let's use a simpler approach: inline each character

foreach ($b in $messageBytes) {
    if ($b -eq 0x0A) { continue }  # Skip newlines for now, handle \r\n as one pair
    if ($b -eq 0x0D) {
        # CR + LF: use 0x0D, 0x0A
        # Write 0x0D (CR)
        $code.AddRange(@(
            0xB0, 0x0D       # mov al, 0x0D
        ))
        # Wait for transmitter holding register empty
        $code.AddRange(@(
            0x66, 0xBA, 0xFD, 0x03, 0x00, 0x00   # mov dx, 0x3FD (line status reg)
        ))
        $code.AddRange(@(
            0xEC,                                    # in al, dx (read line status)
            0xA8, 0x20,                              # test al, 0x20 (THR empty?)
            0x74, 0xFB,                              # jz -5 (loop if not empty)
            0x66, 0xBA, 0xF8, 0x03, 0x00, 0x00       # mov dx, 0x3F8 (data reg)
        ))
        $code.AddRange(@(
            0xB0, 0x0D       # mov al, 0x0D (CR)
        ))
        $code.AddRange(@(
            0xEE              # out dx, al
        ))
        # Write 0x0A (LF)
        $code.AddRange(@(
            0x66, 0xBA, 0xFD, 0x03, 0x00, 0x00   # mov dx, 0x3FD
        ))
        $code.AddRange(@(
            0xEC, 0xA8, 0x20, 0x74, 0xFB          # wait for THR empty
        ))
        $code.AddRange(@(
            0x66, 0xBA, 0xF8, 0x03, 0x00, 0x00   # mov dx, 0x3F8
        ))
        $code.AddRange(@(
            0xB0, 0x0A       # mov al, 0x0A (LF)
        ))
        $code.AddRange(@(
            0xEE              # out dx, al
        ))
    } else {
        # Write regular character
        # Wait for transmitter holding register empty
        $code.AddRange(@(
            0x66, 0xBA, 0xFD, 0x03, 0x00, 0x00   # mov dx, 0x3FD
        ))
        $code.AddRange(@(
            0xEC, 0xA8, 0x20, 0x74, 0xFB          # wait for THR empty
        ))
        $code.AddRange(@(
            0x66, 0xBA, 0xF8, 0x03, 0x00, 0x00   # mov dx, 0x3F8
        ))
        $code.AddRange(@(0xB0, $b))  # mov al, char
        $code.AddRange(@(0xEE))       # out dx, al
    }
}

# === Step 5: Halt ===
$code.AddRange(@(0xF4))       # hlt
$code.AddRange(@(0xEB, 0xFD)) # jmp -3 (back to HLT)

# Write binary
[System.IO.File]::WriteAllBytes($OutputFile, $code.ToArray())

$size = $code.Count
Write-Host "========================================" -ForegroundColor Cyan
Write-Host " Minimal Kernel Generated" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  Output: $OutputFile"
Write-Host "  Size:   $size bytes"
Write-Host "  Entry:  0x100000"
Write-Host "  Serial: COM1 (0x3F8) at 115200 baud"
Write-Host "  Message: $($message.Trim())"
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "To use:"
Write-Host "  1. Compile WHPX loader"
Write-Host "  2. Load kernel at GPA 0x100000"
Write-Host "  3. Set VCPU registers for 32-bit protected mode"
Write-Host "  4. Run VCPU"
Write-Host "  5. Observe serial output"
