# BOOTFAST-5E2-SAFE-RUNTIME-PLAN

## Status: PLAN — No runtime executed yet

Date: 2026-07-08

---

## Prerequisites Before Any Runtime Execution

1. [ ] BOOTFAST-5E2-OSS-VMCS-ALLOC-DESIGN1 implemented fully offline
2. [ ] All offline tests PASS (test_appex_5e_current_runtime_blocked_offline, test_appex_5e2_oss_vmcs_alloc_design_offline)
3. [ ] Code review of new 5E2 implementation
4. [ ] Stack analysis confirms < 256 bytes stack for dispatch + runtime
5. [ ] HyperPlatform upstream untouched (source audit PASS)
6. [ ] No VMX instructions in unsafe context

## Runtime Execution Order

### Phase 1: Build and Verify (no driver load)
1. Build appexhyper.sys with 5E2 code
2. Verify build-identity matches
3. Hash manifest
4. Deploy hardstop check

### Phase 2: IOCTL 0x904 Build Identity
1. Load appexhyper.sys
2. Call IOCTL 0x904 (build identity)
3. Verify result matches expected hash
4. **Do NOT call 0x903** (still FAIL-BLOCKED)

### Phase 3: IOCTL 0x905 First Call
1. Call IOCTL 0x905 with Version=1, RequestedCycles=1
2. Expect: Blocked=0, Phase=3, ErrorStage=0
3. Verify: VMCS allocated, revision written, abort checked
4. Verify: Cleanup done
5. Verify: No VMPTRLD, no VMLAUNCH

### Phase 4: Full Integration (future)
1. VMPTRLD integration
2. VMREAD/VMWRITE for VMCS configuration
3. VMLAUNCH with known-good guest
4. VM-exit handling

## Prohibited Actions

- Do NOT call IOCTL 0x903 (FAIL-BLOCKED)
- Do NOT call VMPTRLD, VMREAD, VMWRITE, VMLAUNCH, VMRESUME in Phase 3
- Do NOT skip offline tests
- Do NOT load untested binary
- Do NOT modify HyperPlatform upstream

## Rollback Plan

If any runtime test crashes:
1. Delete service: sc.exe delete APPEXHyper
2. Remove driver: del C:\APPEXTest\appexhyper.sys
3. Re-block IOCTL 0x905
4. Document crash
5. Return to design phase
