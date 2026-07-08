# BOOTFAST-5B: HyperPlatform VMXON State Validation 1

## Objective
Validate system state during the VMXON window without VMCS, VMLAUNCH, VMRESUME, VMREAD, or any prohibited operations.

## Implementation

### Files Created
| File | Role |
|---|---|
| `driver/appexhyper/inc/appex_5b_vmxon_state.h` | IOCTL structs (0x901) |
| `driver/appexhyper/appex_5b_vmxon_state.c` | VMXON state validation + CPUID/MSR checks |
| `tests/native-backend/test_appex_5b_vmxon_state_runtime.cpp` | Test harness |

### Files Modified
| File | Change |
|---|---|
| `driver/appexhyper/driver.c` | Added IOCTL dispatch case `0x901`, include, extern |
| `driver/appexhyper/build_driver.bat` | Added `appex_5b_vmxon_state.c` |

## Runtime Results

### Blocked-First
```
BLOCKED_FIRST: vmxon=0/0 vmxoff=0/0
  vml=0 vmr=0 vmptr=0 vmclr=0 vmrd=0
  vmcsa=0 vmcs=0
  cpuidB=0 cpuidA=0
  fcR=0
  cln=0/0 fin=0/1 err=0/0
```
**PASS** ✅ — Gate works. No operations executed.

### Enabled-Once
```
ENABLED_ONCE: cyc=0/1/1 vmxon=1/1 vmxoff=1/1
  vml=0 vmr=0 vmptr=0 vmclr=0 vmrd=0
  vmcsa=0 vmcs=0
  cpuidB=1 cpuidA=1 vmxBit=1 hypBit=0
  fcR=1 fcL=1 fcVmx=1
  vbR=1 vbRev=00000013 vbMem=6 vbMemV=1
  cln=1/1 fin=0/1 err=0/0
```
**PASS** ✅ — All validations collected.

## Validations Collected

| Validation | Expected | Actual | Status |
|---|---|---|---|
| CPUID.1:ECX VMX bit (before) | Present | 1 | ✅ |
| CPUID.1:ECX HypervisorPresent bit (during VMXON) | 0 (not set in VMX root) | 0 | ✅ |
| IA32_FEATURE_CONTROL locked | 1 | 1 | ✅ |
| IA32_FEATURE_CONTROL VMX outside SMX | 1 | 1 | ✅ |
| IA32_VMX_BASIC revision ID | nonzero | 0x13 | ✅ |
| IA32_VMX_BASIC memory type | 6 (WB) | 6 | ✅ |

## Safety Verifications

| Operation | Expected | Actual |
|---|---|---|
| VMLAUNCH | 0 | ✅ 0 |
| VMRESUME | 0 | ✅ 0 |
| VMPTRLD | 0 | ✅ 0 |
| VMCLEAR | 0 | ✅ 0 |
| VMREAD | 0 | ✅ 0 |
| VMCS allocated | 0 | ✅ 0 |
| VMCS configured | 0 | ✅ 0 |

## Cleanup
- Service stopped and deleted ✅
- Driver removed from C:\APPEXTest ✅
- FinalAllow=0, FinalHardBlock=1 ✅
- No new minidumps ✅
- No MEMORY.DMP ✅

## Next Phase
See `BOOTFAST-5C-vmxon-control-validation-plan.md`
