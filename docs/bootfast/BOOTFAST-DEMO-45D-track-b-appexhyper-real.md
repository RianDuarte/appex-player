# BOOTFAST-DEMO-45D-TRACK-B — APPEXHyper Real Hypervisor (Safe Track)

## Current State
- APPEXHyper official clean core: validated, loadable, responding
- 6 safe IOCTLs: BUILD_IDENTITY, PING, GET_VERSION, GET_STATUS, GET_SAFETY_FLAGS, GET_BUILD_INFO
- RuntimeAllowed=0, FinalHardBlock=1
- 3+3 runtime cycles completed, 0 BSOD
- All IOCTL responses confirm: VmxEnabled=0, VmcsAllocated=0, HyperPlatformLinked=0, AndroidBootAllowed=0
- Legacy driver frozen, not compiled, not loaded

## Next Phases (Safe, No VMX Until Stable)

### Phase 1: DEVICE-CONTRACT1 (Week 1)
- Create shared header (`include/appexhyper_ioctl.h`) consumable by both kernel and user-mode
- Define all IOCTL codes and structs in shared header
- ABI validation tests (sizeof, offsets, packing)
- No driver changes, no VMX, no runtime

### Phase 2: PLAYER-DRIVER-STATUS1 (Week 1-2)
- APPEX Player calls GET_STATUS and GET_SAFETY_FLAGS
- Display driver status in UI panel
- No VMX, no runtime

### Phase 3: VMX-SCAFFOLD1 (Week 2-3) — FIRST VMX TOUCH
- Condition: DEVICE-CONTRACT1 stable and merged
- Add VMXON/VMXOFF scaffolding with ALL safety checks:
  - CR4.VMXE read and verify
  - FeatureControl MSR read
  - VMXON region allocation (aligned nonpaged)
  - VMXON success verification
  - VMXOFF on cleanup
- Still RuntimeAllowed=0, FinalHardBlock=1
- Test: VMXON + VMXOFF cycle, verify MSRs, 0 guest launch
- New IOCTL: GET_VMX_CAPABILITIES (0x910) returns VMX feature MSRs without enabling VMX

### Phase 4: VMCS-ALLOC1 (Week 3-4)
- Condition: VMX-SCAFFOLD1 stable
- VMCS region allocation
- VMREAD/VMWRITE scaffolding on dummy data
- Test: allocate, write, read back, verify
- New IOCTL: VMCS_ALLOC (0x911) — allocate per-CPU VMCS
- New IOCTL: VMCS_READBACK (0x912) — read VMCS fields for verification
- Still no VMLAUNCH, no guest

### Phase 5: VMCS-SETUP1 (Week 4-5)
- Condition: VMCS-ALLOC1 stable
- Set up minimal VMCS fields (host state only)
- Guest state minimal (HLT-based)
- VMCS validation and checksum

### Phase 6: VMLAUNCH-HLT1 (Week 5-6)
- Condition: VMCS-SETUP1 stable + demo freeze passed
- First VMLAUNCH with HLT guest
- Execute 1 instruction (HLT), VM exit, verify
- If BSOD: forensic, rollback to VMCS-SETUP1
- RuntimeAllowed=0 still, FinalHardBlock=1 still
- Only for internal validation

### Phase 7: ANDROID-REAL (After Demo, Only if All Above Stable)
- Condition: 6 phases passed, no BSOD in any
- RuntimeAllowed=1 decision (requires explicit user authorization)
- FinalHardBlock=0 decision (requires explicit user authorization)
- Android boot preparation in separate track
- NOT before demo

## Safety Rules (Hard)

| Rule | Enforcement |
|------|-------------|
| RuntimeAllowed=0 | Always returned by all current IOCTLs |
| FinalHardBlock=1 | Always returned by all current IOCTLs |
| No VMX before DEVICE-CONTRACT1 | Build will fail if VMXON appears in source |
| Each phase: build/sign/deploy/verify | Script chain must pass before runtime |
| Max 3 runtime cycles | Script auto-stops after 3 |
| If BSOD: stop, forensic | Dump preserved, service removed, sys archived |
| PDB/MAP always preserved | Build script enforces this |
| Legacy driver never compiled | No include path to legacy |

## Relationship With Track A

- Track A does NOT depend on Track B
- Track B does NOT block Track A
- APPEX Player reads driver status via IOCTL (Track B result)
- If Track B driver not loaded, Player shows "Driver: Not Available"
- If Track B driver loaded, Player shows real status
- Demo visual backend (scrcpy) is independent of driver state
- Future: replace scrcpy with real APPEXHyper backend
