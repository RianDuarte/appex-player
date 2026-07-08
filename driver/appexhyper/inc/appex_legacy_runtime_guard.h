#pragma once

// BOOTFAST-5E-STACK-AND-LEGACY-GUARD1
// Legacy runtime path guard — hard-blocks old IOCTLs at dispatch level
// without entering heavy handlers. Prevents stack frame risk and
// ensures legacy paths cannot execute VMX operations.
//
// Use from driver.c dispatch BEFORE calling any legacy handler.
// If AppexIsLegacyRuntimeBlocked returns non-zero, fill the output
// via AppexFill3b2LegacyBlocked / AppexFill3cLegacyBlocked and return.

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>
#include "appex_bootfast_3b2_runtime_result.h"
#include "appex_bootfast_3c_runtime_preflight_result.h"
#include "appexhyper.h"

// Returns 1 if the given IOCTL code is a legacy runtime path that
// must be hard-blocked at dispatch level.
static __inline int AppexIsLegacyRuntimeBlocked(ULONG IoctlCode)
{
    switch (IoctlCode) {
    case IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT:
    case IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT:
        return 1;
    default:
        return 0;
    }
}

// Fill a legacy 3B2 runtime result struct with blocked indicators.
// RtlZeroMemory + set Version/Size + blocked/access-denied fields.
// Result: LegacyRuntimeBlocked=1, FinalAllow=0, FinalHardBlock=1.
static __inline void AppexFill3b2LegacyBlocked(void* ResultBuffer)
{
    if (!ResultBuffer) return;
    PAPPEX_BOOTFAST_3B2_RUNTIME_RESULT r =
        (PAPPEX_BOOTFAST_3B2_RUNTIME_RESULT)ResultBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Version = APPEX_BOOTFAST_3B2_RUNTIME_RESULT_VERSION;
    r->Size = sizeof(*r);
    r->GateInitial = 0;
    r->HardBlockInitial = 1;
    r->GateFinal = 0;
    r->HardBlockFinal = 1;
    r->Status = STATUS_ACCESS_DENIED;
    r->AbortReason = 1;
}

// Fill a legacy 3C runtime preflight result struct with blocked indicators.
static __inline void AppexFill3cLegacyBlocked(void* ResultBuffer)
{
    if (!ResultBuffer) return;
    PAPPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT r =
        (PAPPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT)ResultBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Version = APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION;
    r->Size = sizeof(*r);
    r->GateInitial = 0;
    r->HardBlockInitial = 1;
    r->GateFinal = 0;
    r->HardBlockFinal = 1;
    r->Status = STATUS_ACCESS_DENIED;
    r->AbortReason = 1;
}

#ifdef __cplusplus
}
#endif
