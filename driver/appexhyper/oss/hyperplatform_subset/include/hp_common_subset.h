// Copyright (c) 2015-2019, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.
//
// Derivative subset from HyperPlatform common.h for APPEXHyper offline
// definitions. Upstream preserved at third_party/hyperplatform/upstream/.
// This file contains ONLY definitions — no executable runtime code.

#ifndef APPEX_HP_COMMON_SUBSET_H_
#define APPEX_HP_COMMON_SUBSET_H_

#include <ntddk.h>

static constexpr ULONG kHyperPlatformCommonPoolTag = 'PpyH';

enum class HyperPlatformBugCheck : ULONG {
  kUnspecified = 0,
  kUnexpectedVmExit,
  kTripleFaultVmExit,
  kExhaustedPreallocatedEntries,
  kCriticalVmxInstructionFailure,
  kEptMisconfigVmExit,
  kCritialPoolAllocationFailure,
};

constexpr bool IsX64() {
#if defined(_AMD64_)
  return true;
#else
  return false;
#endif
}

constexpr bool IsReleaseBuild() {
#if defined(DBG)
  return false;
#else
  return true;
#endif
}

#endif
