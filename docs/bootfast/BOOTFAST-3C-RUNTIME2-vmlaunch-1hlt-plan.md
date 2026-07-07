# BOOTFAST-3C RUNTIME2 VMLAUNCH 1-HLT Plan

Phase: BOOTFAST-3C-RUNTIME2-VMLAUNCH-1HLT
Status: future plan only

This document is not authorization to run VMLAUNCH.

## Objective

Perform the first 3C VMLAUNCH against a minimal one-HLT guest using the real capability and fixed-bit values validated in BOOTFAST-3C-RUNTIME1-PREFLIGHT.

## Required Starting State

- Working tree clean.
- Preflight commit reviewed and authorized.
- `APPEXHyper` service absent before start.
- `C:\APPEXTest\appexhyper.sys` absent before deployment.
- Test signing ON.
- Last minidump baseline recorded.
- No `MEMORY.DMP` unless explicitly documented.

## Runtime Rules

- Blocked test first.
- Enabled-once exactly once.
- One VMLAUNCH maximum.
- No VMRESUME.
- No broad VMREAD/readback path.
- No `0x8F3`.
- No Android boot.
- No payload boot.
- If BSOD/freeze occurs, do not repeat.

## Implementation Shape

1. Reuse the 3C minimal VMCS field plan.
2. Reuse the RUNTIME1 real capability/fixed-bit collection.
3. Allocate one guest page containing a single HLT.
4. Build protected 32-bit paging state consistent with the 3C plan.
5. Install GDT, IDT placeholder, and TSS.
6. Allocate VMXON and VMCS regions.
7. Execute VMXON only after enabled-once input is validated.
8. Execute VMCLEAR/VMPTRLD/VMWRITE only for the explicit 75-field plan or a documented smaller derived set.
9. Execute VMLAUNCH once.
10. Expect VM-exit reason HLT.
11. Cleanup with VMCLEAR/VMXOFF/free resources on every path.

## Required Result Fields

The future result should prove:

- Gate initial/final.
- Hardblock initial/final.
- CPU index and affinity.
- VMXON attempted/succeeded.
- VMCS allocated, cleared, loaded.
- VMWRITE attempted/succeeded count.
- VMLAUNCH attempted exactly once.
- HLT VM-exit observed.
- VMRESUME attempted 0.
- VMREAD broad/readback attempted 0.
- Cleanup completed.
- Resources freed.

## Abort Conditions

- Abort before VMXON if capability/fixed-bit collection fails.
- Abort before VMCS setup if 3C plan validation fails.
- Abort before VMLAUNCH if any VMWRITE fails.
- Abort after any failed VMLAUNCH.
- Abort immediately on unexpected VM-exit.
- No retry loop.

## Containment

Final state must always be:

- Gate final 0.
- Hardblock final 1.
- `APPEXHyper` stopped/deleted.
- `C:\APPEXTest\appexhyper.sys` removed.
- Minidump and `MEMORY.DMP` checked.

## Pass Criteria

PASS only if one enabled attempt observes a clean HLT VM-exit, performs full cleanup, leaves no service/driver artifact, and creates no BSOD/freeze/minidump.

