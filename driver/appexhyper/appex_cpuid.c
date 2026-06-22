// APPEX CPUID model — AEHD-inspired design, APPEX-native reimplementation
//
// Reference: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e
// License: GPL v2 (inspiration only; no code copied)
//
// This file defines APPEX's planned CPUID model for guest visibility.
// No VMXON, no VMLAUNCH, no VMRESUME, no runtime execution.

#include <ntddk.h>
#include "inc/appex_cpuid.h"

// Feature policy table: defines which CPUID bits are allowed for guest exposure.
// Each entry masks a 32-bit word from host CPUID before presenting to guest.
// This design is inspired by AEHD's __do_cpuid_ent() masking approach
// but is a complete reimplementation with APPEX-specific values.
//
// WordIndex: 0=EAX, 1=EBX, 2=ECX, 3=EDX
#define FEATURE(_Leaf, _Subleaf, _Word, _Mask) \
    { (_Leaf), (_Subleaf), (_Word), (_Mask) }

static const APPEX_CPUID_FEATURE_POLICY g_CpuidFeaturePolicy[] = {
    // Leaf 1: Processor Info and Feature Bits
    FEATURE(1, 0, 3, 0xBFEBFBFF),  // EDX: FPU,VME,DE,PSE,TSC,MSR,PAE,MCE,CX8,APIC,SEP,MTRR,PGE,...
    FEATURE(1, 0, 2, 0x3BE3DFBB),  // ECX: SSE3,PCLMULQDQ,SSSE3,FMA,CX16,PCID,SSE4.1,SSE4.2,...

    // Leaf 7 (index 0): Structured Extended Features
    FEATURE(7, 0, 1, 0x349C37AB),  // EBX: FSGSBASE,BMI1,AVX2,SMEP,BMI2,ERMS,INVPCID,RDSEED,ADX,SMAP
    FEATURE(7, 0, 2, 0x00000041),  // ECX: PKU,OSPKE
    FEATURE(7, 0, 3, 0x00000000),  // EDX: (reserved/zero)

    // Leaf 0xD (index 0): XSAVE features
    FEATURE(0xD, 0, 3, 0x00000007),  // EAX: XSAVEOPT,XSAVEC,XGETBV1

    // Leaf 0x80000001: Extended Feature Bits
    FEATURE(0x80000001, 0, 3, 0x2D933F9F),  // EDX: SYSCALL,NX,MMXEXT,MMX,FXSR,GBPAGES,RDTSCP,LM
    FEATURE(0x80000001, 0, 2, 0x00000021),  // ECX: LAHF_LM,CMP_LEGACY
};

static const UINT32 g_CpuidFeaturePolicyCount =
    sizeof(g_CpuidFeaturePolicy) / sizeof(g_CpuidFeaturePolicy[0]);

UINT32 AppexGetCpuidLeafCount(void)
{
    return APPEX_CPUID_MAX_LEAVES;
}

UINT32 AppexGetCpuidFeaturePolicyVersion(void)
{
    return 1;
}

void AppexGetCpuidModelSummary(PUINT32 LeafCount, PUINT32 FeatureVersion,
                               PUINT32 FeatureWordCount)
{
    if (LeafCount) *LeafCount = APPEX_CPUID_MAX_LEAVES;
    if (FeatureVersion) *FeatureVersion = 1;
    if (FeatureWordCount) *FeatureWordCount = g_CpuidFeaturePolicyCount;
}

BOOLEAN AppexCpuidFeatureIsAllowed(UINT32 Leaf, UINT32 Subleaf,
                                   UINT32 WordIndex, UINT32 BitMask)
{
    UINT32 i;
    for (i = 0; i < g_CpuidFeaturePolicyCount; i++) {
        const APPEX_CPUID_FEATURE_POLICY* entry = &g_CpuidFeaturePolicy[i];
        if (entry->Leaf == Leaf &&
            entry->Subleaf == Subleaf &&
            entry->WordIndex == WordIndex &&
            (entry->AllowedMask & BitMask) == BitMask) {
            return TRUE;
        }
    }
    return FALSE;
}
