# Fase 4.7E — Final Pre-Launch VMCS With EPT Enabled No-Launch

## Goal
Prepare and validate the final VMCS for the first clean `VMLAUNCH`, with EPT correctly enabled in controls, EPTP loaded, and safe guest code prepared — without ever executing `VMLAUNCH`, `VMRESUME`, or guest code.

## Why This Comes After 4.7D

- **4.7A** proved VMXON/VMXOFF works with CR4 save/restore.
- **4.7B** proved VMCLEAR/VMPTRLD/VMWRITE/VMREAD on 7 safe fields.
- **4.7C** proved full VMCS setup (controls, host state, guest state) via VMWRITE/VMREAD.
- **4.7D** proved EPTP write/readback and INVEPT smoke.
- **4.7E** builds the **final pre-launch VMCS** with EPT enabled in secondary controls, a real 4-level EPT page table mapping guest code into a separate backing page, and validates the entire VMCS structure — still without launching.

## INVEPT Unsupported

`IA32_VMX_EPT_VPID_CAP` bit 1 (INVEPT) = **0** on this CPU.

INVEPT absence does **not** block the first VMLAUNCH because:
- EPT is constructed once (static) before any VMLAUNCH.
- EPT is not modified during runtime.
- INVEPT is only required if EPT mappings change after VMLAUNCH (dynamic updates).
- A static pre-launch EPT does not need INVEPT.

Documented here as a safe degraded mode.

## Files Changed/Added

| File | Change |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | Added `IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH` (0x840), `APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT` struct, 25 failure bits, 5 flags |
| `driver/appexhyper/inc/appex_final_prelaunch_vmcs_ept.h` | New — declares `AppexFinalPrelaunchVmcsEptNoLaunch` |
| `driver/appexhyper/appex_final_prelaunch_vmcs_ept.c` | New — full implementation (EPT builder + VMCS assembly + validation + cleanup) |
| `driver/appexhyper/driver.c` | Include, forward decl, wrapper with vCPU audit, IOCTL dispatch case |
| `driver/appexhyper/build_driver.bat` | Added compile/link for `appex_final_prelaunch_vmcs_ept.c` |
| `driver/appexhyper/appexhyper.vcxproj` | Added new .c/.h files |
| `tests/native-backend/final_prelaunch_vmcs_ept_no_launch_test.cpp` | New — full test with 20 subtests |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Added new IOCTL with small/zero buffer audit only |

## New IOCTL

```
IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH = 0x840
METHOD_BUFFERED, FILE_ANY_ACCESS
```

## New Struct — `APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT`

- Size, Version
- RuntimeExecuted=0, VmlaunchExecuted=0, VmresumeExecuted=0
- VMXON/VMCLEAR/VMPTRLD/FinalVMCLEAR/VMXOFF executed/succeeded
- FullVmcsWritten, FullVmcsValidated
- EptSupported, EptEnabledInControls, ActivateSecondaryControls
- EptpWritten, EptpReadback, EptpValue
- GuestBackingAllocated, GuestCodePrepared
- GuestRip, GuestPhysicalAddress, GuestHostBackingPa
- EptMapsGuestCode, GuestCodeIsNotEptTable
- VmwriteCount, VmreadCount, VmInstructionError
- TargetCpu, Cr4Original, Cr4WithVmxe, Cr4Restored
- VmcsRevisionId, VmxonRegionPa, VmcsRegionPa
- FailureMask, Flags

## Final Controls

| Control | Value | Purpose |
|---|---|---|
| Pin-based | 0x09 (EXT_INT_EXITING \| NMI_EXITING) | Trap external interrupts and NMIs |
| Primary proc | 0xC0 (activate secondary \| HLT exiting) | Enable secondary + HLT VMEXIT |
| Secondary proc | 0x02 (enable EPT) | **EPT enabled** |
| VM-exit | 0x200 (host addr space size) | Long mode host |
| VM-entry | 0x200 (guest addr space size) | Long mode guest |
| Exception bitmap | 0x0 | No exception intercepts |
| Link pointer | 0xFFFFFFFFFFFFFFFF | "None" |

## EPT Enabled Status

- EPT supported by CPU: **1** (IA32_VMX_EPT_VPID_CAP bit 0)
- Activate secondary controls (primary bit 6): **1**
- Enable EPT (secondary bit 1): **1**
- EPT page walk length: 4 (PML4 → PDPT → PD → PT)
- EPT memory type: WB (6)
- AD flags: enabled

## EPTP

```
EPTP = PML4_PA | (3<<3) | (6<<0) | (1<<6)
```
Written to VMCS field 0x2C00 and read back for validation.

## Guest Backing Memory

A separate 4KB page is allocated from non-paged pool **solely** for guest code. It is **not** one of the EPT table pages (PML4, PDPT, PD, PT).

## Guest Code Mapping

The EPT is built as a 4-level identity map:

- PML4[0] → PDPT PA (R/W/X)
- PDPT[0] → PD PA (R/W/X)
- PD[0] → PT PA (R/W/X)
- PT[0] → **guest backing page PA** (R/W/X)

Guest code (`CPUID; HLT` = bytes `0x0F 0xA2 0xF4`) is copied to the backing page at offset 0.

- Guest RIP = `0` (GPA 0)
- GuestPhysicalAddress = `0`
- GuestHostBackingPa = HPA of the backing page
- EPT maps GPA 0 → backing HPA: validated
- Backing page is NOT an EPT table page: validated

