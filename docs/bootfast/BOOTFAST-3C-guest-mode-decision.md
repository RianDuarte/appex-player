# BOOTFAST-3C Guest Mode Decision

Phase: BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1
Status: offline plan created

## Decision

BOOTFAST-3C selects `Protected32Paging` for the offline known-good minimal VMCS plan.

`UnrestrictedGuest` remains a future option, but it is not selected in this phase because the current task forbids runtime CPUID/MSR probing and the project does not yet have a trusted offline capability snapshot that proves unrestricted guest, secondary controls, and the surrounding EPT requirements for this machine after the readback freeze.

## Rationale

The fastest safe path is to stop patching the 3B2 runtime and produce a smaller, auditable VMCS contract first. Protected 32-bit paging keeps the plan close to the existing APPEX 3B2 scaffolding while removing the dangerous readback path and reducing the field set to explicit guest, control, and host fields.

3B2 failed with VM-entry error 7, so this is not a claim that the old runtime is safe. The 3C plan changes the shape of the work: build and validate the field contract offline first, then only later design a blocked, enabled-once runtime.

## Option A: Protected32Paging

- CR0.PE=1, CR0.NE=1, CR0.PG=1.
- CR4.PAE=1.
- EFER=0 and VM-entry IA-32e guest disabled.
- Flat 32-bit code/data segments.
- Explicit TR/TSS and unusable LDTR.
- Requires CR3 and paging structures in the future runtime.

Chosen for 3C because it can be modeled offline today.

## Option B: UnrestrictedGuest

- Simpler guest state in principle.
- Avoids early paging and protected-mode segment complexity.
- Requires secondary controls and unrestricted guest capability.
- Usually pairs with EPT.

Not chosen for 3C because the capability cannot be trusted without runtime reads or a previously committed capability artifact.

## Guardrails

- No new IOCTL.
- No driver load.
- No VMX instruction.
- No VMCS readback path.
- No reuse of the 3B2 runtime path.

