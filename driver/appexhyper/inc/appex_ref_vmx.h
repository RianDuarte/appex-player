/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 */
#pragma once

#include <ntddk.h>

#ifdef __cplusplus
extern "C" {
#endif

//
// CR0/CR4 fixed bits — adapted from hvpp ia32/msr/vmx.h (MIT)
//
// IA32_VMX_CR0_FIXED0 = 0x486
// IA32_VMX_CR0_FIXED1 = 0x487
// IA32_VMX_CR4_FIXED0 = 0x488
// IA32_VMX_CR4_FIXED1 = 0x489
//

#define IA32_VMX_CR0_FIXED0  0x486
#define IA32_VMX_CR0_FIXED1  0x487
#define IA32_VMX_CR4_FIXED0  0x488
#define IA32_VMX_CR4_FIXED1  0x489

typedef struct _APPEX_REF_CR0_FIXED {
    UINT64 MustBe1;
    UINT64 MustBe0;
} APPEX_REF_CR0_FIXED;
typedef APPEX_REF_CR0_FIXED *PAPPEX_REF_CR0_FIXED;

typedef struct _APPEX_REF_CR4_FIXED {
    UINT64 MustBe1;
    UINT64 MustBe0;
} APPEX_REF_CR4_FIXED;
typedef APPEX_REF_CR4_FIXED *PAPPEX_REF_CR4_FIXED;

//
// Adjust CR0/CR4 per VMX fixed-bit requirements.
// Pattern from hvpp: desired.flags |= fixed0; desired.flags &= fixed1;
//
UINT64
NTAPI
AppexRefAdjustCr0(
    _In_ UINT64 DesiredCr0
);

UINT64
NTAPI
AppexRefAdjustCr4(
    _In_ UINT64 DesiredCr4
);

//
// Validate that current CR0/CR4 satisfy VMX fixed bits.
//
BOOLEAN
NTAPI
AppexRefValidateCr0(
    _In_ UINT64 CurrentCr0
);

BOOLEAN
NTAPI
AppexRefValidateCr4(
    _In_ UINT64 CurrentCr4
);

//
// Read fixed bits from MSRs and store for audit.
//
VOID
NTAPI
AppexRefReadCrFixedBits(
    _Out_ PAPPEX_REF_CR0_FIXED Cr0,
    _Out_ PAPPEX_REF_CR4_FIXED Cr4
);

#ifdef __cplusplus
}
#endif
