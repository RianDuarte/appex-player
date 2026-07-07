# BOOTFAST-2 Quarantine: 5.4J Runtime

Status: PASS

BOOTFAST-2 removes the active 5.4J runtime path from the driver and keeps the
forensic evidence as documentation. The 5.4J path is not used as the base for
BOOTFAST because the first enabled attempt ended in a CLOCK_WATCHDOG_TIMEOUT
with APPEXHyper loaded and CPU0 stuck.

## Removed From Driver Runtime Scope

- `driver/appexhyper/appex_54j_runtime.c`
- `driver/appexhyper/inc/appex_54j_runtime.h`
- `tests/native-backend/test_54j_enabled.cpp`
- `tests/native-backend/test_54j_first_safe_runtime1.cpp`

The following active hooks were also removed:

- `#include "inc/appex_54j_runtime.h"` from `driver/appexhyper/driver.c`
- `g_54jAllowFirstSafeRuntime1`
- `g_54jHardBlockFirstRuntimeAfterBsod`
- `IOCTL_APPEX_54J_FIRST_SAFE_RUNTIME1`
- the `IOCTL_APPEX_54J_FIRST_SAFE_RUNTIME1` dispatch case
- `appex_54j_runtime.c` compile, move, and link entries in `build_driver.bat`

## Preserved As Reference

The forensic record remains in:

- `docs/5.4J-FORENSIC1-clock-watchdog-timeout.md`
- `C:\APPEXTest\forensics\5.4J\CLOCK_WATCHDOG_TIMEOUT\`

Older 5.4B through 5.4I offline contracts remain available as reference
material, but BOOTFAST-2 does not build on the 5.4J runtime handler.

## Why 5.4J Is Not The Base

5.4J tried to re-enter runtime by wrapping prior 5.3 behavior and additional
contracts. The result was too much state entering the first safe runtime attempt
at once. The crash was a watchdog timeout rather than a clean VM-fail or
controlled diagnostic return, so the path is considered unsafe for incremental
development.

BOOTFAST now starts from a smaller offline lifecycle contract:

1. per-vCPU state
2. region preparation
3. host stack and host state
4. guest memory and guest state
5. controls readiness
6. cleanup

No 5.4J handler, gate, or test remains active.
