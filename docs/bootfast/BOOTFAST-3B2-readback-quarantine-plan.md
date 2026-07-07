# BOOTFAST-3B2 - Readback Quarantine Plan

Status: planned quarantine only. Not executed in FORENSIC1.

Date: 2026-07-07

## Reason

`BOOTFAST-3B2-VMCS-READBACK1-ABI-FIX1` caused a total hard freeze requiring a
manual forced reboot. No new minidump or `MEMORY.DMP` was available, and
`volmgr` reported dump creation failure.

The dirty READBACK path is runtime VMX code. It can execute VMXON, VMCLEAR,
VMPTRLD, VMWRITE, VMREAD, and VMXOFF through IOCTL `0x8F3`.

No READBACK retry is authorized.

## Quarantine Decision

Immediate decision: Option A.

Revert or quarantine all runtime READBACK `0x8F3` code and keep only forensic
documentation. Do not commit READBACK runtime code.

## Files And Changes To Quarantine

Remove or quarantine untracked READBACK files:

- `driver/appexhyper/appex_bootfast_3b2_vmcs_readback.c`
- `driver/appexhyper/inc/appex_bootfast_3b2_readback_result.h`
- `tests/native-backend/test_bootfast3b2_readback_abi_layout.cpp`
- `tests/native-backend/test_bootfast3b2_vmcs_readback.cpp`

Remove tracked READBACK integration changes:

- `driver/appexhyper/inc/appexhyper.h`
  - remove `IOCTL_APPEX_BOOTFAST_3B2_VMCS_READBACK`
- `driver/appexhyper/inc/appex_bootfast_vmx.h`
  - remove READBACK result include, typedef, and handler prototype
- `driver/appexhyper/driver.c`
  - remove `case IOCTL_APPEX_BOOTFAST_3B2_VMCS_READBACK`
- `driver/appexhyper/build_driver.bat`
  - remove compile/move/link integration for
    `appex_bootfast_3b2_vmcs_readback.obj`

Review separately, not as part of automatic READBACK quarantine:

- `driver/appexhyper/appex_bootfast_3b2_runtime.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_audit.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c`
- `driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c`

Those files contain guest-state changes such as TSS access rights and guest PAT
updates. They may belong to the ABI-fix attempt but should not be treated as
validated by the failed READBACK runtime.

## Verification After Quarantine

Allowed checks only:

- `git status`
- `git diff --stat`
- `git diff --name-status`
- `rg -n "0x8F3|VMCS_READBACK|VmcsReadback|g_Bootfast3b2AllowVmcsReadback|g_Bootfast3b2HardBlockVmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce" driver tests`
- `sc.exe query APPEXHyper`
- `Test-Path C:\APPEXTest\appexhyper.sys`

Required safe state:

- `APPEXHyper` remains `1060`.
- `C:\APPEXTest\appexhyper.sys` remains absent.
- No build/sign/start/runtime command executed.
- No VMXON/VMREAD/VMLAUNCH/VMRESUME executed.
- No commit until quarantine diff is reviewed.

## Future READBACK2 Conditions

If READBACK is reintroduced later, it must be a separate design and must start
from a much smaller plan:

- explicit CPU pinning and restoration
- PASSIVE_LEVEL plus migration control
- VMXON and VMXOFF lifecycle proven by an existing safe helper
- static 3-field allowlist only
- no dynamic field loop
- compile-time field count bound to the output array capacity
- shared kernel/user header only
- no `--enabled-once` path without a new explicit safety review

READBACK2 is not authorized for execution by this plan.
