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
// EPT entry structures — adapted from hvpp ia32/ept.h (MIT)
//

//
// EPT memory types
//
#define APPEX_REF_EPT_MT_UC           0
#define APPEX_REF_EPT_MT_WC           1
#define APPEX_REF_EPT_MT_WT           4
#define APPEX_REF_EPT_MT_WP           5
#define APPEX_REF_EPT_MT_WB           6

//
// EPT access flags
//
#define APPEX_REF_EPT_READ            0x001
#define APPEX_REF_EPT_WRITE           0x002
#define APPEX_REF_EPT_EXECUTE         0x004
#define APPEX_REF_EPT_READ_WRITE      0x003
#define APPEX_REF_EPT_ALL             0x007

//
// EPT PML4 entry
//
typedef union _APPEX_REF_EPT_PML4E {
    UINT64 Flags;
    struct {
        UINT64 ReadAccess : 1;
        UINT64 WriteAccess : 1;
        UINT64 ExecuteAccess : 1;
        UINT64 Reserved0 : 5;
        UINT64 Accessed : 1;
        UINT64 Reserved1 : 1;
        UINT64 UserModeExecute : 1;
        UINT64 Reserved2 : 1;
        UINT64 PageFrameNumber : 36;
        UINT64 Reserved3 : 15;
        UINT64 SuppressVe : 1;
    };
} APPEX_REF_EPT_PML4E;
typedef APPEX_REF_EPT_PML4E *PAPPEX_REF_EPT_PML4E;

//
// EPT PDPT entry (non-leaf)
//
typedef union _APPEX_REF_EPT_PDPTE {
    UINT64 Flags;
    struct {
        UINT64 ReadAccess : 1;
        UINT64 WriteAccess : 1;
        UINT64 ExecuteAccess : 1;
        UINT64 Reserved0 : 5;
        UINT64 Accessed : 1;
        UINT64 Reserved1 : 1;
        UINT64 UserModeExecute : 1;
        UINT64 Reserved2 : 1;
        UINT64 PageFrameNumber : 36;
        UINT64 Reserved3 : 15;
        UINT64 SuppressVe : 1;
    };
} APPEX_REF_EPT_PDPTE;
typedef APPEX_REF_EPT_PDPTE *PAPPEX_REF_EPT_PDPTE;

//
// EPT PDPT entry (1GB large page)
//
typedef union _APPEX_REF_EPT_PDPTE_1GB {
    UINT64 Flags;
    struct {
        UINT64 ReadAccess : 1;
        UINT64 WriteAccess : 1;
        UINT64 ExecuteAccess : 1;
        UINT64 MemoryType : 3;
        UINT64 IgnorePat : 1;
        UINT64 LargePage : 1;
        UINT64 Accessed : 1;
        UINT64 Dirty : 1;
        UINT64 UserModeExecute : 1;
        UINT64 Reserved0 : 19;
        UINT64 PageFrameNumber : 18;
        UINT64 Reserved1 : 15;
        UINT64 SuppressVe : 1;
    };
} APPEX_REF_EPT_PDPTE_1GB;
typedef APPEX_REF_EPT_PDPTE_1GB *PAPPEX_REF_EPT_PDPTE_1GB;

//
// EPT PD entry (non-leaf)
//
typedef union _APPEX_REF_EPT_PDE {
    UINT64 Flags;
    struct {
        UINT64 ReadAccess : 1;
        UINT64 WriteAccess : 1;
        UINT64 ExecuteAccess : 1;
        UINT64 Reserved0 : 5;
        UINT64 Accessed : 1;
        UINT64 Reserved1 : 1;
        UINT64 UserModeExecute : 1;
        UINT64 Reserved2 : 1;
        UINT64 PageFrameNumber : 36;
        UINT64 Reserved3 : 15;
        UINT64 SuppressVe : 1;
    };
} APPEX_REF_EPT_PDE;
typedef APPEX_REF_EPT_PDE *PAPPEX_REF_EPT_PDE;

