# BOOTFAST-3B - Freeze Containment 1

Status: FAIL / BLOCKED.

Date: 2026-07-07

## Summary

The correct phase is BOOTFAST-3B: VMCS + VMLAUNCH 1 HLT.

The previous report that referenced `5.2B-FIX1-VERIFY1` was a context
contamination artifact. It has been moved to:

`docs/bootfast/BOOTFAST-3B-freeze-contaminated-report-note.md`

That contaminated note does not validate BOOTFAST-3B and must not be treated as
a PASS record.

## Freeze

Approximate freeze window: before this containment pass on 2026-07-07.

The latest minidump found during containment is:

- `C:\Windows\Minidump\070726-7687-01.dmp`
- LastWriteTime: `07/07/2026 07:30:18`
- Size: `4928854`

Because the exact freeze timestamp was not recorded in this pass, a new dump
after the freeze is classified as uncertain until the dump/event timeline is
reviewed.

## Elevated Check

Administrative context was confirmed:

- `whoami /groups | findstr /i "S-1-5-32-544"` showed the Administrators group.
- `net session` returned successfully with `Nao existem entradas na lista.`

## Service Containment

Initial service query:

- `sc.exe query APPEXHyper` returned `1060`, service not installed.
- `sc.exe qc APPEXHyper` also returned `1060`.

Containment commands attempted:

- `sc.exe stop APPEXHyper` returned `1060`.
- `sc.exe config APPEXHyper start= disabled` returned `1060`.
- `sc.exe delete APPEXHyper` returned `1060`.
- final `sc.exe query APPEXHyper` returned `1060`.

Final service state:

- APPEXHyper is not installed.

## Driver File Containment

`C:\APPEXTest\appexhyper.sys` existed before containment:

- LastWriteTime: `07/07/2026 08:58:19`
- Size: `482208`

It was renamed to:

- `C:\APPEXTest\appexhyper.sys.BROKEN_AFTER_BOOTFAST3B_FREEZE`

Final loadable path:

- `C:\APPEXTest\appexhyper.sys` does not exist.

Other broken driver snapshots remain present, but not under the loadable service
path:

- `appexhyper.sys.BROKEN_5_4_BSOD`
- `appexhyper.sys.BROKEN_AFTER_BSOD`
- `appexhyper.sys.BROKEN_AFTER_BOOTFAST3B_FREEZE`

## Dumps And Logs

Forensics folder:

`C:\APPEXTest\forensics\BOOTFAST-3B-FREEZE`

Collected files:

- `minidump_list.txt`
- `memory_dmp_list.txt`
- `system_events_last80.txt`
- `application_events_last80.txt`
- copied minidumps:
  - `070726-7656-01.dmp`
  - `070726-7343-01.dmp`
  - `070726-7171-01.dmp`
  - `070726-7406-01.dmp`
  - `070726-7687-01.dmp`

`C:\Windows\MEMORY.DMP` was not found by `dir C:\Windows\MEMORY.DMP`.

## Repository State

Branch:

- `safety/5.4-redesign-baseline`

HEAD:

- `3772731 BOOTFAST-3A: validate signed VMXON VMXOFF minimal runtime`

BOOTFAST-3A is committed at HEAD.

Dirty BOOTFAST-3B files:

- `driver/appexhyper/appex_bootfast_vmx.c`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/inc/appex_bootfast_vmx.h`
- `driver/appexhyper/inc/appexhyper.h`
- `tests/native-backend/test_bootfast3b_vmcs_vmlaunch_1hlt.cpp`

Containment documentation added:

- `docs/bootfast/BOOTFAST-3B-freeze-containment1.md`
- `docs/bootfast/BOOTFAST-3B-freeze-contaminated-report-note.md`

## Decision

BOOTFAST-3B is FAIL / BLOCKED.

No commit is authorized.

No retry is authorized.

Do not execute:

- build
- signing
- service creation
- APPEXHyper start
- VMXON
- VMLAUNCH
- VMRESUME
- enabled tests
- BOOTFAST-3B retry

## Recommended Next Action

Analyze the latest dumps and event logs from:

`C:\APPEXTest\forensics\BOOTFAST-3B-FREEZE`

Only after dump/event forensics should BOOTFAST-3B source be reviewed or
reworked. Runtime must remain blocked.
