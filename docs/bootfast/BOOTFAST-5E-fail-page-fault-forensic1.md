# BOOTFAST-5E-FAIL-PAGE-FAULT-FORENSIC1 — Forensic Analysis of PAGE_FAULT_IN_NONPAGED_AREA

## Bugcheck

```
PAGE_FAULT_IN_NONPAGED_AREA (0x00000050)
Arg1: 0xffffca8c0d050000  — faulting address (kernel stack page)
Arg2: 0x0000000000000000  — READ operation
Arg3: 0xfffff8076aa219b6  — nt!_chkstk+0x36
Arg4: 0x0000000000000002  — corrupted PTE / bad page state
```

## Timeline

| Event | Timestamp |
|---|---|
| Driver compiled | 08/07/2026 00:29:17 (timestamp 6A4DC40D) |
| appexhyper.sys created | 08/07/2026 00:29:40 |
| appexhyper.sys last written | 08/07/2026 00:29:50 |
| BSOD (bugcheck) | 08/07/2026 00:30:28 |
| Minidump saved | 08/07/2026 00:30:26 (070826-7750-01.dmp) |

## Process

`test_appex_5e_vmcs_alloc_runtime.exe` sent `IOCTL_APPEX_5E_VMCS_ALLOC` (0x903).

## Stack Trace (from WinDbg/cdb)

```
nt!KeBugCheckEx
nt!MiSystemFault+0x1fd42a
nt!MmAccessFault+0x29c
nt!KiPageFault+0x369
nt!_chkstk+0x36                          ← faulting instruction
appexhyper!AppexDriverUnload+0x2dcf      ← caller (misresolved due to stale PDB)
```

## Root Cause

The IOCTL handler for `IOCTL_APPEX_5E_VMCS_ALLOC` was implemented **inline** inside `AppexDeviceControl()`, a very large switch-statement function. The accumulated local variables across all inline case handlers caused the compiler to generate a `_chkstk` stack probe that exceeded the available kernel stack (~12KB).

The crash occurred at `nt!_chkstk+0x36` (`test byte ptr [r11], r11b`) when probing a kernel stack page at `0xffffca8c0d050000` that was not committed. This is the classic `_chkstk` stack probe failure pattern, previously documented in:

- **5.0D-CRASH1** (dump 062626-9843-01.dmp): `nt!_chkstk+0x36` called from `appexhyper+0x295e`
- **5.1OSS-CRASH1** (dump 070326-9125-01.dmp): `nt!_chkstk+0x36` called from `appexhyper+0x43fa`

## Fix Applied

**Extracted** the `IOCTL_APPEX_5E_VMCS_ALLOC` handler into a separate function `AppexHandle5eVmcsAlloc()`, following the exact same pattern established by the previous `_chkstk` fixes.

Also fixed the **METHOD_BUFFERED buffer overlap** issue: the input fields (`RuntimeEnableOnce`, `RequestedCycles`) are now saved before the output buffer is zeroed, and restored after `Appex5eVmcsAlloc()` returns.
