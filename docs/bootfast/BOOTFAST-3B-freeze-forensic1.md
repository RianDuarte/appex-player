# BOOTFAST-3B Freeze Forensic 1

Status: PASS for offline forensic; BOOTFAST-3B remains FAIL/BLOCKED.

Date: 2026-07-07
Branch: `safety/5.4-redesign-baseline`
HEAD: `3772731`

## Safety State

No runtime was executed in this phase. The driver was not loaded, no service was created, `sc.exe start APPEXHyper` was not run, no new `appexhyper.sys` was copied to `C:\APPEXTest`, and no VMXON/VMLAUNCH/VMRESUME instruction was intentionally executed.

Containment remains active:

- `sc.exe query APPEXHyper`: service does not exist, error 1060.
- `C:\APPEXTest\appexhyper.sys`: absent as a loadable file.
- Forensic folder analyzed: `C:\APPEXTest\forensics\BOOTFAST-3B-FREEZE`.

## Inputs Analyzed

Files analyzed from the forensic folder:

- `minidump_list.txt`
- `memory_dmp_list.txt`
- `system_events_last80.txt`
- `application_events_last80.txt`
- `070726-7656-01.dmp`
- `070726-7343-01.dmp`
- `070726-7171-01.dmp`
- `070726-7406-01.dmp`
- `070726-7687-01.dmp`
- `cdb_summary_all.txt`
- `cdb_070726-7406-01.log`
- `cdb_070726-7687-01.log`

`C:\Windows\MEMORY.DMP` was not present in the collected listing.

## Dump Summary

| Dump | Time | Bugcheck | APPEXHyper | Notes |
| --- | --- | --- | --- | --- |
| `070726-7656-01.dmp` | 00:25:14 | `PAGE_FAULT_IN_NONPAGED_AREA (50)` | loaded | Also has `nvlddmkm`. |
| `070726-7343-01.dmp` | 03:27:44 | `IRQL_NOT_LESS_OR_EQUAL (A)` | not listed by `lm m appexhyper` | Also has `nvlddmkm`. |
| `070726-7171-01.dmp` | 03:56:50 | `PAGE_FAULT_IN_NONPAGED_AREA (50)` | loaded | Also has `nvlddmkm`. |
| `070726-7406-01.dmp` | 06:04:35 | `SYSTEM_SERVICE_EXCEPTION (3B)` | direct fault | Process `test_54_franke`, fault at `appexhyper+0x192c2`. |
| `070726-7687-01.dmp` | 07:30:18 | `CLOCK_WATCHDOG_TIMEOUT (101)` | loaded/unloaded entries | Active stack points through `dxgmms2` / `nvlddmkm`, not `appexhyper`. |

### Latest Dump: `070726-7687-01.dmp`

WinDbg/cdb result:

- Bugcheck: `CLOCK_WATCHDOG_TIMEOUT (101)`.
- Parameters: `Arg1=0xA`, `Arg2=0`, `Arg3=fffff806525d6180`, `Arg4=0`.
- Faulting processor: index 0 per analysis.
- Process: `System`.
- Faulting thread: `ffffcd07db4a3480`.
- Thread start: `dxgmms2!VidSchiWorkerThread`.
- Saved IRQL noted by debugger for processor `0x4`: `13`.
- Stack includes `nt!KeAccumulateTicks`, `nt!KiIpiSendRequestEx`, memory/TB/free-pool activity, and later `nvlddmkm+0xde76b4` / `nvlddmkm+0xe20360`.
- Failure bucket: `CLOCK_WATCHDOG_TIMEOUT_IDLE_THREAD_INVALID_CONTEXT_nt!KeAccumulateTicks`.
- `appexhyper.sys` is loaded in the module list and appears several times in the unloaded module list, but it is not on the relevant active stack.

Interpretation: this dump supports a CPU watchdog/display/GPU-adjacent failure shape. It does not directly prove BOOTFAST-3B as the active faulting stack, but APPEXHyper was present in the system.

### Direct APPEX Dump: `070726-7406-01.dmp`

WinDbg/cdb result:

- Bugcheck: `SYSTEM_SERVICE_EXCEPTION (3B)`.
- Parameters: `Arg1=c0000005`, `Arg2=fffff800ac6c92c2`, `Arg3=ffffba0f0b10cb60`, `Arg4=0`.
- Failure bucket: `AV_appexhyper!unknown_function`.
- Faulting IP: `appexhyper+0x192c2`.
- Faulting instruction: `mov rcx,qword ptr [rax]`.
- `rax=0`, so this is a null pointer dereference.
- Process: `test_54_franke`.
- Saved IRQL noted by debugger: `0 (LOW_LEVEL)`.
- Stack begins at `appexhyper+0x192c2`.
- Loaded `appexhyper.sys` timestamp: 2026-07-07 06:03:08, image size `0x79000`.

