# BOOTFAST-3B2 RUNTIME1 — VMLAUNCH 1-HLT Result

Status: BLOCKED.

Date: 2026-07-07

## Result Summary

Phase `BOOTFAST-3B2-RUNTIME1` executed the first safe VMLAUNCH attempt using the
new guest contract and VMCS preflight designed in REPLAN1 and PREFLIGHT1.

| Metric | Value |
|--------|-------|
| VMLAUNCH attempted | 1 |
| VMLAUNCH succeeded | 0 |
| VM-instruction error | 0x7 (VM-entry invalid guest state) |
| VM-exit observed | 0 |
| HLT exit observed | 0 |
| VMRESUME attempted | 0 |
| Loop entered | 0 |
| 4-HLT used | 0 |
| BSOD/freeze | No |
| New minidump | No |

## Validation Results

| Check | Result |
|-------|--------|
| Guest contract valid | 1 |
| VMCS preflight valid | 1 |
| Host VA RIP/RSP blocked | 1 |
| Host state reuse blocked | 1 |
| VMXON attempted/succeeded | 1/1 |
| VMCLEAR attempted/succeeded | 1/1 |
| VMPTRLD attempted/succeeded | 1/1 |
| VMWRITE attempted/succeeded | 83/83 |
| VMWRITE failed | 0 |
| VMXOFF attempted/succeeded | 1/1 |
| Cleanup completed | 1 |
| Resources freed | 1 |
| Gate final | 0 |
| Hardblock final | 1 |

## Guest State Configuration

- Mode: Protected Mode Flat 32-bit
- CR0.PE = 1, CR0.PG = 1 (via AppexRefAdjustCr0)
- CR3 = 0
- CR4 = minimum (via AppexRefAdjustCr4)
- EFER = 0
- CS: 32-bit flat code, base 0, limit 0xFFFFFFFF, access 0xC09B
- SS/DS/ES: flat data, base 0, limit 0xFFFFFFFF, access 0xC093
- TR: available 32-bit TSS, access 0x89
- GDT: guest-owned, 4 entries (null, code, data, TSS)
- TSS: 104 bytes in guest memory
- RIP: GPA of HLT stub
- RSP: GPA-based guest stack

## Likely Root Cause

VM-entry error 0x7 indicates the guest state is invalid per Intel SDM
Volume 3C, Section 26.3 (VM-entry checks). The most probable cause on
this CPU is that IA32_VMX_CR0_FIXED0 requires PG (bit 31) = 1, but our
guest state had PG=0 (desired protected mode without paging). When
AppexRefAdjustCr0(0x21ULL) is applied, the adjust function adds PG=1,
creating a paged protected mode with CR3=0 and no page tables, which is
also invalid.

## Decision

Do not commit runtime code as PASS. Next phase: BOOTFAST-3B2-VMENTRY-ERROR7-DIAG1
to diagnose and correct the guest state offline before retry.
