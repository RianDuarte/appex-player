# BOOTFAST-1 Selected Hypervisor Base

Date: 2026-07-07

## Base Chosen

Dominant base to imitate: SimpleVisor architecture.

Implementation donors: HyperPlatform and hvpp for copyable MIT-licensed Windows VT-x patterns.

This split is intentional: SimpleVisor is the simplest shape, but its license posture is not acceptable for direct code copy. HyperPlatform and hvpp are permissive and technically close enough to implement the same shape cleanly.

## Why

SimpleVisor has the most useful answer to APPEX's current failure mode:

- minimal VMX lifecycle;
- one per-CPU VMXON/VMCS model;
- dedicated VM-exit stack;
- stable HOST_RIP/HOST_RSP contract;
- small exit set;
- explicit DPC-based per-CPU execution;
- cleanup that restores processor state after VMX.

APPEX does not need a feature-rich monitor right now. It needs one boring, repeatable, observable path from VMXON to one HLT exit and back.

## Files To Study First

SimpleVisor, architecture only:

- `shvvmx.c`: VMXON, VMCS setup, HOST_RSP/HOST_RIP, launch sequencing.
- `shvvmxhv.c`: launch, VM-exit handling, VMRESUME and VMXOFF decision.
- `nt/shvos.c`: DPC broadcast and processor cleanup.
- `nt/shvosx64.asm`: context restore and RFLAGS handling.
- `shv_x.h`: per-VP data layout.

HyperPlatform, copyable MIT patterns:

- `HyperPlatform/vm.cpp`
- `HyperPlatform/vmm.cpp`
- `HyperPlatform/util.cpp`
- `HyperPlatform/ia32_type.h`

hvpp, copyable MIT patterns:

- `src/hvpp/hvpp/vcpu.cpp`
- `src/hvpp/hvpp/vcpu.h`
- `src/hvpp/hvpp/vmexit.h`
- `src/hvpp/hvpp/lib/win32/mp.cpp`

## Patterns That Should Replace APPEX

- Replace scattered stage-specific VMX code with one per-vCPU lifecycle.
- Replace multiple ASM exit paths with one canonical VM-exit frame.
- Replace post-return-only result reporting with a pre-entry checkpoint ring.
- Replace ad-hoc HOST_RSP with VMCS builder-owned per-vCPU host stack.
- Replace direct 5.3 runtime call from 5.4J with staged BOOTFAST runtime gates.
- Replace broad VMRESUME loop attempts with one-HLT launch first.

## What Not To Copy

- SimpleVisor code text.
- ranchu/goldfish QEMU-derived code.
- stealth/evasion features from small hobby hypervisors.
- HyperPlatform's broad monitoring features.
- hvpp's full C++ framework unless APPEX intentionally migrates the driver to that style.
- Any multi-vCPU, EPT hook, or device-model complexity before serial boot logs.

## License Risks

- SimpleVisor: all rights reserved; architecture reference only.
- gbhv: CC BY 4.0; attribution is required and patent posture is weaker than MIT/Apache.
- ranchu/goldfish: GPL-derived QEMU tree; no direct copying into APPEX.
- Cuttlefish: mixed tree; per-file license review required.

## APPEXHyper Restructure

BOOTFAST-2 should create a new path beside the old code, not mutate every historical phase in-place:

1. `APPEX_BOOTFAST_VCPU`
   - CPU index;
   - VMXON region and PA;
   - VMCS region and PA;
   - host stack VA/PA/bounds/canary;
   - checkpoint pointer;
   - launch status.

2. `AppexBootfastVmxEnter`
   - CPUID/MSR checks;
   - CR0/CR4 fixed bits;
   - CR4.VMXE;
   - VMXON;
   - VMCLEAR/VMPTRLD;
   - fail-closed cleanup.

3. `AppexBootfastBuildVmcs`
   - controls;
   - host state;
   - guest state;
   - validation readback.

4. `AppexBootfastVmExitStub`
   - save GPRs;
   - capture exit reason/RIP/RSP/RFLAGS;
   - one C-safe handoff only after required state capture;
   - one cleanup owner.

5. Gates
   - default closed;
   - BOOTFAST-2 first runtime is VMXON/VMXOFF only;
   - second runtime may add VMCS setup;
   - third runtime may add VMLAUNCH 1 HLT.