Interpretation: this is a real APPEXHyper crash, but it appears tied to an older/other runtime context (`test_54_franke` / 5.4-era), not conclusively to BOOTFAST-3B.

## Event Log Summary

System events:

- Service Control Manager 7034: `Daemon Update Assistant Service` terminated unexpectedly.
- Service Control Manager 7023: `cplspcon` terminated with an unspecified error.
- No APPEXHyper Service Control Manager event was identified in the selected last-80 system events.
- WHEA-Logger Event ID 17 appeared twice at `2026-07-07T09:11:27Z`, corrected hardware error, component `PCI Express Legacy Endpoint`, source `Advanced Error Reporting (PCI Express)`.
- WHEA primary device: `PCI\VEN_10DE&DEV_28E1&SUBSYS_0BF71028&REV_A1`, consistent with NVIDIA GPU hardware.
- No clear Kernel-Power 41 was found in the selected last-80 system events.

Application events:

- A System Restore event at `2026-07-07T07:04:35Z` references `Before APPEXHyper 5.4J runtime test`.
- That event supports timeline contamination from earlier 5.4J work and should not be treated as BOOTFAST-3B evidence by itself.

## Dirty Source Audit

Dirty files audited offline:

- `driver/appexhyper/appex_bootfast_vmx.c`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/inc/appex_bootfast_vmx.h`
- `driver/appexhyper/inc/appexhyper.h`
- `tests/native-backend/test_bootfast3b_vmcs_vmlaunch_1hlt.cpp`

Working tree before doc creation included BOOTFAST-3B runtime code and a native test. No driver/runtime edit was made in this forensic phase.

### Gate and Dispatch

Observed in `appex_bootfast_vmx.c`:

- `g_Bootfast3bAllowVmcsVmlaunch1Hlt = 0` by default.
- `g_Bootfast3bHardBlockAfterFailure = 1` by default.
- `AppexBootfast3bCloseGate()` closes the gate and re-enables hardblock.
- Runtime opens only when the input has all explicit flags including `EnableOnce`, `AcknowledgeRisk`, CPU0-only, one VMLAUNCH, one HLT exit, no VMRESUME, no loop, and no 4-HLT.

Observed in the test:

- `--blocked` checks the closed-gate path.
- `--enabled-once` exists and sets the required enabling flags.
- `--full` is source-audit only according to the test source, but any enabled arg is now forbidden after the freeze.

### Critical Risks Found

The 3B runtime code is not safe for retry in its current dirty form:

- Guest RIP/RSP are populated from host virtual addresses of the allocated guest buffer, not from a validated guest physical/linear mapping.
- Guest CR3 is copied from the host CR3. Combined with host VA guest RIP/RSP, this blurs guest and host execution context in a way that is not acceptable for a minimal isolated guest.
- Guest GDTR/IDTR/TR are copied from host state, and TR/TSS handling is not an isolated guest design.
- VMCS guest state mixes host selectors/state with hardcoded access rights and a one-byte HLT guest.
- No EPT or explicit identity-mapped guest page table model was proven for this path.
- HOST_RIP uses `Appex51vEntry0VmexitStubAsm`, an older VM-exit stub, without a clearly dedicated per-BOOTFAST-3B restore context.
- HOST_RSP is a local nonpaged stack, but the full call/return/restore convention for this path is not independently proven.
- The enabled native test path can issue the real 3B IOCTL when invoked with `--enabled-once`.
- The runtime cleanup is present, but there is no structured guarantee around every possible VM-entry/exit/partial-failure path.

Positive findings:

- No VMRESUME was found in the BOOTFAST-3B runtime path.
- No 4-HLT loop was found in the BOOTFAST-3B runtime path; only the `RequireNo4Hlt` guard/test token appears.
- No direct 5.4J dependency was found in the BOOTFAST-3B path.
- VMLAUNCH is gated, not default-open.

## Hypothesis Classification

### H1 - Freeze came from real APPEXHyper/BOOTFAST-3B runtime

Confidence: medium.

Evidence for:

- BOOTFAST-3B dirty code contains a real VMLAUNCH path.
- Latest dump has APPEXHyper loaded and multiple APPEXHyper unload entries.
- The user reported freeze after the BOOTFAST-3B validation prompt.

Evidence against:

- Latest dump active stack is `dxgmms2` / `nvlddmkm`, not APPEXHyper.
- The direct APPEX fault dump is process `test_54_franke`, which points to an older 5.4 test context.
- Exact freeze timestamp is not proven from the current data.

Action: keep BOOTFAST-3B FAIL/BLOCKED and do not retry.

### H2 - Freeze came from build/sign/start external flow or Windows environment

Confidence: low to medium.

Evidence for:

- Timeline includes multiple driver experiments and prior runtime contexts.
- Service/driver stale state existed before containment.

Evidence against:

- Dumps show real kernel failures involving APPEXHyper and NVIDIA/display paths, not build/sign tools.

Action: keep service deleted/absent and avoid any start/load action.

### H3 - Freeze came from old driver left in `C:\APPEXTest`

Confidence: high.

Evidence for:

- The 06:04 dump has `appexhyper.sys` timestamped around that time and process `test_54_franke`.
- Containment found a loadable `C:\APPEXTest\appexhyper.sys` and renamed it to a broken marker.
- Application log includes older 5.4J context.

Evidence against:

- The latest 07:30 watchdog dump has APPEXHyper loaded too, but the exact binary lineage is not proven.

Action: maintain absence of loadable `C:\APPEXTest\appexhyper.sys`; do not copy a new one.

### H4 - Freeze came from GPU/display/power, not APPEX

Confidence: medium.

Evidence for:

- Latest dump is `CLOCK_WATCHDOG_TIMEOUT`.
- Active thread starts at `dxgmms2!VidSchiWorkerThread`.
- Stack includes `nvlddmkm`.
- WHEA corrected PCIe errors point to NVIDIA hardware.

Evidence against:

- APPEXHyper was loaded during the latest dump.
- Other dumps in the same folder include direct APPEX crashes.

Action: treat as a possible contributor, but not as exoneration of BOOTFAST-3B.

### H5 - Freeze without dump, cause indeterminate

Confidence: low to medium.

Evidence for:

- User reported a screen freeze; exact freeze timestamp is not pinned to one dump.
- `MEMORY.DMP` is absent.

Evidence against:

- Multiple minidumps exist and the latest one is a watchdog crash.

Action: document uncertainty; do not retry until a safer design exists.

### H6 - BOOTFAST-3B source has obvious pre-retry risk

Confidence: high.

Evidence for:

- Host VA used for guest RIP/RSP.
- Host CR3/GDTR/IDTR/TR reused for guest.
- Old VM-exit stub reused without a dedicated restore context.
- Enabled test can invoke the real VMLAUNCH path.

Evidence against:

- Gate is closed by default and hardblock is on by default.

Action: quarantine or remove the 3B runtime path before any future load.

### H7 - Contaminated report executed wrong/old flow

Confidence: medium to high.

Evidence for:

- Previous report context was contaminated by 5.2B/5.4-era material.
- The direct APPEX dump process is `test_54_franke`.
- Application log references a 5.4J runtime restore point.

Evidence against:

- No command transcript proves the exact wrong command was executed.

Action: keep contaminated report as a note only; do not use it as PASS evidence.

### H8 - 3B test may have called enabled inadvertently

Confidence: low to medium.

Evidence for:

- The test has an explicit `--enabled-once` path that sends the real IOCTL with enable flags.
- BOOTFAST-3B's goal was a real one-shot VMLAUNCH/HLT exit.

Evidence against:

- No command transcript proves `--enabled-once` was invoked during the freeze.

Action: do not run the test; remove or hardblock enabled invocation before any future runtime validation.

## Decision on Dirty Code

Recommended treatment: quarantine or revert the BOOTFAST-3B runtime path; keep docs-only forensic material separate.

Do not commit BOOTFAST-3B code in this phase. A docs-only commit may be considered later only after explicit authorization.

The next technical step should be `BOOTFAST-3B-REPLAN1`, offline only, with:

- no runtime execution;
- no service load;
- no binary copy to `C:\APPEXTest`;
- a redesigned guest memory model using proven GPA/PA mapping;
- no host VA as guest RIP/RSP;
- no host CR3/GDTR/IDTR/TR reuse as guest state;
- a dedicated VM-exit restore context for the new path;
- source tests that cannot invoke enabled runtime by accident.

## Final Confirmation

- Runtime executed in this phase: no.
- VMXON executed in this phase: no.
- VMLAUNCH executed in this phase: no.
- VMRESUME executed in this phase: no.
- Commit made: no.
- BOOTFAST-3B retry authorized: no.
