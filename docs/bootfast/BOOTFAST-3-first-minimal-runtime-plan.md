# BOOTFAST-3 First Minimal Runtime Plan

Status: PLAN

BOOTFAST-3 should be explicitly authorized before any runtime work. The 5.4J
path remains quarantined and must not be reopened.

## Preferred Scope

BOOTFAST-3 should use the new BOOTFAST vCPU lifecycle and add the smallest
runtime surface possible:

- VMXON
- VMCS setup
- one VMLAUNCH
- one HLT exit
- VMXOFF

No VMRESUME, Android, loop, device model, new EPT feature, or broad Linux boot
work belongs in the first runtime step.

## Risk Split

Because the previous crash was a CLOCK_WATCHDOG_TIMEOUT on CPU0, the safer plan
is to split runtime into two phases:

- BOOTFAST-3A: VMXON/VMXOFF only.
- BOOTFAST-3B: VMCS setup plus one VMLAUNCH to one HLT.

BOOTFAST-3A gives a checkpoint for CR4/VMXON cleanup and confirms the machine
can enter and leave VMX operation through the new lifecycle before any guest
entry exists.

## Required Safety Gates

- service must be absent before starting
- no driver copy to `C:\APPEXTest\appexhyper.sys`
- no runtime test until explicitly authorized
- no VMRESUME in BOOTFAST-3
- no Android in BOOTFAST-3
- post-run minidump check required
