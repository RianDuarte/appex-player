# BOOTFAST-5A: First Controlled VMXON/VMXOFF Runtime

## Objective
Execute the first controlled VMXON/VMXOFF via the new APPEX/HyperPlatform adapter route — blocked-first, then enabled-once.

## Implementation

### Files Created
| File | Role |
|---|---|
| `driver/appexhyper/inc/appex_5a_vmxonoff.h` | IOCTL structs and code |
| `driver/appexhyper/appex_5a_vmxonoff.c` | Runtime gate + VMXON/VMXOFF implementation |

### Files Modified
| File | Change |
|---|---|
| `driver/appexhyper/driver.c` | Added IOCTL dispatch case, includes, extern declarations |
| `driver/appexhyper/build_driver.bat` | Added `appex_5a_vmxonoff.c` compilation |

### IOCTL
- **Code:** `IOCTL_APPEX_5A_VMXONOFF` (CTL_CODE 0x900)
- **Input:** `APPEX_5A_VMXONOFF_INPUT` with `RuntimeEnableOnce` field
- **Output:** `APPEX_5A_VMXONOFF_RESULT` with full result matrix

### Runtime Gate
- `RuntimeEnabled` default = 0 (blocked)
- `FinalHardBlock` default = 1 (hardblock engaged)
- Input `RuntimeEnableOnce=1` clears HardBlock for one-shot
- After execution, both gates reset to blocked/hardblock

## Runtime Results

### Blocked-First
```
BLOCKED_FIRST: req=0 enabled=0 blocked=1
  vmxon=0/0 vmxoff=0/0
  vmlaunch=0 vmresume=0 vmread=0 vmcs=0
  cleanup=0/0 final=0/1 err=0/0
```
**PASS** ✅ — Safe gate works. No VMXON executed.

### Enabled-Once
```
ENABLED_ONCE: req=0 enabled=0 blocked=0
  vmxon=1/1 vmxoff=1/1
  vmlaunch=0 vmresume=0 vmread=0 vmcs=0
  cleanup=1/1 final=0/1 err=0/0
```
**PASS** ✅ — VMXON and VMXOFF executed exactly once. No VMLAUNCH, no VMRESUME, no VMREAD, no VMCS.

## Cleanup
- Service stopped and deleted
- Driver removed from C:\APPEXTest
- No new minidumps or MEMORY.DMP

## Safety Verifications
| Check | Result |
|---|---|
| No VMLAUNCH | ✅ 0 |
| No VMRESUME | ✅ 0 |
| No VMREAD | ✅ 0 |
| No VMCS setup | ✅ 0 |
| No freeze/BSOD | ✅ 0 |
| No new minidumps | ✅ pre-existing only |
| Service deleted | ✅ |
| Driver removed | ✅ |
| Runtime gate reset to blocked | ✅ FinalHardBlock=1 |

## Prerequisites Used
- Test signing: `bcdedit /set testsigning on` ✅
- Hyper-V: Disabled ✅
- VBS: Off (VBS=0) ✅
- HVCI: Audit mode ✅
- Secure Boot: Off ✅

## Next Phase
See `BOOTFAST-5B-vmxon-state-validation-plan.md`
