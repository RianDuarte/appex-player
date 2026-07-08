# APPEXHyperClean

Isolated Clean Core Driver Scaffold for APPEXHyper.

Phase: BOOTFAST-CORE-CLEAN-SCAFFOLD1

## Purpose

This directory contains a clean rebuild of the APPEXHyper main driver core,
based on the validated pattern from APPEXCoreProbe (BOOTFAST-CORE-MICRODRIVER-PROBE1).

The legacy APPEXHyper driver (`driver/appexhyper/`) is frozen and untouched.

## Files

| File | Purpose |
|------|---------|
| `appexhyper_clean.c` | Kernel driver source (DriverEntry, Unload, CreateClose, DeviceControl) |
| `appexhyper_clean.h` | IOCTL definitions and result structures |
| `build_appexhyper_clean_driver.bat` | Build script (independent of legacy driver) |
| `sign_appexhyper_clean_driver.ps1` | Signing script |
| `deploy_appexhyper_clean_driver.ps1` | Deploy to C:\APPEXHyperCleanTest (offline only) |
| `verify_appexhyper_clean_driver.ps1` | Verify deployed driver (offline only) |

## Rules

- NO runtime.
- NO VMX.
- NO HyperPlatform.
- NO legacy driver.c includes.
- NO legacy appex_ioctl_dispatch.c includes.
- IOCTLs: only 0x900 (BUILD_IDENTITY) and 0x901 (PING).
- RuntimeAllowed = 0, FinalHardBlock = 1.

## Status

BUILD-SCAFFOLD ONLY. Driver is NOT loaded at runtime.
