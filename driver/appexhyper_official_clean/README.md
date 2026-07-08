# APPEXHyper Official Clean

BOOTFAST-CORE-CLEAN-INTEGRATION1

## Purpose

Promote the clean core (from `appexhyper_clean`) to the official APPEXHyper driver name.
The legacy driver at `driver/appexhyper/` is frozen and untouched.

## Files

| File | Purpose |
|------|---------|
| `appexhyper_official_clean.c` | Kernel driver source |
| `appexhyper_official_clean.h` | IOCTL definitions |
| `build_appexhyper_official_clean.bat` | Build script (outputs appexhyper.sys) |
| `sign_appexhyper_official_clean.ps1` | Signing script |
| `deploy_appexhyper_official_clean.ps1` | Deploy to C:\APPEXTest\appexhyper.sys |
| `verify_appexhyper_official_clean.ps1` | Verify deployed driver |
| `run_appexhyper_official_clean.ps1` | Runtime probe (create/start/IOCTL/stop/delete) |

## Key Details

- sys: `appexhyper.sys`
- Service: `APPEXHyper`
- Device: `\Device\APPEXHyper`
- Symlink: `\DosDevices\APPEXHyper`
- IOCTLs: only 0x900 (BUILD_IDENTITY) and 0x901 (PING)
- RuntimeAllowed = 0, FinalHardBlock = 1
