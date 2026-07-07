# BOOTFAST-3B2 Runtime Checklist — VMLAUNCH 1-HLT

## Pre-Runtime (Offline)

### Source Audit
- [ ] git grep for VMX instructions in new runtime files: zero matches
- [ ] git grep for DeviceIoControl/CreateFile in test offline: zero matches
- [ ] Guest contract header and source have no VMX instructions
- [ ] VMCS plan header and source have no VMX instructions
- [ ] Test file does not contain --enabled-once or runtime path

### Safety Contracts
- [ ] Guest memory contract: `AppexBootfastGuestBuild1HltMemoryContractOffline()` must PASS
- [ ] Guest state contract: `AppexBootfastGuestBuildFlatProtectedModeContractOffline()` must PASS
- [ ] GDT plan: `AppexBootfast3b2BuildGdtPlanOffline()` must PASS (Gdt->Valid == 1)
- [ ] TSS plan: `AppexBootfast3b2BuildTssPlanOffline()` must PASS (Tss->Valid == 1)
- [ ] Control plan: `AppexBootfast3b2BuildControlPlanOffline()` must PASS (Controls->Valid == 1)
- [ ] VMCS field plan: `AppexBootfast3b2BuildVmcsFieldPlanOffline()` must PASS
- [ ] `AppexBootfast3b2IsSafeForVmlaunchOffline()` returns TRUE
- [ ] ValidateNoHostVaRipRsp: must be TRUE
- [ ] ValidateNoBlindHostStateReuse: must be TRUE
- [ ] ValidateProtectedModeFlatGuestOffline: must be TRUE

### Build
- [ ] Driver build: `build_driver.bat` executes without errors
- [ ] Test compile: `cl /EHsc test_*.cpp` without errors
- [ ] Test --full PASS (70+ checks)
- [ ] No .sys copied to C:\APPEXTest
- [ ] No signing

## Runtime Preparation

### Environment Check
- [ ] `sc.exe query APPEXHyper` returns 1060 (service does not exist)
- [ ] `C:\APPEXTest\appexhyper.sys` does not exist
- [ ] `C:\Windows\Minidump` checked — no unexpected recent dumps
- [ ] `C:\Windows\MEMORY.DMP` does not exist
- [ ] Test Signing mode confirmed ON (bcdedit /set testsigning on)
- [ ] PC rebooted if test signing was just enabled
- [ ] Admin console confirmed: `whoami /groups | findstr S-1-5-32-544`

### Driver Signing + Copy
- [ ] Sign `appexhyper.sys` with test certificate
- [ ] Copy signed .sys to `C:\APPEXTest\`
- [ ] Confirm `C:\APPEXTest\appexhyper.sys` exists

### Service + Load
- [ ] Create service: `sc.exe create APPEXHyper type= kernel binPath= C:\APPEXTest\appexhyper.sys`
- [ ] Verify: `sc.exe query APPEXHyper` shows STOPPED
- [ ] **BLOCKED test first**: run `test_bootfast3b2_vmcs_preflight_offline.exe --safe-for-vmlaunch` must PASS
- [ ] **BLOCKED test**: run `test_bootfast3b2_vmcs_preflight_offline.exe --full` must PASS
- [ ] Start service: `sc.exe start APPEXHyper`
- [ ] Verify: `sc.exe query APPEXHyper` shows RUNNING

## Runtime Execution

### Blocked-first Test (No Enabled)
- [ ] Run test with `--blocked` mode (no enable flags): must return ACCESS_DENIED
- [ ] Verify no VMXON/VMLAUNCH was executed

### Enabled One-Shot VMLAUNCH
- [ ] Pin thread to CPU0: `SetThreadAffinityMask(GetCurrentThread(), 1)`
- [ ] Send IOCTL with EnableOnce + AcknowledgeRisk + all require flags
- [ ] Verify result:
  - VmxonAttempted == 1, VmxonSucceeded == 1
  - VmclearAttempted/Succeeded == 1
  - VmptrldAttempted/Succeeded == 1
  - VmwriteAttempted > 0, VmwriteSucceeded == VmwriteAttempted
  - VmlaunchAttempted == 1, VmlaunchSucceeded == 1
  - VmexitObserved == 1, VmexitReason == 12 (HLT)
  - HltExitObserved == 1
  - VmresumeAttempted == 0
  - VmxoffAttempted == 1, VmxoffSucceeded == 1
  - CleanupCompleted == 1, ResourcesFreed == 1
  - GuestRip, GuestRsp populated
  - GateFinal == 0, HardBlockFinal == 1

### Post-State Test
- [ ] Run test again with no enable flags: must return ACCESS_DENIED
- [ ] Confirm gate is closed and hardblock is active

## Cleanup

### Service Removal
- [ ] `sc.exe stop APPEXHyper`
- [ ] `sc.exe delete APPEXHyper`
- [ ] `sc.exe query APPEXHyper` returns 1060

### Driver File Removal
- [ ] Delete `C:\APPEXTest\appexhyper.sys`
- [ ] Rename to `.BROKEN_*` marker if preserving for forensics

### Environment Reset
- [ ] `bcdedit /set testsigning off` (optional)
- [ ] Reboot if test signing was disabled

## Failure Handling

### If VMLAUNCH Fails (VMFail)
- [ ] Read VM_INSTRUCTION_ERROR from result
- [ ] Document error code
- [ ] Do NOT retry
- [ ] Do NOT attempt VMRESUME
- [ ] Clean up: VMXOFF, restore CR4, free memory
- [ ] Remove service and driver
- [ ] Mark BOOTFAST-3B2 as FAIL/BLOCKED
- [ ] Create forensics folder
- [ ] Collect minidump if BSOD

### If Freeze/BSOD Occurs
- [ ] Hard power cycle if needed
- [ ] Collect minidump from C:\Windows\Minidump
- [ ] Collect MEMORY.DMP if present
- [ ] Enter containment: rename .sys, delete service, block retry
- [ ] Analyze dump with cdb/WinDbg
- [ ] Do NOT retry until root cause is understood and fixed

## PASS Criteria for BOOTFAST-3B2 Runtime

- VMLAUNCH succeeded
- HLT VMEXIT observed with reason 12
- GuestRip/GuestRsp point into guest memory (not host VA)
- VMRESUME = 0
- VMXOFF succeeded
- Cleanup completed
- Service removed
- No BSOD/freeze

## BLOCKED Criteria

- Gate closed or hardblock active
- Any validation contract returns FALSE
- Capability check fails (e.g., HLT_EXITING not allowed)

## FAIL Criteria

- VMLAUNCH failed (VMFail)
- Unexpected VMEXIT reason
- VMXOFF failed
- Cleanup incomplete
- BSOD or freeze
- Host VA used as guest RIP/RSP
- Host state reused for guest state
