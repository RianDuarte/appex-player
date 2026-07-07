# BOOTFAST-3B2-RUNTIME3 — VMCS Audit Fix Plan

## Diagnosis

VMLAUNCH fails with VM-instruction error 0x7 (invalid guest state).
83/83 VMWRITEs succeeded. VMXON/VMXOFF work. No freeze/BSOD.

After identity paging fix, error 0x7 persists. Reference comparison
identified several potential issues.

## Proposed Fixes for RUNTIME3

### Fix 1: TR access rights (0x89 → 0x8B)
Change `GUEST_TR_ACCESS` from 0x89 (available 32-bit TSS) to 0x8B (busy 32-bit TSS). Some CPUs require the busy bit set for TSS during VM-entry.

### Fix 2: PAT value (host → standard)
Replace `__readmsr(0x277)` (which reads host PAT) with the standard PAT value `0x7040600070406ULL`. Guest PAT should be the standard value, not necessarily matching host.

### Fix 3: Verify CR4.VMXE after adjustment
`IA32_VMX_CR4_FIXED0` returns 0x2000 on this CPU, meaning VMXE (bit 13) must be 1 in guest CR4. Ensure `AppexRefAdjustCr4(0x20)` returns a value with bit 13 set.

### Fix 4: Verify exit controls bit 9
Exit controls must have HOST_ADDR_SPACE_SIZE (bit 9) = 1 on 64-bit host.
Our exit controls = exitA0 (bits that must be 1). The adjust function `(desired & allowed1) | allowed0` should set this correctly.

## Validation Before RUNTIME3

1. Run `test_bootfast3b2_abi_layout.exe --full` — must PASS
2. ABI struct size = 388, offsets match kernel
3. Fixes applied in runtime code
4. Build driver OK
5. Blocked test before enabled-once
6. Enabled-once with VMLAUNCH

## Execution Plan

1. Apply fixes to `appex_bootfast_3b2_runtime.c`
2. Sign/build/deploy
3. `--blocked` test
4. `--enabled-once` (one time)
5. If PASS: write BOOTFAST-4-payload-loader-plan
6. If BLOCKED with error 0x7: next phase = full guest state comparison with hvpp
7. If FAIL (freeze/BSOD): containment

## Fallback: Option D (Unrestricted Guest)

If error 0x7 still persists after all fixes, consider using unrestricted guest
(real mode). Unrestricted guest requires secondary proc controls bit 7 and
allows CR0.PE=0, eliminating paging requirements entirely.

Check `IA32_VMX_PROCBASED_CTLS2` bit 7 before attempting.
