# BOOTFAST-3B2 - Readback Freeze Forensic 1

Status: FAIL / BLOCKED for `BOOTFAST-3B2-VMCS-READBACK1-ABI-FIX1`.

Date: 2026-07-07

## Summary

`BOOTFAST-3B2-READBACK-FREEZE-CONTAINMENT1` passed containment: the
APPEXHyper service remains deleted, and the loadable driver path is absent.

The failed phase was `BOOTFAST-3B2-VMCS-READBACK1-ABI-FIX1`. The machine
experienced a total hard freeze during the VMCS READBACK attempt and required a
manual forced reboot. No retry is authorized.

This pass performed offline forensics only. No driver was loaded, no service was
created, no build/sign/runtime/test was executed, and no VMX instruction was
executed by this forensic pass.

## Safe State

Administrative context:

- `net session` succeeded.

Repository:

- Branch: `safety/5.4-redesign-baseline`
- HEAD: `5e3032d BOOTFAST-3B2-AUDIT1: fix ABI layout and audit VMCS guest state`
- Initial working tree: dirty, with READBACK runtime changes already present.

Driver/service containment:

- `sc.exe query APPEXHyper` returned `1060`.
- `C:\APPEXTest\appexhyper.sys` does not exist.
- `C:\APPEXTest\appexhyper.sys.BROKEN_AFTER_READBACK_FREEZE` exists.

Forensics folder analyzed:

`C:\APPEXTest\forensics\BOOTFAST-3B2-READBACK-FREEZE`

## Logs And Dumps Analyzed

Files reviewed:

- `minidump_list.txt`
- `memory_dmp_list.txt`
- `system_events_last120.txt`
- `application_events_last120.txt`
- copied minidumps present in the folder

Observed minidumps:

- `070726-7656-01.dmp` - `2026-07-07 00:25:14`
- `070726-7343-01.dmp` - `2026-07-07 03:27:44`
- `070726-7171-01.dmp` - `2026-07-07 03:56:50`
- `070726-7406-01.dmp` - `2026-07-07 06:04:35`
- `070726-7687-01.dmp` - `2026-07-07 07:30:18`

The relevant reboot event is later:

- System `Kernel-Power` event ID `41` at `2026-07-07T19:03:02.0380000Z`

No minidump newer than `2026-07-07 07:30:18` was present. Therefore the
READBACK freeze appears to have produced no usable minidump.

`C:\Windows\MEMORY.DMP` was not found.

WinDbg/cdb analysis was not applicable for the READBACK freeze because no new
post-freeze dump was present.

## Relevant Events

System log:

- `Kernel-Power` event ID `41` at `2026-07-07T19:03:02.0380000Z`: system
  rebooted without clean shutdown. This matches a hard hang or forced power
  reset.
- `volmgr` event ID `161` at `2026-07-07T19:03:01.8440000Z`: dump file
  creation failed. This explains why the freeze did not leave a new dump.
- `WHEA-Logger` event ID `17` at `2026-07-07T19:03:10.1390000Z` and
  `2026-07-07T19:03:10.1460000Z`: corrected PCI Express Legacy Endpoint
  hardware errors after reboot.
- `Service Control Manager` event ID `7040` at `2026-07-07T19:06:40.8290000Z`:
  APPEXHyper startup type changed from demand start to disabled during
  containment.
- No System `BugCheck` event was found in the collected last 120 events.
- No Display/GPU reset event was found in the collected last 120 events.
- No APPEXHyper load/start event was found in the collected post-reboot window;
  APPEXHyper appears only in the containment `7040` event.

Application log:

- No APPEXHyper crash signature was found.
- No application event explains the kernel hard freeze.

## Dirty READBACK Code Audit

The READBACK runtime changes introduce:

- IOCTL `0x8F3`:
  `IOCTL_APPEX_BOOTFAST_3B2_VMCS_READBACK`.
