# BOOTFAST-3B-REPLAN1 — Quarantine Record

Status: QUARANTINED. All dangerous runtime code reverted to BOOTFAST-3A.

Date: 2026-07-07

## What Was Reverted

Files restored to HEAD (3772731 BOOTFAST-3A) via `git restore`:

| File | Reason |
|------|--------|
| `driver/appexhyper/appex_bootfast_vmx.c` | Contained `AppexBootfast3bPrepareGuest1Hlt()` using HostVa as guest RIP/RSP, host CR3/GDTR/IDTR/TR reuse, real VMLAUNCH path |
| `driver/appexhyper/driver.c` | Contained `case IOCTL_APPEX_BOOTFAST_3B_VMCS_VMLAUNCH_1HLT` dispatch calling `AppexBootfast3bHandleIoctl` |
| `driver/appexhyper/inc/appex_bootfast_vmx.h` | Contained 3B structs (`APPEX_BOOTFAST_3B_INPUT`, `APPEX_BOOTFAST_3B_RESULT`), 3B declarations |
| `driver/appexhyper/inc/appexhyper.h` | Contained `IOCTL_APPEX_BOOTFAST_3B_VMCS_VMLAUNCH_1HLT (0x8F1)` define |

## What Was Preserved

| File | Role |
|------|------|
| `docs/bootfast/BOOTFAST-3B-freeze-containment1.md` | Freeze containment evidence |
| `docs/bootfast/BOOTFAST-3B-freeze-forensic1.md` | Forensic analysis with H1-H8 hypothesis classification |
| `docs/bootfast/BOOTFAST-3B-freeze-contaminated-report-note.md` | Contaminated prior report preserved as evidence |
| `tests/native-backend/test_bootfast3b_vmcs_vmlaunch_1hlt.cpp` | Old 3B test (kept but NOT executable — `--enabled-once` is disabled) |

## Why 3B Was Blocked

1. **HostVa used as GuestRip**: line 779 `guestRip = (UINT64)(ULONG_PTR)guest` — the host virtual address of the allocated buffer was stored directly as the guest RIP. This is invalid for a real guest execution context.
2. **HostVa used as GuestRsp**: line 780 `guestRsp = (((UINT64)(ULONG_PTR)guest + ...)` — same problem for RSP.
3. **Host CR3 reused**: line 784 `Vcpu->Guest.Cr3 = __readcr3()` — guest CR3 set to host CR3 without a guest-specific page table.
4. **Host GDTR/IDTR/TR reused**: lines 1043-1054 — guest GDTR/IDTR/TR selectors and bases copied from host.
5. **Host selectors reused**: lines 789-792 — CS/SS/DS/ES set from `AppexAsmReadCs/Ss/Ds/Es` which read host values.
6. **Old VM-exit stub**: `Appex51vEntry0VmexitStubAsm` used as HOST_RIP without a dedicated restore context.
7. **Runtime test had `--enabled-once`**: the test could issue a real VMLAUNCH when invoked with this flag.
8. **Risk of VMLAUNCH with invalid guest state**: any of the above could cause VMFailValid, unexpected VM-exit, or host corruption.

## BUILDVERIFY1 — Kernel Build Verification

Date: 2026-07-07

Executed in `BOOTFAST-3B-REPLAN1-BUILDVERIFY1`.

### WDK Availability

- `cl`, `link`, `ml64`: all available via VS 2026 v18.7.1 x64 developer prompt.
- WDK: `C:\Program Files (x86)\Windows Kits\10` with `10.0.28000.0` km headers/libs.
- `appex_bootfast_guest_contract.c` added to `build_driver.bat` (compile + link).

### Build Result

```
.\build_driver.bat
```

- Result: **PASS** — zero errors.
- `build\appexhyper.sys` generated: 475,648 bytes.
- `appex_bootfast_guest_contract.c` compiled without warnings.
- All warnings pre-existing (macro redefinitions, deprecated APIs, unused params).
- The `.sys` was NOT copied to `C:\APPEXTest`, NOT signed, NOT loaded.

### Test Result

```
.\test_bootfast3b_replan_guest_contract_offline.exe --full
```

- Result: **PASS** — 70 passed, 0 failed.

### Source Audit

```
git grep -n "__vmx_on\|__vmx_vmlaunch\|__vmx_vmresume\|DeviceIoControl\|CreateFile\|sc.exe start" \
  -- driver/appexhyper/appex_bootfast_guest_contract.c \
     driver/appexhyper/inc/appex_bootfast_guest_contract.h \
     tests/native-backend/test_bootfast3b_replan_guest_contract_offline.cpp
```

- Result: **PASS** — no VMX/IO/runtime tokens found in any of the three files.

### Safety Confirmation

- APPEXHyper service: 1060 (not installed).
- `C:\APPEXTest\appexhyper.sys`: does not exist.
- No driver loaded, no VMXON, no VMLAUNCH, no VMRESUME.
- No BSOD, no freeze, no new minidumps.

## Verification

- `git status`: working tree has NO modified runtime files.
- `grep -r 0x8F1 driver/appexhyper/`: no matches found.
- `grep -r Bootfast3b driver/appexhyper/`: no matches found.
- `grep -r BOOTFAST_3B driver/appexhyper/`: no matches found.
- No runtime code is active. IOCTL 0x8F1 no longer exists in dispatch.
- Service APPEXHyper does not exist (sc.exe query returns 1060).
- No loadable `C:\APPEXTest\appexhyper.sys` exists.
