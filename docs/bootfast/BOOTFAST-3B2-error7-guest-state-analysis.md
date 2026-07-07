# BOOTFAST-3B2-ERROR7 — Guest State Analysis for VM-entry Error 0x7

## Error 0x7: VM-entry Invalid Guest State

Intel SDM Volume 3C, Section 26.3.1: VM-entry checks verify that the guest
state is consistent. If any check fails, VMLAUNCH returns VMFailValid with
error code 7.

## Hypothesis Evaluation

### H1: CR0 fixed bits require PG=1 (Most Likely)

On modern Intel CPUs, IA32_VMX_CR0_FIXED0 typically requires bit 31 (PG)
to be 1. Our runtime experiment used `AppexRefAdjustCr0(0x21ULL)` which
would have applied PG=1 if fixed0 requires it. The resulting CR0 would have
PG=1 but CR3=0 and no valid page tables, causing an invalid guest state.

**Probability: HIGH** — This is the most common cause of error 7 on modern CPUs.

**Impact**: If PG must be 1, protected mode without paging is impossible.
The guest needs either identity paging (page tables in guest memory) or
unrestricted guest mode.

### H2: CR4 fixed bits require PAE with PG=1

If PG=1, some CPUs require CR4.PAE=1. PAE requires page table structures
with PDPTEs. Without PAE, guest state is invalid.

**Probability: MEDIUM** — Common if PG=1 and PAE support is standard.

### H3: Segment access rights / TR configuration

The VMCS guest state includes CS/SS/DS/ES/FS/GS/LDTR/TR segment fields.
Invalid access rights or inconsistent DPL values can cause error 7.

Our configuration:
- CS: 0xC09B (32-bit code, present, DPL=0, readable, accessed)
- SS: 0xC093 (32-bit data, present, DPL=0, R/W, accessed)
- DS/ES: 0xC093 (same)
- TR: 0x89 (available 32-bit TSS, present, DPL=0)
- LDTR: unusable (0x10000)

**Probability: LOW** — Our segment setup appears correct for protected mode.

### H4: EFER / entry controls mismatch

Setting entry controls with IA-32e mode or EFER.LME/LMA = 1 while guest
state is 32-bit would cause error 7. Our entry controls = 0 and EFER = 0.

**Probability: LOW** — We explicitly set entry controls = 0.

### H5: GDTR/IDTR invalid

GS=0 was used with access rights showing unusable. However, for the
GDT itself, our setup should be valid.

**Probability: LOW** — GDTR base = guest GPA, limit = 31. Both valid.

## Conclusion

**H1 is the most likely root cause**: CR0.PG is forced to 1 by IA32_VMX_CR0_FIXED0
on this CPU, but we had CR3=0 (no page tables). The adjust function
`AppexRefAdjustCr0(0x21ULL)` would set PG=1 (due to fixed0), producing
CR0 with PG=1 and CR3=0, which is invalid because no valid page table
hierarchy is pointed to by CR3.

## Recommended Correction

### Option A: Protected Mode 32-bit with Identity Paging (Recommended)

- Enable CR0.PG = 1
- Enable CR4.PAE = 1 (required for PG on most CPUs)
- Create a minimal 2MB identity page table in guest memory:
  - PML4 entry pointing to itself (= PDPT)
  - PDPT entry pointing to itself (= PD)
  - PD entry: 2MB page, present, R/W, writable, with 2MB aligned address
- Guest CR3 = GPA of PML4
- Guest linear addresses identity-mapped to physical addresses
- All segment bases = 0, limits = 0xFFFFFFFF
- RIP/RSP = guest linear (same as physical with identity mapping)

### Option B: Real Mode via Unrestricted Guest

If CPU supports unrestricted guest (IA32_VMX_PROCBASED_CTLS2 bit 7 = 1):
- Enable secondary proc controls with unrestricted guest bit
- Guest CR0 can have PE=0 (real mode)
- No paging needed
- Simpler guest state
- BUT: must verify capability before runtime

### Option C: Long Mode Minimal

- Requires page tables, EFER.LME=1, entry controls IA32E=1
- More complex than Option A
- Only choose if Option A fails

**Recommendation**: Start with Option A (protected mode with identity paging).
It's the minimal change from our current design and adds page table
structures without changing the guest mode.

## VMCS Field Changes for Option A

**Add GUEST_CR0.PG = 1**:
- CR0 must have PG=1 (forced by fixed0) and PE=1

**Add GUEST_CR4.PAE = 1**:
- Required when PG=1 on most CPUs

**Add GUEST_CR3** = GPA of PML4 page table

**Add page tables in guest memory** at known GPAs:
- PML4 at GPA = guestGpa + 0x900
- PDPT at GPA = guestGpa + 0xA00
- PD at GPA = guestGpa + 0xB00
- Each entry programmed for 2MB identity page covering 0 to 0x400000

**GUEST_EFER** = 0 (no long mode)
**Entry controls** = 0 (no IA32E mode)

## Validation Checklist for Next Runtime

Before VMLAUNCH, verify:
- CR0 fixed0 requires PG=1: yes/no (must confirm via MSR read)
- CR0 adjusted value has PG=1 and PE=1
- CR4 adjusted value has PAE=1
- CR3 points to valid guest page table (GPA)
- Page table entries cover the RIP/RSP range
- EFER = 0
- Entry controls = 0
- All segment checks from diag module PASS
- RFLAGS bit 1 = 1
