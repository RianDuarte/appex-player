# BOOTFAST-VMX-CLEAN-VMXON-OFF1 — VMXON/VMXOFF Clean Cycle

## Summary

First clean VMXON/VMXOFF cycle in the official APPEXHyper driver. Single CPU, current thread. No VMCS. No VMLAUNCH. No runtime. No BSOD.

## Deliverables

- IOCTL 0x90B (VMXON_OFF_BLOCKED_CHECK) — blocked check, never executes VMXON
- IOCTL 0x90C (VMXON_OFF_ENABLED_ONCE) — single VMXON/VMXOFF cycle with InterlockedCompareExchange guard
- APPEXHYPER_VMXON_OFF_RESULT struct with full stage tracking
- ABI v3

## Results

| Metric | Value |
|--------|-------|
| VMXON succeeded | Yes |
| VMXOFF succeeded | Yes |
| CR4 before | 0xb50ef8 |
| CR4 after VMXE set | 0xb52ef8 |
| CR4 after restore | 0xb50ef8 |
| VMXON physical address | 0x3d6dfd000 |
| VMX revision | 0x13 |
| VMX region size | 1280 |
| VMXON region freed | Yes |
| VmxEnabledFinal | 0 |
| VmcsAllocatedFinal | 0 |
| VmlaunchAllowed | 0 |
| AndroidBootAllowed | 0 |
| CR4 restored | Yes |
| ErrorStage | APPEXHYPER_VMXON_STAGE_NONE (0) |
| NtStatus | 0 |

## Safety Guarantees

- 0x90B (BLOCKED_CHECK) never calls VMXON
- 0x90C (ENABLED_ONCE) executed exactly once per driver load; second call returns ACCESS_DENIED (5)
- InterlockedCompareExchange guards the enabled-once path
- No VMCS allocated or touched
- No VMLAUNCH/VMRESUME executed
- No Android boot code
- No QEMU
- No legacy driver references
- CR4.VMXE set before VMXON, restored after VMXOFF
- VMXON region freed after VMXOFF completes

## Files

| File | Change |
|------|--------|
| `shared/appexhyper/appexhyper_contract.h` | ABI v3, 0x90B/0x90C, VMXON_OFF_RESULT struct, ErrorStage constants |
| `driver/appexhyper_official_clean/appexhyper_official_clean.h` | Kernel aliases for new IOCTLs and struct |
| `driver/appexhyper_official_clean/appexhyper_official_clean.c` | AppexHyperExecuteVmxonOffOnce, blocked-check handler, enabled-once handler |
| `tests/native-backend/test_appexhyper_vmxon_off_offline.cpp` | 44 offline checks |
| `tests/native-backend/test_appexhyper_vmxon_off_runtime.cpp` | 48 runtime checks |

## Verifications

| Test | Result |
|------|--------|
| Build (15872 bytes, 0 legacy refs) | PASS |
| Sign (/pa OK) | PASS |
| Deploy (MATCH=1) | PASS |
| Verify (VERIFIED=1) | PASS |
| Offline test (44/44) | PASS |
| Runtime test (46/46) | PASS |
| No BSOD | PASS |
| Second 0x90C blocked (source guard) | CONFIRMED |
