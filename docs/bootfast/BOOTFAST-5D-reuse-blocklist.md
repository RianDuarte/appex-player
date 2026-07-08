# BOOTFAST-5D: APPEX Reuse/Block/Categorize List

## Category A — Safe to Reuse (no VMX runtime risk)

| Item | File/Location | Notes |
|---|---|---|
| VMX field constants | `inc/appex_vmx_metadata.h` | APPEX-owned, already verified |
| MSR constants | `inc/appex_vmx_metadata.h` | APPEX-owned |
| Exit reason names | `inc/appex_vmx_metadata.h` | APPEX-owned |
| Allowed-mask helper | `inc/appex_vmx_metadata.h` → `AppexVmxApplyAllowedMask` | Already in use in 5C |
| Bit helper | `inc/appex_vmx_metadata.h` → `AppexVmxBitIsSet64` | Pure function |
| Engine selection enum | `inc/appex_vmx_engine.h` | Already in use |
| Adapter status | `inc/appex_hyperplatform_adapter.h` | Already in use |
| Bridge interface | `inc/appex_hyperplatform_bridge.h` | Already in use |
| Subset definitions | `oss/hyperplatform_subset/include/hp_*.h` | MIT-licensed, definitions only |
| 5A runtime gate pattern | `appex_5a_vmxonoff.c` | Reusable for 5E/5F/5G |
| 5B validation pattern | `appex_5b_vmxon_state.c` | CPUID/MSR validation during window |
| 5C controls collection | `appex_5c_vmxon_controls.c` | MSR capability + mask formula |
| IOCTL dispatch pattern | `driver.c` (5A/5B/5C cases) | Template for new IOCTLs |
| Gated runtime pattern | `appex_5a_vmxonoff.c` (blocked-first → enabled-once) | Template for all future runtime IOCTLs |
| Host stack alloc | `appex_host_stack.c` | Independent component |
| Guest memory alloc | `appex_guest_memory.c` | Independent component |
| VMX helpers ASM | `vmx_helpers.asm` | VM-entry/exit stubs (review before reuse) |

## Category B — Rewrite Before Reuse

| Item | File/Location | Risk | New Approach |
|---|---|---|---|
| VMCS field setup | `appex_bootfast_3c_minimal_vmcs.c` | Used placeholders, no EPT/UG | Follow HyperPlatform: read host state, use EPT+UG |
| Guest state fields | `appex_bootfast_3c_minimal_vmcs.c` | Invalid guest state error 7 | Use EPT+UG (removes paging requirement) |
| Host state fields | All legacy `appex_51*` files | Placeholders may mismatch host | Read host state from CPU/MSR at runtime |
| Control setup | `appex_ref_controls.c` | Custom mask formula | Use allowed-0/allowed-1 from capability MSRs |
| IOCTL dispatch | `driver.c` (all legacy 51* cases) | Bloated, old patterns | Use 5A/5B/5C pattern (blocked-first gated) |
| VM-exit handler | `appex_stage0.c` / `appex_vmexit.c` | Full runtime, complex | Build minimal stub (1HLT only) |
| ASM stubs | `appex_54_vmx_entry_stub.asm` | Part of old runtime | Keep but review + simplify |

## Category C — Permanently Blocked / Prohibited

| Item | Reason | Blocked Since |
|---|---|---|
| `0x8F3` IOCTL | Readback freeze cause | BOOTFAST-3B2 |
| `0x8F5` IOCTL | Runtime 1HLT path freeze | BOOTFAST-3C |
| VmcsReadback large loop | Caused hard system freeze | BOOTFAST-3B2-QUARANTINE |
| BOOTFAST-3B2/VMLAUNCH path | Error 7 + freeze | BOOTFAST-3B-RECOVER |
| BOOTFAST-3C runtime | Freeze on second attempt | BOOTFAST-3C-FREEZE |
| 5.4 runtime loop | BSOD + system freeze | BOOTFAST-5.4-BASELINE |
| Old Runtime1Hlt | Removed from safe commits | BOOTFAST-4-OSS-GRAFT1 |
| `appex_48c_open_source_guided.c` | Full of old inline ASM patterns | BOOTFAST-4 |
| Any retry-after-freeze logic | Unsafe, masks real issues | Always blocked |
