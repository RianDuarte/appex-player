# BOOTFAST-5D: Old APPEX vs HyperPlatform VMCS Matrix

## Field-by-Field Comparison

| VMCS Field | Encoding | Old APPEX 3C Value | HyperPlatform Approach | Notes |
|---|---|---|---|---|
| GUEST_CR0 | 0x6800 | PE+NE+PG (0x80000021) | Host CR0 & fixed bits | Must apply fixed0/fixed1 |
| GUEST_CR3 | 0x6802 | Placeholder GPA | EPT identity PA | Need valid PA even with EPT |
| GUEST_CR4 | 0x6804 | PAE set | Host CR4 & fixed bits | Apply fixed0/fixed1 |
| GUEST_RIP | 0x681E | Placeholder GPA | GuestStart address | Must be valid code address |
| GUEST_RSP | 0x681C | Placeholder GPA | Allocated stack | Must be valid memory |
| GUEST_RFLAGS | 0x6820 | Bit 1 set | 2 (reserved bit 1) | Always bit 1 = 1 |
| GUEST_CS_BASE | 0x6808 | Flat 0 | Flat 0 | Same |
| GUEST_CS_LIMIT | 0x4802 | 0xFFFFFFFF | 0xFFFFFFFF | Same |
| GUEST_CS_AR_BYTES | 0x4816 | 0xC09B | Read from host GDT | Must match selector |
| GUEST_SS_BASE | 0x680A | Flat 0 | Flat 0 | Same |
| GUEST_SS_LIMIT | 0x4804 | 0xFFFFFFFF | 0xFFFFFFFF | Same |
| GUEST_SS_AR_BYTES | 0x4818 | 0xC093 | Read from host GDT | Must match selector |
| GUEST_DS/ES/FS/GS | — | Similar to SS | Read from host GDT | Follow HyperPlatform pattern |
| GUEST_TR | — | 0x18 selector, busy 32-bit TSS | Read from host GDT | Must match host TR exactly |
| GUEST_LDTR | — | Unusable | Unusable | Same |
| GUEST_GDTR_BASE | 0x6816 | Placeholder GPA | Host GDTR base | Must match host |
| GUEST_GDTR_LIMIT | 0x4810 | 31 | Host GDTR limit | Must match host |
| GUEST_IDTR_BASE | 0x6818 | 0 | Host IDTR base | Must match host |
| GUEST_IDTR_LIMIT | 0x4812 | 0 | Host IDTR limit | Must match host |
| GUEST_ACTIVITY_STATE | 0x4826 | Active (0) | Active (0) | Same |
| GUEST_INTERRUPTIBILITY | 0x4824 | 0 (none blocked) | 0 | Same |
| GUEST_IA32_EFER | 0x2806 | 0 | Host EFER or 0 | With EPT+UG, can be 0 or match host |
| HOST_CR0 | 0x6C00 | Placeholder | Current CR0 | Must read at runtime |
| HOST_CR3 | 0x6C02 | Placeholder | Current CR3 | Must read at runtime |
| HOST_CR4 | 0x6C04 | VMXE set | Current CR4 | Must read at runtime |
| HOST_RSP | 0x6C10 | Placeholder | Dedicated host stack | Must be valid stack |
| HOST_RIP | 0x6C12 | Placeholder | VM-exit handler address | Must be valid code address |
| HOST_CS_BASE | — | Placeholder | Read from MSR | Must match host |
| HOST_TR_BASE | — | Placeholder | Read from GDT | Must match host |
| HOST_GDTR/IDTR | — | Placeholder | Read from CPU | Must match host |
| HOST_FS_BASE | 0x6C06 | 0 | Read from MSR | Required field |
| HOST_GS_BASE | 0x6C08 | 0 | Read from MSR | Required field |
| SECONDARY_CONTROLS | 0x401E | Not in 3C plan | Enable EPT+UG+VPID | **Must add to new plan** |
| EPT_POINTER | 0x201A | Not in 3C plan | EPT PML4 PA | Required if EPT enabled |
| PIN_CONTROLS | 0x4000 | 0 | NMI+preemption timer | Adjust based on capability |
| PRIMARY_CONTROLS | 0x4002 | HLT exiting | HLT+IO+MSR+secondary | Must activate secondary |
| VM_EXIT_CONTROLS | 0x400C | 0 | Save EFER, ack IRQ | Adjust based on capability |
| VM_ENTRY_CONTROLS | 0x4012 | 0 | Load EFER, IA-32e | Adjust for x64 guest |

## Key Deviations

1. **Secondary controls + EPT**: HyperPlatform enables secondary controls with EPT+UG+VPID. Old APPEX 3C did NOT use EPT or unrestricted guest. This is likely the **root cause of error 7** (CR0.PG=1 without EPT identity requires valid guest page tables).

2. **Host field accuracy**: HyperPlatform reads host state from actual CPU (GDT, TR, GDTR, IDTR, MSRs). Old APPEX used placeholders that may not match actual host state.

3. **Control mask formula**: HyperPlatform applies `(desired & allowed1) | allowed0` which correctly respects hardware capabilities. Old APPEX had custom `AppexRefAdjust*` wrappers that may have produced invalid combinations.

4. **CR fixed bits**: HyperPlatform validates CR0/CR4 against IA32_VMX_CR0_FIXED0/FIXED1 MSRs. Old APPEX may not have done this correctly.

## Recommendation

Adopt HyperPlatform's approach for ALL critical VMCS fields:
1. Read host state from CPU at runtime (not placeholders)
2. Apply allowed-0/allowed-1 mask formula on all controls
3. Enable EPT + unrestricted guest (avoids CR0.PG/paging requirements)
4. Use VPID for TLB management
5. Read capability MSRs for each control group