//
// EPT PD entry (2MB large page)
//
typedef union _APPEX_REF_EPT_PDE_2MB {
    UINT64 Flags;
    struct {
        UINT64 ReadAccess : 1;
        UINT64 WriteAccess : 1;
        UINT64 ExecuteAccess : 1;
        UINT64 MemoryType : 3;
        UINT64 IgnorePat : 1;
        UINT64 LargePage : 1;
        UINT64 Accessed : 1;
        UINT64 Dirty : 1;
        UINT64 UserModeExecute : 1;
        UINT64 Reserved0 : 10;
        UINT64 PageFrameNumber : 27;
        UINT64 Reserved1 : 15;
        UINT64 SuppressVe : 1;
    };
} APPEX_REF_EPT_PDE_2MB;
typedef APPEX_REF_EPT_PDE_2MB *PAPPEX_REF_EPT_PDE_2MB;

//
// EPT PT entry (4KB)
//
typedef union _APPEX_REF_EPT_PTE {
    UINT64 Flags;
    struct {
        UINT64 ReadAccess : 1;
        UINT64 WriteAccess : 1;
        UINT64 ExecuteAccess : 1;
        UINT64 MemoryType : 3;
        UINT64 IgnorePat : 1;
        UINT64 Reserved0 : 1;
        UINT64 Accessed : 1;
        UINT64 Dirty : 1;
        UINT64 UserModeExecute : 1;
        UINT64 Reserved1 : 1;
        UINT64 PageFrameNumber : 36;
        UINT64 Reserved2 : 15;
        UINT64 SuppressVe : 1;
    };
} APPEX_REF_EPT_PTE;
typedef APPEX_REF_EPT_PTE *PAPPEX_REF_EPT_PTE;

//
// EPT Pointer (EPTP)
//
typedef union _APPEX_REF_EPTP {
    UINT64 Flags;
    struct {
        UINT64 MemoryType : 3;
        UINT64 PageWalkLength : 3;
        UINT64 EnableAccessDirty : 1;
        UINT64 Reserved0 : 5;
        UINT64 PageFrameNumber : 36;
        UINT64 Reserved1 : 15;
        UINT64 EnableSupervisorShadowStack : 1;
    };
} APPEX_REF_EPTP;
typedef APPEX_REF_EPTP *PAPPEX_REF_EPTP;

//
// EPT plan for identity mapping with 2MB pages
//
typedef struct _APPEX_REF_EPT_2MB_PLAN {
    UINT64  MaxPhysicalAddress;
    UINT32  PageWalkLevel;
    UINT32  PdptCount;       // Number of PDPT entries needed
    UINT32  PdCount;         // Number of PD entries per PDPT
    UINT64  Pml4Pa;          // Physical address of PML4
    UINT64  PdptPa;          // Physical address of PDPT
    UINT64  PdPa;            // Physical address of PD array
    UINT32  EptMemoryType;
    UINT32  EptAccessFlags;
    BOOLEAN Use2MbPages;
    BOOLEAN Use1GbPages;
    BOOLEAN EnableAccessDirty;
} APPEX_REF_EPT_2MB_PLAN;
typedef APPEX_REF_EPT_2MB_PLAN *PAPPEX_REF_EPT_2MB_PLAN;

//
// Build an EPT plan for identity mapping with 2MB pages.
// Adapted from hvpp ept.cpp and jonomango/hv ept.cpp.
//
VOID
NTAPI
AppexRefBuildEpt2MbPlan(
    _In_ UINT64 MaxPhysicalAddress,
    _Out_ PAPPEX_REF_EPT_2MB_PLAN Plan
);

//
// Build EPTP from a plan.
//
APPEX_REF_EPTP
NTAPI
AppexRefBuildEptp(
    _In_ PAPPEX_REF_EPT_2MB_PLAN Plan,
    _In_ UINT64 Pml4PhysicalAddress
);

//
// Validate the EPT plan against CPU capabilities.
//
BOOLEAN
NTAPI
AppexRefValidateEptPlan(
    _In_ PAPPEX_REF_EPT_2MB_PLAN Plan
);

//
// Validate EPTP fields are sane.
//
BOOLEAN
NTAPI
AppexRefValidateEptp(
    _In_ APPEX_REF_EPTP Eptp
);

//
// Plan cleanup (currently a no-op for audit-only, validates cleanup model).
//
BOOLEAN
NTAPI
AppexRefCleanupEptPlan(
    _In_ PAPPEX_REF_EPT_2MB_PLAN Plan
);

#ifdef __cplusplus
}
#endif
