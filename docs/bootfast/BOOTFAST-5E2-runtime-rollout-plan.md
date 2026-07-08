# BOOTFAST-5E2-RUNTIME-ROLLOUT-PLAN

## Status: PLAN — Scaffold implemented, runtime rollout deferred to next phase

Date: 2026-07-08

---

## Prerequisite Gates (all must PASS before any runtime)

| Gate | Status | Check |
|------|--------|-------|
| Build PASS | ✅ | build_driver.bat 0 errors |
| Deploy hardstop PASS | ✅ | No copy to C:\APPEXTest |
| Stack audit PASS | ✅ | <256 bytes all paths |
| Offline tests PASS | ✅ | 9/9 tests pass |
| 0x903 FAIL-BLOCKED | ✅ | Dispatch returns blocked |
| 0x905 HARD-BLOCKED | ✅ | Dispatch returns blocked (this phase) |
| No VMPTRLD/VMREAD/VMWRITE/VMLAUNCH | ✅ | All counters = 0 |
| Upstream HyperPlatform intact | ✅ | No modifications |
| Source audit PASS | ✅ | No runtime executed |
| 0x8F3/0x8F5 blocked | ✅ | Not defined |
| 0x8F2/0x8F4 hard-blocked | ✅ | Legacy guard |
| 3B2/3C blocked | ✅ | Legacy guard |
| 5.4 loop blocked | ✅ | Gates default 0 |

## Rollout Phases

### Phase 1: Scaffold (THIS PHASE) ✅ Complete
- Create header, implementation, IOCTL 0x905
- Blocked by default — no VMX operations
- Build + offline tests only
- Stack audit

### Phase 2: Context + Region Allocation (future)
- Enable `Appex5e2VmcsAllocShape` — allocates context, VMXON region, VMCS region
- No VMXON execution yet
- Validates region allocation, VA/PA capture, revision ID write
- Cleanup validation
- Tests: offline only, no IOCTL call

### Phase 3: Safe VMXON/VMXOFF (future)
- Add `__vmx_on()` after CR4.VMXE set
- Add `__vmx_off()` in cleanup path
- CPU0-only, single-threaded
- Tests: offline + runtime on test machine
- Must verify cleanup after error

### Phase 4: VMPTRLD + VMCS Setup (future)
- Add VMPTRLD after VMCS revision write
- Add VMCLEAR in cleanup
- Add VMREAD/VMWRITE for VMCS field verification
- Tests: verify VMCS reads match expectations

### Phase 5: VMLAUNCH with Known-Good Guest (future)
- Full VM entry with minimal guest
- VM-exit handling via VMXOFF fallback
- Tests: runtime VM launch + exit

### Phase 6: Production Integration (future)
- Multi-CPU support
- EPT setup
- Full guest payload support
- Replace all legacy 0x903 references

## What Is Prohibited This Phase

- IOCTL 0x903 execution
- IOCTL 0x905 execution
- VMXON/VMXOFF
- VMPTRLD/VMCLEAR
- VMREAD/VMWRITE
- VMLAUNCH/VMRESUME
- Driver load (except for build identity IOCTL 0x904)
- Service creation
- Copy to C:\APPEXTest
