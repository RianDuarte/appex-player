# BOOTFAST-3C Known-Good Reference Comparison

Phase: BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1
Status: offline comparison

## Reference Pattern

HyperPlatform and hvpp both follow the same broad sequence:

1. Prove VMX capability and fixed bits.
2. Enter VMX operation.
3. Clear/load a VMCS.
4. Write a complete but small control, host, and guest state.
5. Launch once.
6. Exit through a controlled handler and clean up.

BOOTFAST-3C only implements the offline middle part: the explicit field plan and validation. It does not enter VMX operation and does not launch.

## Guest Fields

The reference pattern writes every architecturally validated guest field, especially CR0, CR3, CR4, RIP, RSP, RFLAGS, segment selectors, bases, limits, access rights, descriptor tables, activity state, interruptibility, and EFER.

3C mirrors that shape but uses placeholders. FS/GS and host FS/GS/TR bases are included even though the high-level prompt only listed the most visible fields, because VM-entry validation is not limited to the fields a minimal guest actively uses.

## Host Fields

The reference pattern treats host state as restore state, not a place to improvise. 3C keeps host CRs, selectors, bases, RSP/RIP, EFER, and SYSENTER fields explicit. Runtime must replace placeholders with real current-CPU values before any launch.

## Controls

The reference pattern adjusts controls through allowed-0/allowed-1 masks. 3C records the minimum control groups offline but does not claim final adjusted runtime values. That adjustment belongs in a later enabled-once runtime phase after capability collection is safe.

## CR0/CR4 Fixed Bits

HyperPlatform/hvpp-style code always respects fixed bits. 3C validates the required protected paging shape offline: CR0.PE, CR0.NE, CR0.PG, and CR4.PAE. Future runtime must still apply real fixed-bit MSRs, because this phase does not read MSRs.

## Segments and TSS

3C uses flat 32-bit code/data segments, explicit TR/TSS state, and unusable LDTR. This directly targets the class of VM-entry error 7 failures where a single inconsistent segment or descriptor field blocks launch.

## Unrestricted Guest

Unrestricted guest is not selected for this offline plan. It may become the better Android boot path later, but only after unrestricted guest and EPT capability are proven without repeating the readback freeze pattern.

## Why 3B2 Probably Failed

3B2 reached VM-entry error 7 and then the readback investigation caused a hard freeze. The strongest offline suspicion is invalid guest-state consistency, likely in the protected-mode paging and segment/TSS/descriptor boundary, compounded by a dangerous broad VMCS readback path.

3C responds by shrinking the plan, making every field explicit, validating source for no VMX instructions, and deferring all runtime execution.

## Ideas Reapplied In APPEX

- Explicit field table before runtime.
- One guest mode per phase.
- No broad readback.
- No VMRESUME in first runtime.
- One future VMLAUNCH attempt behind a blocked enabled-once gate.
- Cleanup and containment are part of the plan, not an afterthought.

