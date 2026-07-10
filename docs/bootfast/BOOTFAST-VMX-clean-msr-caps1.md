# BOOTFAST-VMX-CLEAN-MSR-CAPS1 — VMX MSR Capability Read

## Summary

Read VMX control MSRs (legacy and true) to build a trusted basis for VMCS planning. No VMXON. No VMCS. No VMLAUNCH.

## Deliverables

- IOCTL 0x90D (GET_VMX_MSR_CAPS) — read-only MSR caps
- APPEXHYPER_VMX_CONTROL_MSR_PAIR struct
- APPEXHYPER_VMX_MSR_CAPS_RESULT struct
- Helper functions: AppexHyperDecodeControlMsrPair, AppexHyperAdjustVmxControls, AppexHyperReadControlMsr
- Planned minimum controls (validated against allowed0/allowed1)
- ABI v4

## MSRs Read

| MSR | Address | Description |
|-----|---------|-------------|
| IA32_VMX_PINBASED_CTLS | 0x481 | Legacy pin-based controls |
| IA32_VMX_PROCBASED_CTLS | 0x482 | Legacy primary proc-based controls |
| IA32_VMX_EXIT_CTLS | 0x483 | Legacy exit controls |
| IA32_VMX_ENTRY_CTLS | 0x484 | Legacy entry controls |
| IA32_VMX_TRUE_PINBASED_CTLS | 0x48D | True pin-based controls |
| IA32_VMX_TRUE_PROCBASED_CTLS | 0x48E | True primary proc-based controls |
| IA32_VMX_TRUE_EXIT_CTLS | 0x48F | True exit controls |
| IA32_VMX_TRUE_ENTRY_CTLS | 0x490 | True entry controls |
| IA32_VMX_PROCBASED_CTLS2 | 0x48B | Secondary proc-based controls |
| IA32_VMX_EPT_VPID_CAP | 0x48C | EPT/VPID capability |
| IA32_VMX_CR0_FIXED0 | 0x486 | CR0 fixed0 |
| IA32_VMX_CR0_FIXED1 | 0x487 | CR0 fixed1 |
| IA32_VMX_CR4_FIXED0 | 0x488 | CR4 fixed0 |
| IA32_VMX_CR4_FIXED1 | 0x489 | CR4 fixed1 |

## Results

| Metric | Value |
|--------|-------|
| True controls supported | YES |
| TruePinBased raw | 0xff00000016 |
| TruePrimaryProcessor raw | 0xfffbfffe04006172 |
| TrueExitControls raw | 0xf77fffff00036dfb |
| TrueEntryControls raw | 0x76ffff000011fb |
| Secondary controls available | YES |
| EPT/VPID cap readable | YES |
| All CR fixed MSRs readable | YES |
| PlannedControlsValid | YES |
| PlannedPinBased | 0x00000016 |
| PlannedPrimaryProcessor | 0x04006172 |
| PlannedSecondaryProcessor | 0x00000000 |
| PlannedExitControls | 0x00036FFB |
| PlannedEntryControls | 0x000011FB |
| 0x90C called | NO |
| VMXON executed | NO |
| VMCS allocated | NO |
| VMLAUNCH executed | NO |

## Safety Guarantees

- 0x90D handler is read-only MSR access only
- No VMXON/VMXOFF in this handler
- No VMCS operations (VMPTRLD, VMCLEAR, VMREAD, VMWRITE)
- No VMLAUNCH/VMRESUME
- RuntimeAllowed=0, FinalHardBlock=1
- 0x90B and 0x90C not called in this phase

## Verifications

| Test | Result |
|------|--------|
| Build (17408 bytes, 0 legacy refs) | PASS |
| Sign (/pa OK) | PASS |
| Deploy (MATCH=1) | PASS |
| Verify (VERIFIED=1) | PASS |
| Offline test (49/49) | PASS |
| Runtime test (43/43) | PASS |
| No BSOD | PASS |
| No new minidumps | PASS |
