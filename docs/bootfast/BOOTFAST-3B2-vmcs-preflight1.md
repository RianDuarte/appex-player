# BOOTFAST-3B2-VMCS-PREFLIGHT1 — Offline VMCS Preflight for Safe VMLAUNCH

## Objective

Define and validate offline the VMCS field plan for the future BOOTFAST-3B2
runtime: one VMLAUNCH, one HLT exit, no VMRESUME, no loop.

All validation is offline. No VMX instruction is executed.

## Guest Mode: Protected Mode Flat 32-bit

Chosen per BOOTFAST-3B-REPLAN1 guest-mode-decision analysis.

- CR0.PE = 1, CR0.PG = 0
- CR3 = 0 (no paging)
- CR4 = 0 (or minimal fixed0 bits)
- No EFER (LME/LMA = 0)
- CS base = 0, limit = 0xFFFFFFFF, access = 0xC09B (32-bit code)
- SS/DS/ES base = 0, limit = 0xFFFFFFFF, access = 0xC093 (data)
- RIP = GPA of HLT
- RSP = GPA-based guest stack

## GDT Plan

4 entries, 32 bytes total, placed in guest memory:

| Index | Selector | Type | Access | Base | Limit | Flags |
|-------|----------|------|--------|------|-------|-------|
| 0 | 0x00 | Null | 0x00 | 0 | 0 | 0 |
| 1 | 0x08 | Code32 | 0x9B | 0 | 0xFFFFFFFF | 0xC |
| 2 | 0x10 | Data32 | 0x93 | 0 | 0xFFFFFFFF | 0xC |
| 3 | 0x18 | TSS | 0x89 | TSS GPA | 0x67 | 0 |

GDTR base = GPA of GDT, limit = 31.

## TSS Plan

Minimal 104-byte TSS at a known GPA within guest memory.
TR selector = 0x18, TR base = GPA of TSS, TR limit = 0x67.
TSS content can be zero-initialized — no task switching is used.

## VMCS Guest State Fields

| Field | Value | Source |
|-------|-------|--------|
| GUEST_CR0 | Adjusted via IA32_VMX_CR0_FIXED0/1 | CPU MSRs |
| GUEST_CR3 | 0 | Contract (not host) |
| GUEST_CR4 | Adjusted via IA32_VMX_CR4_FIXED0/1 | CPU MSRs |
| GUEST_RIP | GPA from memory contract | Contract |
| GUEST_RSP | GPA from memory contract | Contract |
| GUEST_RFLAGS | 0x2 | Fixed |
| GUEST_CS_SEL | 0x8 | GDT plan |
| GUEST_CS_BASE | 0 | Fixed |
| GUEST_CS_LIMIT | 0xFFFFFFFF | Fixed |
| GUEST_CS_ACCESS | 0xC09B | Fixed |
| GUEST_SS_SEL | 0x10 | GDT plan |
| GUEST_SS_BASE | 0 | Fixed |
| GUEST_SS_LIMIT | 0xFFFFFFFF | Fixed |
| GUEST_SS_ACCESS | 0xC093 | Fixed |
| GUEST_DS_SEL | 0x10 | GDT plan |
| GUEST_DS_BASE | 0 | Fixed |
| GUEST_DS_LIMIT | 0xFFFFFFFF | Fixed |
| GUEST_DS_ACCESS | 0xC093 | Fixed |
| GUEST_ES_SEL | 0x10 | GDT plan |
| GUEST_ES_BASE | 0 | Fixed |
| GUEST_ES_LIMIT | 0xFFFFFFFF | Fixed |
| GUEST_ES_ACCESS | 0xC093 | Fixed |
| GUEST_FS/GS | Null (0, base=0, limit=0, access=0x10000) | Fixed |
| GUEST_TR_SEL | 0x18 | GDT plan |
| GUEST_TR_BASE | GPA of TSS | TSS plan |
| GUEST_TR_LIMIT | 0x67 | Fixed |
| GUEST_TR_ACCESS | 0x8B | Fixed |
| GUEST_LDTR | Null (0, base=0, limit=0, access=0x10000) | Fixed |
| GUEST_GDTR_BASE | GPA of GDT | GDT plan |
| GUEST_GDTR_LIMIT | 31 | GDT plan |
| GUEST_IDTR_BASE | 0 | Fixed (no interrupts) |
| GUEST_IDTR_LIMIT | 0xFFFF | Fixed |
| GUEST_SYSENTER_CS/ESP/EIP | 0 | Fixed |
| GUEST_DEBUGCTL | 0 | Fixed |
| GUEST_DR7 | 0x400 | Fixed |
| GUEST_PAT | 0x7040600070406ULL | Fixed |
| GUEST_EFER | 0 | Fixed (protected mode) |
| GUEST_ACTIVITY | 0 | Fixed |
| GUEST_INTERRUPTIBILITY | 0 | Fixed |
| GUEST_PENDING_DBG | 0 | Fixed |
| GUEST_VMCS_LINK_PTR | ~0ULL | Fixed |

