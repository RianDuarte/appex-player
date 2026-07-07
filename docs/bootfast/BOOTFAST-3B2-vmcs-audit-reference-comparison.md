# BOOTFAST-3B2 VMCS Audit — Reference Comparison

## Guest State Fields: APPEX 3B2 vs SimpleVisor/hvpp

| Field | APPEX 3B2 Value | Reference Pattern | Risk |
|-------|-----------------|-------------------|------|
| GUEST_CR0 | Adjusted (PE=1, PG=1) | Same | LOW |
| GUEST_CR3 | PML4 GPA | Must point to GPA | LOW |
| GUEST_CR4 | Adjusted (PAE=1, VMXE=forced) | Must have PAE with PG=1 | LOW |
| GUEST_CS_SEL | 0x8 | Index 1, RPL 0 | LOW |
| GUEST_CS_BASE | 0 | Flat 0 | LOW |
| GUEST_CS_LIMIT | 0xFFFFFFFF | 4GB flat | LOW |
| GUEST_CS_ACCESS | 0xC09B | Code, present, DPL=0, 32-bit, G=1 | LOW |
| GUEST_SS_SEL | 0x10 | Index 2, RPL 0 | LOW |
| GUEST_SS_BASE | 0 | Flat 0 | LOW |
| GUEST_SS_LIMIT | 0xFFFFFFFF | 4GB flat | LOW |
| GUEST_SS_ACCESS | 0xC093 | Data, present, DPL=0, 32-bit, G=1 | LOW |
| GUEST_DS/ES | Same as SS | Same as SS | LOW |
| GUEST_FS/GS | Null/unusable | Usually null | LOW |
| GUEST_TR_SEL | 0x18 | Index 3, TSS | LOW |
| GUEST_TR_BASE | tssGpa | GPA of TSS | FIXED |
| GUEST_TR_LIMIT | 0x67 | 104 bytes | LOW |
| GUEST_TR_ACCESS | 0x89 | Available 32-bit TSS | MED - try 0x8B? |
| GUEST_LDTR | Unusable | Unusable | LOW |
| GUEST_GDTR_BASE | gdtGpa | GPA of GDT | LOW |
| GUEST_GDTR_LIMIT | 31 | (entries*8 - 1) | LOW |
| GUEST_IDTR_BASE | 0 | Safe for no interrupts | LOW |
| GUEST_IDTR_LIMIT | 0xFFFF | Safe | LOW |
| GUEST_RFLAGS | 0x2 | Bit 1 must be 1 | LOW |
| GUEST_ACTIVITY | 0 | Active | LOW |
| GUEST_INTERRUPTIBILITY | 0 | None | LOW |
| GUEST_DR7 | 0x400 | Default | LOW |
| GUEST_SYSENTER | 0 | Safe | LOW |
| GUEST_PAT | __readmsr(0x277) | Host PAT value | MEDIUM |
| GUEST_EFER | 0 | Must be 0 for protected mode | LOW |
| GUEST_VMCS_LINK_PTR | ~0ULL | ~0 (no link) | LOW |

## Host State Fields

| Field | APPEX 3B2 | Reference | Risk |
|-------|-----------|-----------|------|
| HOST_CR0/CR4 | From __readcr0/4, adjusted | Same | LOW |
| HOST_CR3 | __readcr3() | Same | LOW |
| HOST_RSP | Dedicated host stack | Same | LOW |
| HOST_RIP | Appex51vEntry0VmexitStubAsm | VM-exit stub | MEDIUM |
| HOST selectors | From ASM reads | Same | LOW |
| HOST GDTR/IDTR | From ASM reads | Same | LOW |
| HOST FS/GS base | __readmsr | Same | LOW |
| HOST TR | From ASM reads | Same | LOW |
| HOST SYSENTER | __readmsr | Same | LOW |

## Control Fields

| Field | APPEX 3B2 | Reference | Risk |
|-------|-----------|-----------|------|
| Pin-based | Adjusted by masks | Same | LOW |
| Proc-based | HLT_EXITING set | Same | LOW |
| Secondary | 0 | Not needed | LOW |
| Exit | 0 (adjusted) | Host addr space size for 64-bit | MEDIUM |
| Entry | 0 (adjusted) | No IA-32e | LOW |
| Exception bitmap | 0 | Monitor all | LOW |

## Key Suspect Fields for Error 0x7

1. **GUEST_CR0**: Must exactly match IA32_VMX_CR0_FIXED0/FIXED1. AppexRefAdjustCr0 should handle this.

2. **GUEST_CR4**: FIXED0 has VMXE=0x2000 (must be 1). Our Cr4Fixed0=0x2000 confirms this. The adjusted CR4 must include VMXE.

3. **GUEST_TR_ACCESS**: Using 0x89 (available 32-bit TSS). Some CPUs require type 0x8B (busy). Try changing to 0x8B.

4. **GUEST_PAT**: Using host PAT value. Could be invalid for guest. Try 0x7040600070406ULL (standard).

5. **GUEST_EFER**: Must be 0 for protected mode.

6. **Exit controls**: HOST_ADDR_SPACE_SIZE (bit 9) must be 1 for 64-bit host. Our exit controls = exitA0 adjustment should handle this.

## Recommended Fix for RUNTIME3

Change the following and retry:
1. TR access rights: 0x89 → 0x8B (busy TSS)
2. PAT: host value → 0x7040600070406ULL (standard)
3. Verify CR4 includes VMXE (bit 13) after adjustment
4. Verify exit controls has bit 9 = 1

If still fails, the guest state should be carefully compared against a known-good vCPU initialization from hvpp or SimpleVisor.
