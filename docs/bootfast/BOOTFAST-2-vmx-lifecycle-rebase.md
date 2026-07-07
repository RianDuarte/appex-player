# BOOTFAST-2 VMX Lifecycle Rebase

Status: PASS

BOOTFAST-2 adds a new offline lifecycle module:

- `driver/appexhyper/inc/appex_bootfast_vmx.h`
- `driver/appexhyper/appex_bootfast_vmx.c`

The module is a contract and state-preparation layer only. It does not execute
VMX instructions and does not expose a driver IOCTL.

## Reference Mapping

SimpleVisor inspired the small lifecycle order: allocate per-vCPU state, prepare
regions, set host/guest state, become ready, and clean up in one predictable
place. No SimpleVisor code was copied.

HyperPlatform and hvpp inspired the separable state model: per-vCPU data,
region descriptors, host state, guest state, controls, readiness flags, and
cleanup status. No MIT source was copied in this phase; only the architectural
pattern was adapted.

## New Lifecycle Order

1. per-vCPU state
2. VMXON region
3. VMCS region
4. host stack
5. host state
6. guest memory
7. guest state
8. controls
9. readiness
10. cleanup

## Watchdog Avoidance

The new path avoids the 5.4J failure mode by keeping BOOTFAST-2 offline:

- no VMXON call
- no VMLAUNCH call
- no VMRESUME call
- no VMCS write call
- no driver IOCTL
- no CPU affinity switch
- no runtime loop
- no Android boot attempt

Readiness flags are explicit and staged. BOOTFAST-3 can choose a tiny runtime
step from a validated state object instead of reusing a broad historical path.

## Why BOOTFAST-3 Is Smaller

BOOTFAST-3 should only add the minimum runtime needed to validate the new
lifecycle. The preferred split is:

- BOOTFAST-3A: VMXON/VMXOFF only
- BOOTFAST-3B: VMCS setup plus one VMLAUNCH to one HLT

That split keeps watchdog risk bounded and gives a clean stop point after each
CPU transition.
