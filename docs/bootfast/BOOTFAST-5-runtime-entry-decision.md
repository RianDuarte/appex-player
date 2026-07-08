# BOOTFAST-5: Runtime Entry Decision

## Options

### Option A — BOOTFAST-5A-HYPERPLATFORM-VMXON-VMXOFF1
First controlled VMXON/VMXOFF test using HyperPlatform engine adapter.

**Scope:**
- Load APPEXHyper driver (test-signed)
- Execute VMXON + VMXOFF only
- No VMCS setup
- No VMLAUNCH
- No VMRESUME
- Gate: RuntimeEnabled hardblock (default 0), must be explicitly set
- Single CPU test (CPU0)
- Measure/validate VMXON success

**Prerequisites:**
- [ ] Test signing enabled (`bcdedit /set testsigning on`)
- [ ] HVCI/Memory Integrity OFF (or test VM)
- [ ] Hyper-V/VBS disabled
- [ ] System restore point created
- [ ] Recovery plan documented
- [ ] `sc.exe create APPEXHyper` / `sc.exe start` / `sc.exe stop` / `sc.exe delete` tested
- [ ] RuntimeEnabled gate code confirmed working
- [ ] VMLAUNCH permanently blocked in this phase

**Risks:**
- BSOD on VMXON if HVCI/Hyper-V active → MEDIUM
- System instability from incorrect VMXOFF → LOW
- Minidump analysis needed if crash → MEDIUM

**Safety:**
- Service always deleted after test
- No VMLAUNCH under any circumstances
- Manual rollback: rebooting clears VMX state

### Option B — BOOTFAST-4K-MORE-OFFLINE-INTEGRATION
Continue offline integration without any driver load.

**Scope:**
- Study linking safe HyperPlatform .obj files
- Compile `util.cpp` subset with asm.h excluded
- Add more metadata helpers

**Risk:** Low (no driver load)
**Benefit:** Marginal — most useful analysis is already done
**Concern:** `util.cpp` depends on `asm.h`; separating safe parts is heavy surgery

### Option C — Pause Hypervisor Work
Return to other APPEX Player areas (UI, apps, build system).

**Risk:** Zero
**Benefit:** Progress on other areas
**Concern:** Loses momentum on hypervisor integration

## Recommendation

**Option A** — Begin controlled VMXON/VMXOFF with strict safety gates.

Rationale:
1. BOOTFAST-4 completed all offline analysis — no more value in pure analysis
2. The adapter, bridge, subset, and metadata layers are all ready
3. VMXON/VMXOFF is the minimal trusted operation (used successfully in BOOTFAST-3A)
4. RuntimeEnabled gate prevents accidental VMLAUNCH
5. System restore + recovery plan mitigates risk

**Hard rules for Option A:**
- `RuntimeEnabled=0` is the default — must be explicitly set to 1
- `VmlaunchCallable` stays 0 throughout Option A
- No VMLAUNCH even if VMXON succeeds
- Service is created, started, stopped, and deleted in the same session
- If BSOD occurs → no retry, document, switch to Plan B (hvpp)
- Test on secondary machine or VM if available

### Fallback
If Option A fails (BSOD on VMXON due to HVCI/Hyper-V), switch to Options A with a VM, or Option C.
