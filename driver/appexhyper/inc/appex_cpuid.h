#pragma once

#include "appex_device.h"

#define APPEX_CPUID_MAX_LEAVES           64
#define APPEX_CPUID_MAX_FEATURE_WORDS    4

// CPUID leaf entry (APPEX-native, AEHD-inspired design)
typedef struct _APPEX_CPUID_LEAF {
    UINT32 Function;
    UINT32 Index;
    UINT32 Flags;
    UINT32 Eax;
    UINT32 Ebx;
    UINT32 Ecx;
    UINT32 Edx;
} APPEX_CPUID_LEAF;
typedef APPEX_CPUID_LEAF *PAPPEX_CPUID_LEAF;

#define APPEX_CPUID_FLAG_SIGNIFICANT_INDEX  0x00000001
#define APPEX_CPUID_FLAG_STATEFUL_FUNC      0x00000002
#define APPEX_CPUID_FLAG_EMULATED           0x00000004

// Feature policy word (which features would be exposed to guest)
typedef struct _APPEX_CPUID_FEATURE_POLICY {
    UINT32 Leaf;
    UINT32 Subleaf;
    UINT32 WordIndex;  // 0=EAX, 1=EBX, 2=ECX, 3=EDX
    UINT32 AllowedMask;
} APPEX_CPUID_FEATURE_POLICY;
typedef APPEX_CPUID_FEATURE_POLICY *PAPPEX_CPUID_FEATURE_POLICY;

// CPUID model summary
UINT32 AppexGetCpuidLeafCount(void);
UINT32 AppexGetCpuidFeaturePolicyVersion(void);
void   AppexGetCpuidModelSummary(PUINT32 LeafCount, PUINT32 FeatureVersion,
                                 PUINT32 FeatureWordCount);

// Feature policy helpers
BOOLEAN AppexCpuidFeatureIsAllowed(UINT32 Leaf, UINT32 Subleaf,
                                   UINT32 WordIndex, UINT32 BitMask);
