# BOOTFAST-3C RUNTIME1 Plan

Phase: BOOTFAST-3C-RUNTIME1
Status: future plan only

This document is not authorization to execute runtime.

## Starting State

RUNTIME1 must start blocked. It must not run unless explicitly authorized in a future task after the offline 3C artifacts are reviewed.

## Runtime Guardrails

- Enabled-once only.
- No broad VMCS readback.
- No VMRESUME.
- One VMLAUNCH attempt maximum.
- Strict cleanup on every path.
- If freeze, BSOD, or forced reboot occurs, do not repeat.
- Use `sc.exe`, never `sc`.

## Required Preflight

Before any VMX instruction:

1. Confirm Administrator terminal.
2. Confirm APPEXHyper service state and no stale loaded driver.
3. Confirm `C:\APPEXTest\appexhyper.sys` is the intended artifact only after explicit deployment authorization.
4. Confirm minidump and MEMORY.DMP baseline.
5. Confirm working tree and commit scope.
6. Confirm no readback path or 0x8F3 path exists in driver/tests.

## Runtime Work Items

1. Replace placeholder host fields with real current-CPU host state.
2. Apply real CR0/CR4 fixed-bit MSRs.
3. Adjust VMX controls through allowed masks.
4. Install the 3C guest memory, GDT, IDT, TSS, stack, and single HLT entry.
5. Execute VMXON only after the gate is explicitly enabled.
6. VMLAUNCH once.
7. Record exit reason if a clean VM-exit occurs.
8. VMXOFF and free all resources.

## Abort Rules

- Abort before VMXON if any offline validation fails.
- Abort before VMLAUNCH if any VMCS write fails.
- Abort immediately after failed VMLAUNCH.
- No retry loop.
- No VMRESUME.
- No VMREAD storm.

## Expected Success Criteria

The first safe runtime success is a single HLT VM-exit with clean cleanup and no system instability.