- New globals:
  `g_Bootfast3b2AllowVmcsReadback` and
  `g_Bootfast3b2HardBlockVmcsReadback`.
- New runtime handler:
  `AppexBootfast3b2RunVmcsWriteReadbackOnce`.
- New output ABI:
  `APPEX_BOOTFAST_3B2_VMCS_READBACK_RESULT`.
- New test paths that include `--enabled-once`.

Important audit findings:

- The READBACK path is not offline. With the `enableOnce` input, it flips the
  allow gate and executes real `VMXON`, `VMCLEAR`, `VMPTRLD`, many `VMWRITE`s,
  many `VMREAD`s, and `VMXOFF`.
- The path records `AffinityPinned` as whether the current CPU is zero, but it
  does not set CPU affinity or reject non-CPU0 execution.
- The path requires `PASSIVE_LEVEL`, but it does not otherwise control CPU
  migration before the VMXON/VMPTRLD/VMREAD sequence.
- The local field loop writes 59 VMCS fields and reads each back. This is under
  the kernel result capacity of 96 fields, so a kernel `Fields[]` overflow is
  not supported by the static audit.
- The runtime user test defines a different result layout from the kernel
  shared header: its `READBACK_FIELD` lacks the kernel `Reserved` slot and uses
  `Fields[128]`. This is a user-mode decoding/ABI risk, but it does not by
  itself prove kernel output overflow because the user buffer is larger than the
  kernel result.
- The shared header comments contain stale offsets for
  `FirstMismatchEncoding` and `Reserved0`; the ABI test expects the actual
  `pack(4)` offsets. This is documentation drift and should be cleaned before
  any future ABI work.
- The VMX wrapper `AppexRefVmxon` only wraps `__vmx_on`; it does not set CR4
  VMXE, pin affinity, or otherwise enforce per-CPU VMX lifecycle rules.
- `VmxonAttempted`, `VmclearAttempted`, `VmclearSucceeded`,
  `VmptrldAttempted`, and `VmptrldSucceeded` are not consistently populated
  before/after the corresponding operations, reducing forensic value.
- No accidental `VMLAUNCH` or `VMRESUME` call was found in the new READBACK
  source. The risk is VMXON/VMCS/VMREAD runtime, not VM-entry.

## Risk Classification

H1 - freeze caused by VMREAD of invalid/reserved VMCS field.

- Evidence for: the path reads many fields immediately after many writes, and
  there is no runtime dump to disprove a VMREAD-related CPU hang.
- Evidence against: the field encodings are named VMCS fields from the local
  reference header; no obviously bogus encoding was identified.
- Confidence: medium.
- Recommended action: do not retry the broad READBACK loop; if readback is ever
  reintroduced, use a 3-field allowlisted READBACK2 plan only.

H2 - freeze caused by buffer/struct overflow in READBACK result.

- Evidence for: user-mode runtime test has a divergent struct layout.
- Evidence against: kernel result capacity is 96 fields, the loop has 59
  fields, and the IOCTL output buffer check requires the kernel result size.
- Confidence: low to medium.
- Recommended action: quarantine runtime code and later replace user test with
  the shared header only.

H3 - freeze caused by loop/FieldCount bug.

- Evidence for: loop limit uses `i < 128` while the kernel result only has 96
  fields, creating a latent overflow if the local field list grows.
- Evidence against: current local field list is 59 fields.
- Confidence: low for this freeze, medium as latent risk.
- Recommended action: any future code must loop on
  `APPEX_BOOTFAST_3B2_READBACK_MAX_FIELDS`, static assert the field count, and
  reject overflow before VMXON.

H4 - freeze caused by VMXON/VMCS cleanup incomplete.

- Evidence for: VMXON was performed in a complex path with no CPU affinity
  enforcement; a hard hang with no dump is consistent with VMX lifecycle failure
  or CPU-state corruption.