## VMCS Host State Fields

(Standard from current CPU, as in any VMX hypervisor)

| Field | Source |
|-------|--------|
| HOST_CR0 | __readcr0() adjusted |
| HOST_CR3 | __readcr3() |
| HOST_CR4 | __readcr4() adjusted |
| HOST_RSP | Dedicated 3B2 host stack |
| HOST_RIP | Dedicated 3B2 VM-exit stub |
| HOST_CS/SS/DS/ES/FS/GS | AppexAsmRead*() |
| HOST_TR | AppexAsmReadTr() |
| HOST_FS_BASE/GS_BASE/TR_BASE | __readmsr() |
| HOST_GDTR_BASE/IDTR_BASE | AppexAsmReadGdtr/Idtr() |
| HOST_SYSENTER_CS/ESP/EIP | __readmsr() |

## VMCS Control Fields

| Control | Desired | Notes |
|---------|---------|-------|
| Pin-Based | 0 | No external/NMI exiting needed for 1-HLT |
| Primary Proc-Based | HLT_EXITING (0x80) | Required to catch HLT |
| Secondary Proc-Based | 0 | No unrestricted guest, no EPT |
| Exit Controls | 0 | Default |
| Entry Controls | 0 | No IA-32e mode |

Adjusted via IA32_VMX_TRUE_*_CTLS or legacy MSRs.

**ControlsAdjustedByAllowedMasks = 1** — final value is `(Desired | Allowed0) & Allowed1`.

## Blocked Fields / What Is NOT Reused from Host

- GUEST_RIP: NOT host VA (must be GPA)
- GUEST_RSP: NOT host VA (must be GPA)
- GUEST_CR3: NOT host CR3 (must be 0)
- GUEST_GDTR_BASE: NOT host GDTR (must be GPA of guest GDT)
- GUEST_IDTR_BASE: NOT host IDTR (must be 0)
- GUEST_TR: NOT host TR (must be contract-defined)
- No VMRESUME in this phase
- No loop
- No 4-HLT

## How This Avoids the Previous Freeze

1. **Host VA as RIP/RSP**: Explicitly blocked by `AppexBootfastGuestValidateNoHostVaRipRsp()`
2. **Host CR3 reuse**: Blocked by `AppexBootfastGuestValidateNoBlindHostStateReuse()`
3. **Host GDTR/IDTR/TR reuse**: Blocked by same
4. **Invalid guest state**: `AppexBootfast3b2ValidateProtectedModeFlatGuestOffline()` checks CR0, RIP, RSP, GDT, TSS
5. **Control invalidity**: `AppexBootfast3b2BuildControlPlanOffline()` checks allowed0/allowed1 masks
6. **No runtime execution in preflight phase**: all validation is offline

## Next Phase: BOOTFAST-3B2-RUNTIME

References: `BOOTFAST-3B2-runtime-vmlaunch-1hlt-checklist.md`
