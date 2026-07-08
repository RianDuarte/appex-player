# BOOTFAST-5E-SAFE-RETRY3B-FAIL

## Status: FAIL — BSOD 0x50 (PAGE_FAULT_IN_NONPAGED_AREA)

Date: 2026-07-08

## BSOD Details

- BugCheck: 0x50 (PAGE_FAULT_IN_NONPAGED_AREA)
- Timestamp: 2026-07-08 02:43:30 (minidump 070826-9453-01.dmp)
- Process: test_appex_5e_vmcs_alloc_runtime.exe (presumed)
- Module: appexhyper.sys
- Crash: nt!\_chkstk+0x36 — kernel stack probe while in AppexDeviceControl dispatch

## Retry History

| Attempt | Date | Result | Notes |
|---------|------|--------|-------|
| 5E original | ~2026-07-06 | BSOD 0x50 | First crash |
| SAFE-RETRY1 | ~2026-07-07 | Invalidated | Binary mismatch |
| SAFE-RETRY2 | ~2026-07-07 | Invalidated | Binary mismatch |
| SAFE-RETRY3 | ~2026-07-07 | BSOD 0x50 | New crash after build/link/guards |
| SAFE-RETRY3B | 2026-07-08 | BSOD 0x50 | New crash after deploy/hardstop/hash |

## Guards Applied (still crashed)

- Build identity (0x904)
- Deploy hardstop
- Hash manifest
- Runtime hardstop
- Stack guard
- Legacy guard
- Build reproducible
- 0x8F2/0x8F4 blocked
- 0x8F3/0x8F5 blocked
- 3B2/3C blocked
- 5.4 loop blocked

## Decision

STOP retrying 5E APPEX-owned by trial and error. Rebuild from HyperPlatform OSS reference pattern.
