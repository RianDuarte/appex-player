# BOOTFAST-5E-CURRENT-RUNTIME-BLOCKED

## Status: BLOCKED — FAIL-BLOCKED at IOCTL dispatch level

Date: 2026-07-08

## Blocked IOCTLs

| IOCTL | Function | Status | Mechanism |
|-------|----------|--------|-----------|
| 0x903 | 5E VMCS Alloc | FAIL-BLOCKED | dispatch returns `STATUS_ACCESS_DENIED` via `AppexFill5eFailBlocked` |
| 0x8F2 | 3B2 VMLAUNCH | HARD-BLOCKED | dispatch returns blocked via `AppexFill3b2LegacyBlocked` |
| 0x8F3 | (forbidden) | BLOCKED | Not defined; no IOCTL entry |
| 0x8F4 | 3C Runtime Preflight | HARD-BLOCKED | dispatch returns blocked via `AppexFill3cLegacyBlocked` |
| 0x8F5 | (removed) | BLOCKED | Removed from safe commit |
| 3B2/3C | Legacy runtime | HARD-BLOCKED | `AppexIsLegacyRuntimeBlocked` guard |
| 5.4 loop | Loop runtime | BLOCKED | gated |

## Blocking Implementation

- `driver/appexhyper/inc/appex_5e_vmcs_alloc.h`: `AppexFill5eFailBlocked()` fills result struct with:
  - BlockedByGate=1, FinalHardBlock=1, ErrorStage=0xFF, ErrorCode=0x5E2
- `driver/appexhyper/driver.c`: case `IOCTL_APPEX_5E_VMCS_ALLOC` calls `AppexFill5eFailBlocked`
- No VMXON, no VMCS alloc, no runtime, no VMX instructions executed

## Verification

- `sc.exe query APPEXHyper` returns 1060 (service does not exist)
- `C:\APPEXTest\appexhyper.sys` removed
- No driver loaded, no service created, no IOCTL 0x903 executed
