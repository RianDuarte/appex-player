#pragma once
#include "appex_device.h"

#define APPEX_EPT_MAX_REGIONS          8
#define APPEX_EPT_PLANNED_LEVELS       4
#define APPEX_EPT_PLANNED_MEMORY_TYPE  6
#define APPEX_EPT_PAGE_WALK_LENGTH     4

#define APPEX_EPT_DRY_RUN_MAPPED_SIZE  0x00200000ULL
#define APPEX_EPT_4KB_PAGE_SIZE        0x1000ULL
#define APPEX_EPT_2MB_PAGE_SIZE        0x200000ULL

#define APPEX_EPT_ENTRY_READABLE       0x001ULL
#define APPEX_EPT_ENTRY_WRITABLE       0x002ULL
#define APPEX_EPT_ENTRY_EXECUTABLE     0x004ULL
#define APPEX_EPT_ENTRY_MT_WB          0x030ULL
#define APPEX_EPT_ENTRY_IPAT           0x040ULL
#define APPEX_EPT_ENTRY_PFN_SHIFT      12

#define APPEX_EPT_PML4_ENTRIES         512
#define APPEX_EPT_PDPT_ENTRIES         512
#define APPEX_EPT_PD_ENTRIES           512
#define APPEX_EPT_PT_ENTRIES           512
#define APPEX_EPT_PT_PER_2MB           1
#define APPEX_EPT_DRY_RUN_PT_COUNT     1

typedef struct _APPEX_EPT_TABLES {
    PVOID  Pml4Va;
    UINT64 Pml4Pa;
    PVOID  PdptVa;
    UINT64 PdptPa;
    PVOID  PdVa;
    UINT64 PdPa;
    PVOID  PtVa;
    UINT64 PtPa;
    UINT64 Eptp;
    UINT64 TableCount;
    UINT64 MappedPages;
    UINT64 MappedBytes;
    UINT64 FailureMask;
} APPEX_EPT_TABLES;

typedef APPEX_EPT_TABLES *PAPPEX_EPT_TABLES;

typedef struct _APPEX_EPT_REGION {
    UINT64  GuestPhysicalBase;
    UINT64  Size;
    UINT64  Permissions;
    BOOLEAN Supports2MbPages;
    BOOLEAN Supports1GbPages;
    CHAR    Description[48];
} APPEX_EPT_REGION;

#define APPEX_EPT_PERM_READ     0x00000001
#define APPEX_EPT_PERM_WRITE    0x00000002
#define APPEX_EPT_PERM_EXECUTE  0x00000004

typedef struct _APPEX_EPT_PLAN {
    UINT32  EptLevels;
    UINT32  PageWalkLength;
    UINT32  MemoryType;
    BOOLEAN AdBitsEnabled;
    BOOLEAN ExecuteOnlySupported;
    BOOLEAN PlanReady;
    BOOLEAN EptActive;
    UINT32  RegionCount;
    UINT64  ValidationMask;
    UINT64  FailureMask;
} APPEX_EPT_PLAN;
typedef APPEX_EPT_PLAN *PAPPEX_EPT_PLAN;

UINT32 AppexGetEptRegionCount(void);
void   AppexGetEptPlanSummary(PAPPEX_EPT_PLAN Plan);
BOOLEAN AppexEptPlanReady(void);

NTSTATUS AppexEptAllocateDryRun(PAPPEX_EPT_TABLES Tables);
NTSTATUS AppexEptBuildIdentityMapDryRun(PAPPEX_EPT_TABLES Tables);
NTSTATUS AppexEptValidateDryRun(PAPPEX_EPT_TABLES Tables);
VOID     AppexEptFreeDryRun(PAPPEX_EPT_TABLES Tables);
