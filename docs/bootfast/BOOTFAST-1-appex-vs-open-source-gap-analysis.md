# BOOTFAST-1 APPEX vs Open Source Gap Analysis

Date: 2026-07-07

Compared APPEX files:

- `driver/appexhyper/driver.c`
- `driver/appexhyper/appex_51v_entry0.c`
- `driver/appexhyper/appex_vcpu_lifecycle.c`
- `driver/appexhyper/vmx_helpers.asm`
- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/inc/*.h`

## Current APPEX State

The current tree contains partial uncommitted 5.4J runtime code. After 5.4J-FORENSIC1, source gates are closed:

- `g_54jAllowFirstSafeRuntime1 = 0`
- `g_54jHardBlockFirstRuntimeAfterBsod = 1`

The 5.4J handler is still present as uncommitted code, and it delegates to the 5.3 VMRESUME runtime path. That is the major hazard.

## Problems And Patches

| Priority | Problem | Evidence | Reference that solves it | Recommended patch | Risk |
| --- | --- | --- | --- | --- | --- |
| P0 | 5.4J runtime path too large after BSOD | `appex_54j_runtime.c` calls `Appex53pack2FirstVmresumeRunOnCurrentCpu`, attempting VMXON, VMLAUNCH, and VMRESUME in one re-entry | SimpleVisor, HyperPlatform, hvpp split lifecycle and have clear per-CPU VMX state | Quarantine 5.4J IOCTL and replace with BOOTFAST-2 staged lifecycle | CLOCK_WATCHDOG_TIMEOUT recurrence |
| P0 | Gate was opened by source defaults before crash | Forensic doc records `allow=1`, `hardblock=0` before fix | HyperPlatform/hvpp do not expose accidental public runtime gates | Keep all runtime gates fail-closed and require explicit new phase | Accidental VMX execution |
| P0 | Multiple historical VM-exit stubs | `vmx_helpers.asm` contains many stage-specific paths with different cleanup responsibilities | hvpp has one vCPU entry/exit model; HyperPlatform one `AsmVmExitHandler` to C handler | Pick one canonical VM-exit frame and delete/quarantine stale stubs after docs-only review | Stack/continuation mismatch |
| P0 | HOST_RSP ownership unclear in 5.4J | 5.4J initializes `APPEX_HOST_STACK` but reused 5.3 path owns actual VMCS setup | SimpleVisor/HyperPlatform/hvpp set HOST_RSP from per-vCPU stack in the VMCS builder | Make host stack part of `APPEX_VCPU` and VMCS builder, not sidecar result data | HOST_RSP invalid or stale |
| P1 | VMCS setup scattered across many phases | `driver.c`, `appex_51v_entry0.c`, and ref modules each write VMCS fields | HyperPlatform typed VMCS builder; gbhv ordered `control/guest/host` sections | Create `appex_bootfast_vmx.c` with one ordered VMCS setup routine | VM-entry invalid state |
| P1 | Cleanup semantics differ by stage | Some APPEX stubs VMXOFF in ASM, some C cleanup, some defer cleanup for VMRESUME | hvpp `vmx_leave`, HyperPlatform `VmpStopVm` | Create exactly one cleanup owner per phase; VMXON-only and VMLAUNCH-only must VMXOFF before returning | Double VMXOFF or missed VMXOFF |
| P1 | CR8/RFLAGS handling evolved through patches | `vmx_helpers.asm` has later stubs restoring CR8/RFLAGS, earlier paths differ | HyperPlatform applies CR8 from guest context; SimpleVisor restores context carefully | Preserve the best Stage0C-style restore logic in one canonical path | IRQL/interrupt corruption |
| P1 | VMX root work may call unsafe kernel services | Existing history includes DbgPrint/C cleanup in VM-exit paths | hvpp comments avoid allocator in VMX root; references save state before C handler | No pool allocation, no DbgPrint, no blocking wait in VMX root | Watchdog or deadlock |
| P2 | CPU0-only prototypes do not become per-CPU cleanly | Current code has CPU0 affinity paths and separate DPC broadcast experiments | SimpleVisor DPC broadcast and per-VP data | Use one per-CPU struct even for CPU0-only runtime | Migration or wrong-CPU VMCS |
| P2 | No persistent pre-entry checkpoint ring | 5.4J result is filled only after runtime returns | Firecracker/Cloud Hypervisor style pre-start resource model, plus APPEX forensic need | Add nonpaged checkpoint page written before every VMX instruction and VM-entry | Mini dumps lose root cause |
| P2 | Android boot path not connected to hypervisor milestones | VMX work has many microphases but no direct boot target | Cuttlefish/crosvm/Firecracker direct boot flow | BOOTFAST roadmap ties VMX to serial Linux and Android boot logs | More phases without product progress |

## Keep From 5.3

- The last known stable milestone: VMLAUNCH 1/1, VMRESUME 1/1, 2 HLT exits, cleanup working.
- Its result ABI ideas are useful as an offline comparison.

Do not reuse 5.3 by direct call from new recovery code. Re-express the proven pieces through the BOOTFAST lifecycle and one canonical VM-exit frame.

## Remove Or Quarantine From 5.4

- 5.4J enabled test surface.
- 5.4J `FIRST_SAFE_RUNTIME1` as a runtime entry point.
- Any temporary gate that can become `1` without an explicit new phase.
- Redundant ASM wrappers and transition contracts that are no longer the chosen path.

## Minimum BOOTFAST-2 Code Shape

- `appex_bootfast_vmx.c/.h`: VMX capability, VMXON, VMCS allocation, VMCS setup, VMXOFF.
- `appex_bootfast_vmexit.asm`: one VM-exit entry frame.
- `appex_bootfast_checkpoints.c/.h`: nonpaged checkpoint ring.
- `appex_bootfast_ioctl.c` or driver dispatch case: closed by default, offline query first.

No Android boot or VMRESUME loop until one-HLT VMLAUNCH is stable again.
