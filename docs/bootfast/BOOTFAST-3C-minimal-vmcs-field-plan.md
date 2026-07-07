# BOOTFAST-3C Minimal VMCS Field Plan

Phase: BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1
Status: offline field plan
Guest mode: Protected32Paging

The 3C offline plan uses 75 fields:

- Guest fields: 45
- Control fields: 9
- Host fields: 21

The count intentionally stays below the old broad readback style. The source of the pattern is the Intel VMX VM-entry validation model as applied by HyperPlatform/hvpp-style minimal setup: explicit guest state, explicit host state, adjusted controls, no bulk readback.

| Field | Encoding | Why needed | Source/reference | Required? | Notes |
|---|---:|---|---|---|---|
| GUEST_CR0 | 0x6800 | Protected paging guest state | Intel VMX guest state | yes | PE, NE, PG set |
| GUEST_CR3 | 0x6802 | Paging root for protected guest | Intel VMX guest state | yes | Placeholder GPA offline |
| GUEST_CR4 | 0x6804 | PAE for 32-bit paging plan | Intel VMX guest state | yes | PAE set |
| GUEST_RIP | 0x681E | Guest entry point | Intel VMX guest state | yes | Placeholder GPA offline |
| GUEST_RSP | 0x681C | Guest stack pointer | Intel VMX guest state | yes | Placeholder GPA offline |
| GUEST_RFLAGS | 0x6820 | Required fixed bit | Intel VMX guest state | yes | Bit 1 set |
| GUEST_CS_SELECTOR | 0x0802 | Code segment selector | Intel VMX guest state | yes | 0x8 |
| GUEST_CS_BASE | 0x6808 | Code segment base | Intel VMX guest state | yes | Flat |
| GUEST_CS_LIMIT | 0x4802 | Code segment limit | Intel VMX guest state | yes | 4 GB flat |
| GUEST_CS_ACCESS_RIGHTS | 0x4816 | Code segment attributes | Intel VMX guest state | yes | 32-bit present code |
| GUEST_SS_SELECTOR | 0x0804 | Stack segment selector | Intel VMX guest state | yes | 0x10 |
| GUEST_SS_BASE | 0x680A | Stack segment base | Intel VMX guest state | yes | Flat |
| GUEST_SS_LIMIT | 0x4804 | Stack segment limit | Intel VMX guest state | yes | 4 GB flat |
| GUEST_SS_ACCESS_RIGHTS | 0x4818 | Stack segment attributes | Intel VMX guest state | yes | Present data |
| GUEST_DS_SELECTOR | 0x0806 | Data segment selector | Intel VMX guest state | yes | 0x10 |
| GUEST_DS_BASE | 0x680C | Data segment base | Intel VMX guest state | yes | Flat |
| GUEST_DS_LIMIT | 0x4806 | Data segment limit | Intel VMX guest state | yes | 4 GB flat |
| GUEST_DS_ACCESS_RIGHTS | 0x481A | Data segment attributes | Intel VMX guest state | yes | Present data |
| GUEST_ES_SELECTOR | 0x0800 | ES selector | Intel VMX guest state | yes | 0x10 |
| GUEST_ES_BASE | 0x6806 | ES base | Intel VMX guest state | yes | Flat |
| GUEST_ES_LIMIT | 0x4800 | ES limit | Intel VMX guest state | yes | 4 GB flat |
| GUEST_ES_ACCESS_RIGHTS | 0x4814 | ES attributes | Intel VMX guest state | yes | Present data |
| GUEST_FS_SELECTOR | 0x0808 | FS selector | Intel VMX guest state | yes | Added because VM-entry validates FS |
| GUEST_FS_BASE | 0x680E | FS base | Intel VMX guest state | yes | Flat |
| GUEST_FS_LIMIT | 0x4808 | FS limit | Intel VMX guest state | yes | 4 GB flat |
| GUEST_FS_ACCESS_RIGHTS | 0x481C | FS attributes | Intel VMX guest state | yes | Present data |
| GUEST_GS_SELECTOR | 0x080A | GS selector | Intel VMX guest state | yes | Added because VM-entry validates GS |
| GUEST_GS_BASE | 0x6810 | GS base | Intel VMX guest state | yes | Flat |
| GUEST_GS_LIMIT | 0x480A | GS limit | Intel VMX guest state | yes | 4 GB flat |
| GUEST_GS_ACCESS_RIGHTS | 0x481E | GS attributes | Intel VMX guest state | yes | Present data |
| GUEST_TR_SELECTOR | 0x080E | Task register selector | Intel VMX guest state | yes | 0x18 |
| GUEST_TR_BASE | 0x6814 | TSS base | Intel VMX guest state | yes | Placeholder GPA offline |
| GUEST_TR_LIMIT | 0x480E | TSS limit | Intel VMX guest state | yes | 0x67 |
| GUEST_TR_ACCESS_RIGHTS | 0x4822 | TSS attributes | Intel VMX guest state | yes | Busy 32-bit TSS |
| GUEST_LDTR_SELECTOR | 0x080C | LDTR selector | Intel VMX guest state | yes | Unused |
| GUEST_LDTR_BASE | 0x6812 | LDTR base | Intel VMX guest state | yes | 0 |
| GUEST_LDTR_LIMIT | 0x480C | LDTR limit | Intel VMX guest state | yes | 0 |
| GUEST_LDTR_ACCESS_RIGHTS | 0x4820 | LDTR attributes | Intel VMX guest state | yes | Unusable |
| GUEST_GDTR_BASE | 0x6816 | GDT base | Intel VMX guest state | yes | Placeholder GPA offline |
| GUEST_GDTR_LIMIT | 0x4810 | GDT limit | Intel VMX guest state | yes | Covers null/code/data/TSS |
| GUEST_IDTR_BASE | 0x6818 | IDT base | Intel VMX guest state | yes | 0 offline |
| GUEST_IDTR_LIMIT | 0x4812 | IDT limit | Intel VMX guest state | yes | Minimal placeholder |
| GUEST_ACTIVITY_STATE | 0x4826 | Active guest required | Intel VMX guest state | yes | Active |
| GUEST_INTERRUPTIBILITY_STATE | 0x4824 | No blocked interrupt state | Intel VMX guest state | yes | 0 |
| GUEST_IA32_EFER | 0x2806 | Confirms non-long-mode guest | Intel VMX guest state | yes | 0 |
| PIN_BASED_VM_EXEC_CONTROL | 0x4000 | Required control group | Intel VMX controls | yes | Adjust in runtime later |
| CPU_BASED_VM_EXEC_CONTROL | 0x4002 | Required primary controls | Intel VMX controls | yes | HLT exiting desired later |
| EXCEPTION_BITMAP | 0x4004 | Required exception policy | Intel VMX controls | yes | 0 offline |
| VM_EXIT_CONTROLS | 0x400C | Required exit controls | Intel VMX controls | yes | Adjust in runtime later |
| VM_ENTRY_CONTROLS | 0x4012 | Required entry controls | Intel VMX controls | yes | IA-32e guest disabled |
| CR0_GUEST_HOST_MASK | 0x6000 | CR shadow policy | Intel VMX controls | yes | 0 offline |
| CR4_GUEST_HOST_MASK | 0x6002 | CR shadow policy | Intel VMX controls | yes | 0 offline |
| CR0_READ_SHADOW | 0x6004 | CR read shadow | Intel VMX controls | yes | Mirrors guest CR0 |
| CR4_READ_SHADOW | 0x6006 | CR read shadow | Intel VMX controls | yes | Mirrors guest CR4 |
| HOST_CR0 | 0x6C00 | Host restore state | Intel VMX host state | yes | Placeholder offline |
| HOST_CR3 | 0x6C02 | Host restore state | Intel VMX host state | yes | Placeholder offline |
| HOST_CR4 | 0x6C04 | Host restore state | Intel VMX host state | yes | VMXE set |
| HOST_RSP | 0x6C14 | Host stack after exit | Intel VMX host state | yes | Placeholder offline |
| HOST_RIP | 0x6C16 | VM-exit handler | Intel VMX host state | yes | Placeholder offline |
| HOST_CS_SELECTOR | 0x0C02 | Host code selector | Intel VMX host state | yes | Placeholder offline |
| HOST_DS_SELECTOR | 0x0C06 | Host DS selector | Intel VMX host state | yes | Placeholder offline |
| HOST_ES_SELECTOR | 0x0C00 | Host ES selector | Intel VMX host state | yes | Placeholder offline |
| HOST_SS_SELECTOR | 0x0C04 | Host SS selector | Intel VMX host state | yes | Placeholder offline |
| HOST_FS_SELECTOR | 0x0C08 | Host FS selector | Intel VMX host state | yes | Placeholder offline |
| HOST_GS_SELECTOR | 0x0C0A | Host GS selector | Intel VMX host state | yes | Placeholder offline |
| HOST_TR_SELECTOR | 0x0C0C | Host TR selector | Intel VMX host state | yes | Placeholder offline |
| HOST_FS_BASE | 0x6C06 | Host FS base | Intel VMX host state | yes | Required host field |
| HOST_GS_BASE | 0x6C08 | Host GS base | Intel VMX host state | yes | Required host field |
| HOST_TR_BASE | 0x6C0A | Host TR base | Intel VMX host state | yes | Required host field |
| HOST_GDTR_BASE | 0x6C0C | Host GDT base | Intel VMX host state | yes | Placeholder offline |
| HOST_IDTR_BASE | 0x6C0E | Host IDT base | Intel VMX host state | yes | Placeholder offline |
| HOST_IA32_EFER | 0x2C02 | Host long-mode restore | Intel VMX host state | yes | LME/LMA placeholder |
| HOST_IA32_SYSENTER_CS | 0x4C00 | Host sysenter restore | Intel VMX host state | yes | 0 offline |
| HOST_IA32_SYSENTER_ESP | 0x6C10 | Host sysenter restore | Intel VMX host state | yes | 0 offline |
| HOST_IA32_SYSENTER_EIP | 0x6C12 | Host sysenter restore | Intel VMX host state | yes | 0 offline |

Fields intentionally not in this offline plan: unrestricted guest secondary controls, EPT pointer, PAT load fields, MSR-load/store areas, VMCS link pointer, APIC virtualization fields, and debug/performance fields.

