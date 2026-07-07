# BOOTFAST-3B2-RUNTIME2 — Error 7 Fix Plan

## Diagnosis

VM-entry error 0x7 was caused by invalid guest state: CR0.PG likely forced
to 1 by IA32_VMX_CR0_FIXED0, but no valid page tables were configured
(CR3=0). This is the standard error for protected mode without paging on
modern Intel CPUs that require PG=1.

## Fix: Protected Mode 32-bit with Identity Paging

### Changes to Guest State

| Field | Old Value | New Value |
|-------|-----------|-----------|
| CR0 | 0x21 (PG=0) | 0x80000021 (PG=1) |
| CR4 | 0 | 0x20 (PAE=1) |
| CR3 | 0 | GPA of PML4 |
| Page tables | None | PML4 + PDPT + PD in guest memory |

### Page Table Layout in Guest Memory

Three tables of 4KB each at offsets within guest 16KB region:

| Table | GPA Offset | Content |
|-------|-----------|---------|
| PML4 | 0x900 | Entry[0] = GPA_of_PDPT + flags (present, R/W, U/S) |
| PDPT | 0xA00 | Entry[0] = GPA_of_PD + flags (present, R/W, U/S) |
| PD | 0xB00 | Entry[0] = 2MB page: 0x000000 | 0x80 (present, R/W, D, G, 2MB) |

Each table is 4KB but only the first entry is used (all others zeroed).

### Identity Mapping

The 2MB page at PD entry 0 maps virtual 0-2MB to physical 0-2MB. Since our
guest memory is within this range, guest linear addresses (used for RIP/RSP)
will be identity-mapped to the physical addresses.

### No Changes To

- GDT: stays in guest memory (offset 0x100)
- TSS: stays in guest memory (offset 0x200)
- CS/SS/DS/ES selectors and access rights: unchanged
- TR: stays at offset 0x200
- EFER: stays 0
- Entry controls: stays 0
- Exit controls: stays default (bit 9 = 1 for 64-bit host)
- HLT stub: stays at offset 0

### Proposed New Desired CR0 Value

```
0x80000021 | (Cr0Fixed0 bits) & Cr0Fixed1
```

This sets PE, PG, NE (bit 5), and respects all fixed0 bits.

### Proposed New Desired CR4 Value

```
0x20 | (Cr4Fixed0 bits) & Cr4Fixed1
```

This sets PAE (bit 5) and respects all fixed0 bits.

## Validation Before Next VMLAUNCH

1. `AppexBootfast3b2IsGuestStateValidForVmEntryOffline()` must return TRUE
2. All segment diagnostics must pass
3. CR0/CR4 fixed bits must be validated
4. Page tables must be installed in guest memory
5. CR3 must point to PML4 GPA
6. EFER must be 0
7. `AppexBootfast3b2IsSafeForVmlaunchOffline()` must return TRUE (from preflight)

## Next Runtime Execution

1. Build guest memory with identity page tables
2. Build guest state with PG=1, PAE=1, CR3=valid
3. All existing safety checks (contract, preflight, gates)
4. VMLAUNCH 1-HLT
5. No VMRESUME
6. VMXOFF
7. Cleanup
