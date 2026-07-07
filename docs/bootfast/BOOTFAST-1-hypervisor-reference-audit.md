# BOOTFAST-1 Hypervisor Reference Audit

Date: 2026-07-07

Runtime rule for this phase: no driver load, no VMXON, no VMLAUNCH, no VMRESUME.

## Summary Table

| Project | Point forte | What to copy/adapt | What not to use | License | Risk |
| --- | --- | --- | --- | --- | --- |
| SimpleVisor | Minimal Windows VT-x lifecycle; tiny VMX surface; clear per-CPU data | Architecture: per-CPU VMXON/VMCS, DPC broadcast, dedicated host stack, HOST_CR3 = system CR3, VMCS setup order | Direct code copy | All rights reserved | Legal copy risk; architecture only |
| HyperPlatform | Mature Windows kernel VMM with typed VMCS fields, lifecycle cleanup, error handling | MIT code patterns for VMX availability, VMXON/VMCS setup, host/guest state setup, VM-exit handler shape | Large monitor feature set and broad exit interception | MIT | Archived and bigger than APPEX needs |
| hvpp | Clean vCPU object model; explicit `load_vmxon`, `load_vmcs`, `setup_host`, `setup_guest`, `vmx_leave` | State machine, host stack model, VMX error flow, FXSAVE/FXRSTOR around exit handler | Complex C++ framework wholesale | MIT | Higher integration cost |
| gbhv | Readable educational Windows VT-x with explicit VMCS host/guest setup and ASM exit frame | Documentation-quality VMCS setup order, host CR3 handling, failure path ideas | Direct code copy unless attribution/legal review is done | CC BY 4.0 | Software license fit is awkward |
| jonomango/hv | Small MIT VT-x implementation | Minimal assembly/exit patterns and clean constants | Stealth/detection-evasion logic | MIT | Reports of freezes/issues; use carefully |
| Hypervisor From Scratch | VMCS checks and educational validation | Offline validation logic and VM-entry field checks | Tutorial sequencing as production design | MIT | Didactic, not hardened |

## VMXON Lifecycle

Common working pattern:

1. Check CPUID VMX support and IA32_FEATURE_CONTROL lock/VMXON allowance.
2. Read IA32_VMX_BASIC and fixed CR0/CR4 MSRs.
3. Allocate one VMXON region per logical processor, aligned to 4 KB.
4. Write the VMCS revision ID into the VMXON region before `VMXON`.
5. Apply CR0/CR4 fixed bits and set CR4.VMXE.
6. Execute `VMXON`.
7. On any later failure, perform `VMXOFF`, clear CR4.VMXE, and free only after VMX is off.

References:

- SimpleVisor: `ShvVmxEnterRootModeOnVp` validates VMCS size/memory type, writes revision IDs, applies fixed CR bits, then performs VMXON/VMCLEAR/VMPTRLD.
- HyperPlatform: `VmpIsVmxAvailable`, `VmpEnterVmxMode`, and `VmpInitializeVmcs` separate capability checks, VMXON, VMCS clear/load, and cleanup.
- hvpp: `vcpu_t::load_vmxon` and `vcpu_t::load_vmcs` provide a compact state-machine model.

APPEX import decision: replace ad-hoc stage-specific VMXON logic with one per-CPU `AppexVmxEnter()` / `AppexVmxLeave()` pair modeled on HyperPlatform/hvpp, with mandatory checkpoint writes before and after every VMX instruction.

## VMCS Lifecycle

Common working pattern:

1. Write VMCS revision ID.
2. `VMCLEAR`.
3. `VMPTRLD`.
4. Write VMCS link pointer as `~0ULL`.
5. Write control fields using allowed-0/allowed-1 MSR adjustment helpers.
6. Write host state.
7. Write guest state.
8. Write MSR/IO bitmaps only when explicitly needed.
9. Validate VMCS fields offline before first launch.

Reference strengths:

- HyperPlatform has the clearest typed VMCS field wrappers.
- gbhv has readable host/guest/control setup sections.
- Hypervisor From Scratch has useful VMCS check code for offline validation.

APPEX import decision: create a single VMCS builder with ordered sections: controls, host, guest, validation. No VM-entry should happen from scattered stage code.

## HOST_RSP / HOST_RIP

Working references avoid using arbitrary C stack addresses as host stack.

- SimpleVisor sets `HOST_RSP` to a dedicated per-VP stack top and `HOST_RIP` to a stable VM-exit entry.
- HyperPlatform allocates a VMM stack per processor, stores processor data near the stack top, and accounts for machine-frame layout.
- hvpp uses a per-vCPU stack and sets `host_rsp` to the end of that stack.
- gbhv explicitly documents HOST_RIP as VM-exit entry and HOST_RSP as the stack used on VM-exit.

APPEX import decision: preserve the 5.4B host-stack work, but wire it into the actual VMCS builder. 5.4J initialized a host stack object but then called the reused 5.3 path, which did not clearly consume that stack.

## VM-Exit Handler And Assembly

Reference pattern:

- ASM entry saves all GPRs immediately.
- Preserve XMM/FX state if C/C++ handler can use it.
- Build a C-visible exit context.
- Read exit reason, guest RIP/RSP/RFLAGS, and instruction length.
- Handler decides resume vs shutdown.
- If resuming, update guest RIP explicitly and execute exactly one VMRESUME.
- If shutting down, restore GDTR/IDTR/CR3/RFLAGS/segments as needed, then VMXOFF.

APPEX issue: current history has many stage-specific stubs in `vmx_helpers.asm`. Some are safer than others, but the system lacks one canonical exit frame contract. BOOTFAST-2 should choose one canonical frame and remove dead experimental paths.

## Interrupts, IRQL, And CLOCK_WATCHDOG_TIMEOUT Avoidance

References avoid long unknown windows:

- SimpleVisor runs per-processor work through DPCs and synchronizes completion.
- HyperPlatform uses per-processor callbacks and restores processor state on teardown.
- hvpp has an explicit vCPU state machine and `vmx_leave`.

APPEX import decision:

- no unbounded waits in VMX root;
- no DbgPrint or pool allocation in VMX root;
- record `RFLAGS`, CR8/IRQL, CPU index, and checkpoint sequence before entry;
- first post-rebase runtime must be VMXON/VMXOFF only, then VMCS setup, then 1-HLT VMLAUNCH.

## CPU Affinity / Per-CPU

Working designs virtualize per logical processor. CPU-local data is not shared across VMXON/VMCS execution on another CPU.

APPEX decision: stop mixing CPU0-only prototypes with generic per-CPU state. BOOTFAST-2 should support one CPU first, but with the same per-CPU structure layout that later expands to all CPUs.

## What APPEX Can Copy Or Adapt

Copy/adapt from MIT projects:

- HyperPlatform typed VMCS constants/wrappers and cleanup sequencing.
- hvpp vCPU state names and error flow.
- jonomango/hv minimal constants and small helper ideas.
- Hypervisor From Scratch VMCS validation checks.

Architecture-only:

- SimpleVisor lifecycle and host stack shape.
- ranchu/goldfish Android device ideas.

Avoid for now:

- multi-exit VMRESUME loops;
- EPT hooks;
- stealth features;
- nested virtualization features;
- graphics/device complexity before serial boot log.
