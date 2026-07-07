# BOOTFAST-3B2 - Next Strategy After Readback Freeze

Status: strategy selected.

Date: 2026-07-07

## Decision

Abandon the large READBACK strategy.

Do not attempt another READBACK pass on the `0x8F3` path. Do not retry
VMLAUNCH on the current BOOTFAST-3B2 path until a smaller known-good VMCS plan
exists and passes offline review.

## Next Phase

Create:

`BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1`

Goal:

- replace broad diagnostic READBACK with a minimal known-good VMCS construction
- reduce field count
- reduce runtime surface
- avoid dynamic VMREAD loops
- preserve the containment rule that runtime only happens after offline proof

## Technical Direction

Use known-good minimal VMCS patterns from HyperPlatform/hvpp-style designs:

- minimal control fields
- minimal host state
- minimal guest state
- explicit per-CPU VMX lifecycle
- explicit CPU affinity and restoration
- explicit CR4 VMXE handling
- single cleanup path with guaranteed VMXOFF when VMXON succeeded

Prefer a design that can be audited offline before any runtime:

- build a static VMCS field plan
- validate control MSRs offline
- validate fixed CR0/CR4 bits offline
- validate segment access rights offline
- validate host-state sources offline
- validate field count and field encodings without VMREAD

## Guest Strategy

Evaluate unrestricted guest support before choosing guest mode:

- if unrestricted guest is available and safe, consider a real-mode minimal
  guest path
- otherwise keep a minimal protected-mode guest, but use fewer fields and a
  known-good segment/TSS model

Do not use broad VMREAD as the primary diagnostic mechanism.

## Runtime Gate Requirements

Before any future runtime:

- APPEXHyper service must remain absent until explicitly authorized
- `C:\APPEXTest\appexhyper.sys` must remain absent until deployment is
  explicitly authorized
- offline plan must prove no large READBACK loop exists
- runtime must be single-shot and CPU-pinned
- no VMRESUME in the first 3C attempt
- no dynamic field list
- no implicit `--enabled-once` bypass for VMX instructions

## Recommended First Deliverable

Create an offline-only 3C document and test:

- `docs/bootfast/BOOTFAST-3C-known-good-minimal-vmcs1-plan.md`
- offline validator for minimal field plan

Only after the offline validator passes should a separate authorization be
requested for any new VMX runtime.
