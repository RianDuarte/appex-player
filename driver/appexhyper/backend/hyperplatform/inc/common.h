// Copyright (c) 2015-2022, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.

#pragma once

#include <ntddk.h>

#define HYPERPLATFORM_COMMON_DBG_BREAK() DbgBreakPoint()

#define HYPERPLATFORM_COMMON_BUG_CHECK(a)                          \
    KeBugCheckEx((ULONG)HyperPlatformBugCheck::k##a,               \
                 (ULONG_PTR)__FUNCTION__,                          \
                 (ULONG_PTR)__FILE__,                              \
                 __LINE__,                                         \
                 0)

enum class HyperPlatformBugCheck : ULONG {
    kUnspecified = 0x20000001,
    kUnexpectedVmExit = 0x20000002,
    kTripleFaultVmExit = 0x20000003,
    kExhaustedPreallocatedEntries = 0x20000004,
    kCriticalVmxInstructionFailure = 0x20000005,
    kEptMisconfigVmExit = 0x20000006,
    kCritialPoolAllocationFailure = 0x20000007,
};

constexpr ULONG kHyperPlatformCommonPoolTag = 'PpyH';

__forceinline bool IsX64()
{
#if defined(_AMD64_)
    return true;
#else
    return false;
#endif
}

__forceinline bool IsReleaseBuild()
{
#if defined(NDEBUG)
    return true;
#else
    return false;
#endif
}
