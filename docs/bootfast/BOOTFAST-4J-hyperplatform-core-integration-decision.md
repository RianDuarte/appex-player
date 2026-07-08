# BOOTFAST-4J: HyperPlatform Core Integration Decision

## Objective
Decide the next integration step after completing all BOOTFAST-4 phases.

## BOOTFAST-4 Completed Phases

| Phase | Status | Description |
|---|---|---|
| 4A | SKIPPED | (reserved) |
| 4B | ✅ PASS | HyperPlatform upstream import |
| 4C | ✅ PASS | Pure build of upstream |
| 4D | ✅ PASS | VMX flow analysis |
| 4E | ✅ PASS | Adapter scaffold |
| 4F | ✅ PASS | Link study |
| 4G | ✅ PASS | Definitions-only subset |
| 4H | ✅ PASS | Helper audit |
| 4I | ✅ PASS | APPEX-owned metadata helpers |

## Current State
- RuntimeLinked=0
- RuntimeEnabled=0
- CanCallVmxon=0
- Upstream unmodified
- All offline tests PASS
- No driver loaded since BOOTFAST-3

## Options for Next Phase

### Option 1: Begin Controlled Runtime (BOOTFAST-5)
- Start building a controlled, gated runtime environment
- First VMXON/VMXOFF test (no guest)
- Requires driver load with test signing
- High risk — must have safety gates

**Criteria to proceed:**
- Test signing enabled (`bcdedit /set testsigning on`)
- Hyper-V / HVCI / Credential Guard disabled
- Dedicated test system or VM
- RuntimeEnabled gate in code (must be set explicitly)
- VMLAUNCH still blocked

### Option 2: Integrate Non-Runtime Upstream Objects (BOOTFAST-4K)
- Link safe HyperPlatform .obj files (e.g., `ia32_type.h` definitions only)
- Compile `util.cpp` subset without asm.h
- Still no VMXON

**Challenges:**
- `util.cpp` includes `asm.h` — separating safe functions requires heavy ifdefs
- Symbol conflicts with APPEX `appex_ref_*.h` constants
- Minimal benefit for high effort

### Option 3: Cross-Engine HVPP Study (BOOTFAST-B1)
- Study hvpp as Plan B engine
- Compare with HyperPlatform approach
- Still no runtime

### Option 4: Pause Integration, Focus on Other APPEX Areas
- Return to APPEX core development
- Resume HyperPlatform integration when runtime is needed

## Recommendation

**Option 1** — Begin planning for controlled runtime (BOOTFAST-5).

The BOOTFAST-4 series has established:
1. Upstream understanding ✅
2. Build system ✅
3. Flow mapping ✅
4. Adapter layer ✅
5. Safe definitions ✅
6. Metadata helpers ✅

The next natural step is to begin controlled VMXON/VMXOFF testing, still gated with RuntimeEnabled=0 and no VMLAUNCH.

## Prerequisites for BOOTFAST-5
1. [ ] Test signing confirmed available
2. [ ] HVCI/VBS disabled or VM available
3. [ ] RuntimeEnabled gate code in place
4. [ ] Driver load infrastructure (sc.exe create / start)
5. [ ] System restore point or recovery plan
6. [ ] Documented rollback procedure