## VMCS Validation

The entire VMCS is assembled and read back:

- 7 control fields (pin, primary, secondary, exit, entry, exception bitmap, link)
- 21 host state fields
- 42 guest state fields
- EPTP field
- Write count: all VMWRITES succeed
- Read count: all VMREADS succeed
- Value mismatch: each VMREAD value matches VMWRITE value

## Test Results

### 13 Regression Tests (all PASS)

| Test | Result |
|---|---|
| `ioctl_buffer_audit_test.exe` | PASS (exit 0) |
| `vcpu_state_no_launch_test.exe` | PASS (exit 0) |
| `vmcs_plan_no_launch_test.exe` | PASS (exit 0) |
| `vmexit_path_no_launch_test.exe` | PASS (exit 0) |
| `stage0_clean_dry_run_no_launch_test.exe` | PASS (exit 0) |
| `aehd_import_model_no_launch_test.exe` | PASS (exit 0) |
| `cpuid_msr_model_no_launch_test.exe` | PASS (exit 0) |
| `guest_memory_ept_model_no_launch_test.exe` | PASS (exit 0) |
| `ept_build_dry_run_no_launch_test.exe` | PASS (exit 0) |
| `vmxon_smoke_no_launch_test.exe` | PASS (exit 0) |
| `vmcs_smoke_no_launch_test.exe` | PASS (exit 0) |
| `full_vmcs_setup_smoke_no_launch_test.exe` | PASS (exit 0) |
| `eptp_invept_smoke_no_launch_test.exe` | PASS (exit 0) |

### Final Pre-Launch VMCS EPT Test — **PASS** (exit 0)

| Check | Value | Status |
|---|---|---|
| VmxonSucceeded | 1 | PASS |
| VmclearSucceeded | 1 | PASS |
| VmptrldSucceeded | 1 | PASS |
| FinalVmclearSucceeded | 1 | PASS |
| VmxoffSucceeded | 1 | PASS |
| FullVmcsWritten | 1 | PASS |
| FullVmcsValidated | 1 | PASS |
| EptSupported | 1 | PASS |
| EptEnabledInControls | 1 | PASS |
| ActivateSecondaryControls | 1 | PASS |
| EptpWritten | 1 | PASS |
| EptpReadback == EptpValue | 0x34CDDE05E == 0x34CDDE05E | PASS |
| GuestBackingAllocated | 1 | PASS |
| GuestCodePrepared | 1 | PASS |
| GuestRip | 0x0 | PASS |
| GuestPhysicalAddress (GPA) | 0x0 | PASS |
| GuestHostBackingPa | 0x3656E6000 | PASS |
| EptMapsGuestCode | 1 | PASS |
| GuestCodeIsNotEptTable | 1 | PASS |
| VmwriteCount | 71 | PASS |
| VmreadCount | 71 | PASS |
| VmInstructionError | 0 | PASS |
| VmlaunchExecuted | 0 | PASS |
| VmresumeExecuted | 0 | PASS |
| FailureMask | 0x0 | PASS |
| Cr4Restored == Cr4Original | 0xB50EF8 == 0xB50EF8 | PASS |
| VmcsRevisionId | 19 (0x13) | PASS |
| AnyVmxOnAfter | 0 | PASS |
| AnyLaunchedAfter | 0 | PASS |
| Flags | 0x37 (NO_RUNTIME\|NO_LAUNCH\|NO_RESUME\|EPT_ENABLED\|PRELAUNCH_PASS) | PASS |

### Build/Sign/Hash

- **Build size (unsigned)**: 113.152 bytes
- **Build size (signed)**: 114.592 bytes
- **Timestamp**: 2026-06-22 19:16
- **SHA256 (unsigned)**: `2164FCAA50D156FD4859513141161DB2F199C46BA0B7E8F5BD4E27EC6FCAB396`
- **SHA256 (signed)**: `1FFF4D520FB5F9A2B55EEA399F824ABDE046232A44AAD949540A27DB5A36B032`

### PDB/MAP

- `C:\APPEXTest\symbols\appexhyper.pdb` — copied
- `C:\APPEXTest\symbols\appexhyper.map` — copied

### Final Service Status

- **APPEXHyper**: STOPPED
- **StartType**: DEMAND_START

## Explicit Confirmation

- **No VMLAUNCH executed.**
- **No VMRESUME executed.**
- **No guest code executed.**
- **No Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 executed.**

## Risks and Rollback

- INVEPT not available (bit 1 of IA32_VMX_EPT_VPID_CAP = 0). The first static VMLAUNCH will work without INVEPT because EPT is built once before launch and not modified at runtime. If EPT needs dynamic updates post-launch in the future, INVEPT will be required on a different CPU.
- The EPT page tables and guest backing memory are allocated separately — verified not to alias.
- Rollback: revert `appex_final_prelaunch_vmcs_ept.c`, remove IOCTL case from `driver.c`, revert `appexhyper.h`, revert `build_driver.bat`.

## Next Step (Safe)

**Phase 4.8**: First VMLAUNCH with the final VMCS prepared here. The guest code (`CPUID; HLT`) at GPA 0 mapped via EPT will execute, causing a VMEXIT that must be handled by the existing VM-exit path. Requires ensuring HOST_RIP points to a valid VM-exit handler.
