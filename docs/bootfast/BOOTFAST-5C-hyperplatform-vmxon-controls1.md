# BOOTFAST-5C: HyperPlatform VMXON Controls 1 — Capability MSR Collection

## Objective
Collect all VMX capability MSRs and compute control candidates via allowed-0/allowed-1 mask formula. No VMCS, no VMLAUNCH.

## IOCTL
- **Code:** `0x902` — `IOCTL_APPEX_5C_VMXON_CONTROLS`

## Runtime Results

### Blocked-First
All prohibited ops = 0, FinalHardBlock = 1. **PASS** ✅

### Enabled-Once
```
ENABLED_ONCE: vmxon=1/1 vmxoff=1/1
  vml=0 vmr=0 vmptr=0 vmclr=0 vmrd=0 vmwr=0 vmcsa=0 vmcs=0
  cpuid=1 vmxBit=1 hypBit=0
  fcR=1 fcL=1 fcVmx=1
  vbR=1 rev=0013 memT=6 memV=1
  pinR=1 procR=1 exitR=1 entryR=1 miscR=1
  cr0R=1 cr4R=1 vmcsER=1 proc2R=1 eptR=1
  tPin=1 tProc=1 tExit=1 tEntry=1 vmfR=1
  tAvail=1 eptS=0 vpidS=0 ugS=0
  pinC=00000016 procC=04006172 proc2C=00000001
  exitC=00036dfb entryC=000011fb
  mask=1 candV=1 cln=1/1 fin=0/1 err=0/0
```
**PASS** ✅

## Capability MSRs Collected

| MSR | Index | Read |
|---|---|---|
| IA32_VMX_PINBASED_CTLS | 0x481 | ✅ |
| IA32_VMX_PROCBASED_CTLS | 0x482 | ✅ |
| IA32_VMX_EXIT_CTLS | 0x483 | ✅ |
| IA32_VMX_ENTRY_CTLS | 0x484 | ✅ |
| IA32_VMX_MISC | 0x485 | ✅ |
| IA32_VMX_CR0_FIXED0 | 0x486 | ✅ |
| IA32_VMX_CR0_FIXED1 | 0x487 | ✅ |
| IA32_VMX_CR4_FIXED0 | 0x488 | ✅ |
| IA32_VMX_CR4_FIXED1 | 0x489 | ✅ |
| IA32_VMX_VMCS_ENUM | 0x48A | ✅ |
| IA32_VMX_PROCBASED_CTLS2 | 0x48B | ✅ |
| IA32_VMX_EPT_VPID_CAP | 0x48C | ✅ |
| IA32_VMX_TRUE_PINBASED_CTLS | 0x48D | ✅ |
| IA32_VMX_TRUE_PROCBASED_CTLS | 0x48E | ✅ |
| IA32_VMX_TRUE_EXIT_CTLS | 0x48F | ✅ |
| IA32_VMX_TRUE_ENTRY_CTLS | 0x490 | ✅ |
| IA32_VMX_VMFUNC | 0x491 | ✅ |

## Computed Control Candidates

| Control | Value | Valid |
|---|---|---|
| Pin-based | 0x00000016 | ✅ |
| Primary proc-based | 0x04006172 | ✅ |
| Secondary proc-based | 0x00000001 | ✅ |
| VM-exit controls | 0x00036DFB | ✅ |
| VM-entry controls | 0x000011FB | ✅ |

## Key Observations
- **True controls available:** Yes (IA32_VMX_BASIC bit 55 = 1)
- **EPT supported:** No (bit 1 of secondary controls = 0 on this CPU/VM)
- **VPID supported:** No
- **Unrestricted guest:** No

## Safety Verifications
| Operation | Expected | Actual |
|---|---|---|
| VMLAUNCH | 0 | ✅ 0 |
| VMRESUME | 0 | ✅ 0 |
| VMPTRLD | 0 | ✅ 0 |
| VMCLEAR | 0 | ✅ 0 |
| VMREAD | 0 | ✅ 0 |
| VMWRITE | 0 | ✅ 0 |
| VMCS allocated | 0 | ✅ 0 |
| VMCS configured | 0 | ✅ 0 |

## Next Phase
See `BOOTFAST-5D-vmcs-region-allocation-plan.md`