- Evidence against: cleanup path attempts VMCLEAR and VMXOFF when state flags
  are set.
- Confidence: medium to high.
- Recommended action: revert/quarantine 0x8F3 runtime and do offline design
  before any future VMXON.

H5 - freeze caused by CPU affinity/IRQL.

- Evidence for: only PASSIVE_LEVEL is checked; the code does not pin execution
  to CPU0 and does not prevent migration across a per-CPU VMXON/VMPTRLD/VMREAD
  sequence.
- Evidence against: IRQL itself was checked for PASSIVE_LEVEL.
- Confidence: medium to high.
- Recommended action: future VMX runtime must use a proven CPU pinning/per-CPU
  state pattern before VMXON and restore affinity on every exit.

H6 - freeze caused by old driver/service residual.

- Evidence for: `C:\APPEXTest\appexhyper.sys` existed before containment, and
  APPEXHyper service existed in stopped state.
- Evidence against: containment showed final 1060 and renamed the loadable sys;
  no APPEXHyper load/start event was found in the post-reboot event window.
- Confidence: low to medium.
- Recommended action: keep service deleted and loadable path absent until after
  forensic closeout.

H7 - freeze caused by GPU/display/energy.

- Evidence for: WHEA corrected PCIe errors appeared after reboot.
- Evidence against: no display reset event was found; Kernel-Power 41 plus
  failed dump creation is generic and does not identify GPU/energy as root
  cause.
- Confidence: low.
- Recommended action: note WHEA as background signal, but do not treat it as
  primary without recurrence independent of APPEX runtime.

H8 - freeze indeterminate without dump.

- Evidence for: no new minidump and no MEMORY.DMP; `volmgr 161` says dump
  creation failed.
- Evidence against: code audit provides plausible VMX/CPU causes.
- Confidence: high that final root cause is not provable from current evidence.
- Recommended action: classify as hard hang without dump, and block runtime
  until READBACK is removed or redesigned.

## Technical Decision

Decision: Option A.

Revert or quarantine all READBACK runtime `0x8F3` code and keep only forensic
documentation for this failure. Do not commit READBACK runtime code.

Option B is acceptable only as an intermediate local safety patch if the code
must temporarily stay in the tree, but the preferred immediate action is Option
A because no dump exists and the dirty code contains real VMXON/VMREAD runtime
risk.

Option C may be planned later as a separate READBACK2 design, but it must not be
executed now.

Option D remains the strategic direction if READBACK is abandoned: use a
known-good minimal VMCS strategy from HyperPlatform/hvpp-style patterns and
avoid broad VMREAD diagnostics.

## Files To Revert Or Quarantine

READBACK runtime files/changes to quarantine:

- `driver/appexhyper/appex_bootfast_3b2_vmcs_readback.c`
- `driver/appexhyper/inc/appex_bootfast_3b2_readback_result.h`
- `tests/native-backend/test_bootfast3b2_readback_abi_layout.cpp`
- `tests/native-backend/test_bootfast3b2_vmcs_readback.cpp`
- `driver/appexhyper/build_driver.bat` additions for
  `appex_bootfast_3b2_vmcs_readback.obj`
- `driver/appexhyper/driver.c` IOCTL `0x8F3` dispatch block
- `driver/appexhyper/inc/appex_bootfast_vmx.h` READBACK include/prototype
- `driver/appexhyper/inc/appexhyper.h` IOCTL `0x8F3` define

Non-READBACK dirty guest-state edits should be reviewed separately and not
treated as validated by this failure:

- TSS access rights changes from `0x89` to `0x8B`
- guest PAT fixed value change

## Next Action

Keep APPEXHyper contained. Do not retry READBACK. Do not load the driver.

Next recommended action:

1. Apply the READBACK quarantine/revert plan offline.
2. Preserve these forensic docs.
3. Re-open VMX work only after the tree no longer exposes IOCTL `0x8F3`
   runtime READBACK.
