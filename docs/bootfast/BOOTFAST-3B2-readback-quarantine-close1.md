# BOOTFAST-3B2 - Readback Quarantine Close 1

Status: commit scope reviewed.

Date: 2026-07-07

## Summary

`BOOTFAST-3B2-READBACK-QUARANTINE1` passed: the executable READBACK `0x8F3`
path is no longer present in driver/tests, and the offline driver build passed.

This closeout separates the safe quarantine documentation from unrelated dirty
BOOTFAST-3B2 code changes.

No driver was loaded. No service was created. No runtime test was executed.
No VMXON, VMREAD, VMLAUNCH, or VMRESUME was executed in this closeout.

## Working Tree

Initial working tree at closeout start:

- four modified BOOTFAST-3B2 source files
- five untracked READBACK quarantine/forensic docs

Final working tree after creating this closeout doc:

- four modified BOOTFAST-3B2 source files
- six untracked READBACK quarantine/forensic docs, including this file

The executable READBACK code files are not present in the working tree and do
not appear in `git status`.

## Safe For A Quarantine Commit

Safe docs:

- `docs/bootfast/BOOTFAST-3B2-readback-freeze-containment1.md`
- `docs/bootfast/BOOTFAST-3B2-readback-freeze-forensic1.md`
- `docs/bootfast/BOOTFAST-3B2-readback-quarantine-plan.md`
- `docs/bootfast/BOOTFAST-3B2-readback-quarantine1.md`
- `docs/bootfast/BOOTFAST-3B2-next-strategy-after-readback-freeze.md`
- `docs/bootfast/BOOTFAST-3B2-readback-quarantine-close1.md`

Code removal notes:

- there is no remaining tracked driver/test diff for `0x8F3`
- the tracked header/dispatch/build integration returned to baseline
- the dangerous untracked READBACK files were removed before this closeout

Therefore, the safe quarantine commit scope is docs-only unless a later review
decides to explicitly stage some separate revert metadata.

## Excluded From Quarantine Commit

The following modified files are not part of the READBACK quarantine commit
scope:

- `driver/appexhyper/appex_bootfast_3b2_runtime.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_audit.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c`
- `driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c`

Observed changes:

- guest TR access rights changed from `0x89` to `0x8B`
- GDT TSS access changed from `0x89` to `0x8B`
- segment diagnostic TSS type changed from `0x9` to `0xB`
- guest PAT changed from host `IA32_PAT` readback to fixed
  `0x0007040600070406`

These changes may be related to prior VM-entry diagnosis, but they are not
validated by the READBACK quarantine and must not be mixed into a quarantine
commit.

Classification:

- safe for the quarantine commit: no
- safe for a separate future review: undecided
- reverted in this closeout: no

## Not Allowed In The Quarantine Commit

Do not include:

- any RUNTIME3 retry code
- any VMLAUNCH retry
- any enabled runtime test
- any `0x8F3` IOCTL code
- any READBACK runtime VMREAD path
- `.sys`, `.obj`, `.pdb`, `.exe`, log, or dump artifacts

## Grep Results

Literal requested grep:

`git grep -n "0x8F3|VmcsReadback|Readback|g_Bootfast3b2AllowVmcsReadback|g_Bootfast3b2HardBlockVmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce" -- driver/appexhyper tests/native-backend`

Result:

- nonzero matches because the generic term `Readback` matches older committed
  legacy/audit code and tests unrelated to BOOTFAST-3B2 READBACK `0x8F3`

Focused forbidden-symbol grep:

`git grep -n "0x8F3|BOOTFAST_3B2_VMCS_READBACK|g_Bootfast3b2AllowVmcsReadback|g_Bootfast3b2HardBlockVmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce|AppexBootfast3b2HandleReadbackIoctl|IOCTL_READBACK" -- driver/appexhyper tests/native-backend`

Result:

- zero matches

Conclusion:

- no active `0x8F3` / BOOTFAST-3B2 READBACK runtime path remains in
  driver/tests

## Decision

Do not commit automatically.

Recommended commit scope after explicit authorization:

- docs-only READBACK freeze/forensic/quarantine/strategy/closeout package

Keep the four modified BOOTFAST-3B2 code files out of that commit.

## Next Phase

Proceed to:

`BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1`

The 3C phase should be offline-first, avoid large READBACK, and avoid runtime
until a minimal known-good VMCS plan is reviewed.
