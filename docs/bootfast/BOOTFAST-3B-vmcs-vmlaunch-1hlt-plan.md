# BOOTFAST-3B VMCS + VMLAUNCH 1 HLT Plan

Status: PLAN

BOOTFAST-3B must wait until BOOTFAST-3A succeeds. It should not be attempted
while 3A is blocked by driver signing or has not proven VMXON/VMXOFF cleanup.

## Scope

- use the BOOTFAST lifecycle path
- CPU0 only
- PASSIVE_LEVEL only
- prepare VMXON region
- prepare one VMCS region
- set minimal host state
- set minimal guest state for one HLT
- execute one VMLAUNCH
- observe one HLT VM-exit
- VMXOFF
- cleanup
- close gate and restore hardblock

## Out Of Scope

- VMRESUME
- Android boot
- Linux boot
- device model
- EPT expansion
- VM-exit loop
- multi-CPU
- guest shared-memory protocol

## Required Preconditions

- BOOTFAST-3A PASS with no new minidump
- APPEXHyper absent before the phase
- `C:\APPEXTest\appexhyper.sys` absent before the phase
- signed/loadable driver workflow understood
- emergency disable/check scripts verified

## Stop Conditions

- service start failure
- any VMXON failure not followed by safe cleanup
- any unexpected VM-exit before VMLAUNCH plan is complete
- any BSOD, freeze, watchdog, or new minidump
