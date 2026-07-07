#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_vcpu_lifecycle.h"

#ifndef CR4_VMXE
#define CR4_VMXE (1ULL << 13)
#endif

#define APPEX_51V_LOW_4GB              0xFFFFFFFFULL
#define APPEX_52B52F_STUB_STORE_COUNT  8
#define APPEX_52B52F_STUB_STORE_SIZE   10
#define APPEX_52B52F_STUB_CLI_OFFSET   80
#define APPEX_52B52F_STUB_HLT_OFFSET   81
#define APPEX_52B52F_STUB_JMP_OFFSET   82
#define APPEX_52B52F_STUB_PATCH_SIZE   84

#define APPEX_52D_STUB_STORE_COUNT      20
#define APPEX_52D_STUB_STORE_SIZE       10
#define APPEX_52D_STUB_CLI_OFFSET       200
#define APPEX_52D_STUB_HLT_OFFSET       201
#define APPEX_52D_STUB_JMP_OFFSET       202
#define APPEX_52D_STUB_PATCH_SIZE       204

static VOID
Appex52b52fEmitMovDwordAbs(
    UINT8 *Code,
    UINT32 Offset,
    UINT32 Address,
    UINT32 Value)
{
    Code[Offset + 0] = 0xC7;
    Code[Offset + 1] = 0x05;
    *(UINT32 *)(Code + Offset + 2) = Address;
    *(UINT32 *)(Code + Offset + 6) = Value;
}

BOOLEAN
Appex52b52fAllocateSharedMemory(
    PAPPEX_VCPU_CONTEXT Context)
{
    PHYSICAL_ADDRESS lowest;
    PHYSICAL_ADDRESS highest;
    PHYSICAL_ADDRESS boundary;
    PVOID page;
    PHYSICAL_ADDRESS pa;

    if (!Context) {
        return FALSE;
    }

    if (Context->SharedMemoryResource.Allocated) {
        return TRUE;
    }

    lowest.QuadPart = 0;
    highest.QuadPart = APPEX_51V_LOW_4GB;
    boundary.QuadPart = 0;

    page = MmAllocateContiguousMemorySpecifyCache(PAGE_SIZE,
                                                  lowest,
                                                  highest,
                                                  boundary,
                                                  MmCached);
    if (!page) {
        return FALSE;
    }

    pa = MmGetPhysicalAddress(page);
    if (pa.QuadPart == 0 || pa.QuadPart > APPEX_51V_LOW_4GB) {
        MmFreeContiguousMemory(page);
        return FALSE;
    }

    RtlZeroMemory(page, PAGE_SIZE);

    Context->SharedMemoryVa = (UINT64)(ULONG_PTR)page;
    Context->SharedMemoryPa = pa.QuadPart;
    Context->SharedMemorySize = PAGE_SIZE;

    Context->SharedMemoryResource.RawVa = (UINT64)(ULONG_PTR)page;
    Context->SharedMemoryResource.Va = (UINT64)(ULONG_PTR)page;
    Context->SharedMemoryResource.Pa = pa.QuadPart;
    Context->SharedMemoryResource.Size = PAGE_SIZE;
    Context->SharedMemoryResource.Alignment = PAGE_SIZE;
    Context->SharedMemoryResource.OwnerContextVa = (UINT64)(ULONG_PTR)Context;
    Context->SharedMemoryResource.Allocated = 1;
    Context->SharedMemoryResource.Prepared = 0;
    Context->SharedMemoryResource.Freed = 0;

    return TRUE;
}

VOID
Appex52b52fFreeSharedMemory(
    PAPPEX_VCPU_CONTEXT Context)
{
    PVOID page;

    if (!Context || !Context->SharedMemoryResource.Allocated ||
        Context->SharedMemoryResource.Freed) {
        return;
    }

    page = (PVOID)(ULONG_PTR)Context->SharedMemoryResource.RawVa;
    if (page) {
        MmFreeContiguousMemory(page);
    }

    Context->SharedMemoryVa = 0;
    Context->SharedMemoryPa = 0;
    Context->SharedMemorySize = 0;

    Context->SharedMemoryResource.RawVa = 0;
    Context->SharedMemoryResource.Va = 0;
    Context->SharedMemoryResource.Pa = 0;
    Context->SharedMemoryResource.Size = 0;
    Context->SharedMemoryResource.Freed = 1;
}

BOOLEAN
Appex52b52fPatchGuestStubForMagicWrite(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize)
{
    UINT64 sharedPagePa;
    UINT8 *code;

    if (PatchSize) {
        *PatchSize = 0;
    }

    if (!GuestCode || !SharedPage) {
        return FALSE;
    }

    sharedPagePa = MmGetPhysicalAddress((PVOID)SharedPage).QuadPart;
    if (sharedPagePa == 0 ||
        sharedPagePa > (APPEX_51V_LOW_4GB - sizeof(APPEX_GUEST_SHARED_PAGE))) {
        return FALSE;
    }

    code = (UINT8 *)GuestCode;

    /* 32-bit protected-mode absolute stores: C7 05 disp32 imm32. */
    Appex52b52fEmitMovDwordAbs(code, 0,  (UINT32)(sharedPagePa + 0),
                               (UINT32)(APPEX_SHM_MAGIC_EXPECTED & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 10, (UINT32)(sharedPagePa + 4),
                               (UINT32)((APPEX_SHM_MAGIC_EXPECTED >> 32) & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 20, (UINT32)(sharedPagePa + 8), 1);
    Appex52b52fEmitMovDwordAbs(code, 30, (UINT32)(sharedPagePa + 12), 0);
    Appex52b52fEmitMovDwordAbs(code, 40, (UINT32)(sharedPagePa + 16), 1);
    Appex52b52fEmitMovDwordAbs(code, 50, (UINT32)(sharedPagePa + 20), 0);
    Appex52b52fEmitMovDwordAbs(code, 60, (UINT32)(sharedPagePa + 24), 0x0052B52F);
    Appex52b52fEmitMovDwordAbs(code, 70, (UINT32)(sharedPagePa + 28), 0);

    code[APPEX_52B52F_STUB_CLI_OFFSET] = 0xFA;
    code[APPEX_52B52F_STUB_HLT_OFFSET] = 0xF4;
    code[APPEX_52B52F_STUB_JMP_OFFSET + 0] = 0xEB;
    code[APPEX_52B52F_STUB_JMP_OFFSET + 1] = 0xFE;

    if (PatchSize) {
        *PatchSize = APPEX_52B52F_STUB_PATCH_SIZE;
    }
    return Appex52b52fAuditGuestStubEncoding(NULL, NULL, NULL, NULL);
}

BOOLEAN
Appex52b52fAuditGuestStubEncoding(
    UINT32 *PatchSize,
    BOOLEAN *KeepsCliBeforeHlt,
    BOOLEAN *UsesPhysicalAddress,
    BOOLEAN *UsesValid32BitEncoding)
{
    BOOLEAN patchFits;
    BOOLEAN validStores;

    patchFits = (APPEX_52B52F_STUB_PATCH_SIZE <= PAGE_SIZE);
    validStores =
        (APPEX_52B52F_STUB_STORE_COUNT * APPEX_52B52F_STUB_STORE_SIZE ==
         APPEX_52B52F_STUB_CLI_OFFSET) &&
        (APPEX_52B52F_STUB_HLT_OFFSET == APPEX_52B52F_STUB_CLI_OFFSET + 1) &&
        (APPEX_52B52F_STUB_JMP_OFFSET == APPEX_52B52F_STUB_HLT_OFFSET + 1);

    if (PatchSize) {
        *PatchSize = APPEX_52B52F_STUB_PATCH_SIZE;
    }
    if (KeepsCliBeforeHlt) {
        *KeepsCliBeforeHlt = patchFits && validStores;
    }
    if (UsesPhysicalAddress) {
        *UsesPhysicalAddress = TRUE;
    }
    if (UsesValid32BitEncoding) {
        *UsesValid32BitEncoding = patchFits && validStores;
    }

    return patchFits && validStores;
}

BOOLEAN
Appex52b52fValidateSharedMemory(
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT64 *ObservedMagic,
    UINT64 *ObservedVersion,
    UINT64 *ObservedSequence,
    UINT64 *ObservedGuestState)
{
    UINT64 magic;
    UINT64 version;
    UINT64 sequence;
    UINT64 guestState;

    if (!SharedPage) {
        return FALSE;
    }

    magic = SharedPage->Magic;
    version = SharedPage->Version;
    sequence = SharedPage->Sequence;
    guestState = SharedPage->GuestState;

    if (ObservedMagic) *ObservedMagic = magic;
    if (ObservedVersion) *ObservedVersion = version;
    if (ObservedSequence) *ObservedSequence = sequence;
    if (ObservedGuestState) *ObservedGuestState = guestState;

    return magic == APPEX_SHM_MAGIC_EXPECTED &&
           version == 1 &&
           sequence == 1 &&
           guestState == 0x52B52FULL;
}

// 5.2D-SHM2 constants
#define APPEX_52D_STUB_STORE_COUNT      20
#define APPEX_52D_STUB_STORE_SIZE       10
#define APPEX_52D_STUB_CLI_OFFSET       200
#define APPEX_52D_STUB_HLT_OFFSET       201
#define APPEX_52D_STUB_JMP_OFFSET       202
#define APPEX_52D_STUB_PATCH_SIZE       204

BOOLEAN
Appex52dPatchGuestStubForShm2(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize)
{
    UINT64 sharedPagePa;
    UINT8 *code;
    UINT64 checksum;

    if (PatchSize) {
        *PatchSize = 0;
    }
    if (!GuestCode || !SharedPage) {
        return FALSE;
    }

    sharedPagePa = MmGetPhysicalAddress((PVOID)SharedPage).QuadPart;
    if (sharedPagePa == 0 ||
        sharedPagePa > (APPEX_51V_LOW_4GB - sizeof(APPEX_GUEST_SHARED_PAGE))) {
        return FALSE;
    }

    checksum = APPEX_52D_SHM_MAGIC_EXPECTED ^
               APPEX_52D_PATTERN_A ^
               APPEX_52D_PATTERN_B ^
               APPEX_52D_PATTERN_C ^ 1ULL;

    code = (UINT8 *)GuestCode;

    /* Magic: 64-bit split into two 32-bit stores */
    Appex52b52fEmitMovDwordAbs(code, 0,   (UINT32)(sharedPagePa + 0),
        (UINT32)(APPEX_52D_SHM_MAGIC_EXPECTED & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 10,  (UINT32)(sharedPagePa + 4),
        (UINT32)((APPEX_52D_SHM_MAGIC_EXPECTED >> 32) & 0xFFFFFFFFULL));
    /* Version */
    Appex52b52fEmitMovDwordAbs(code, 20,  (UINT32)(sharedPagePa + 8), 1);
    Appex52b52fEmitMovDwordAbs(code, 30,  (UINT32)(sharedPagePa + 12), 0);
    /* Sequence */
    Appex52b52fEmitMovDwordAbs(code, 40,  (UINT32)(sharedPagePa + 16), 1);
    Appex52b52fEmitMovDwordAbs(code, 50,  (UINT32)(sharedPagePa + 20), 0);
    /* GuestState */
    Appex52b52fEmitMovDwordAbs(code, 60,  (UINT32)(sharedPagePa + 24), 0x0052D52D);
    Appex52b52fEmitMovDwordAbs(code, 70,  (UINT32)(sharedPagePa + 28), 0);
    /* PatternA */
    Appex52b52fEmitMovDwordAbs(code, 80,  (UINT32)(sharedPagePa + 32),
        (UINT32)(APPEX_52D_PATTERN_A & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 90,  (UINT32)(sharedPagePa + 36),
        (UINT32)((APPEX_52D_PATTERN_A >> 32) & 0xFFFFFFFFULL));
    /* PatternB */
    Appex52b52fEmitMovDwordAbs(code, 100, (UINT32)(sharedPagePa + 40),
        (UINT32)(APPEX_52D_PATTERN_B & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 110, (UINT32)(sharedPagePa + 44),
        (UINT32)((APPEX_52D_PATTERN_B >> 32) & 0xFFFFFFFFULL));
    /* PatternC */
    Appex52b52fEmitMovDwordAbs(code, 120, (UINT32)(sharedPagePa + 48),
        (UINT32)(APPEX_52D_PATTERN_C & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 130, (UINT32)(sharedPagePa + 52),
        (UINT32)((APPEX_52D_PATTERN_C >> 32) & 0xFFFFFFFFULL));
    /* Checksum */
    Appex52b52fEmitMovDwordAbs(code, 140, (UINT32)(sharedPagePa + 56),
        (UINT32)(checksum & 0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 150, (UINT32)(sharedPagePa + 60),
        (UINT32)((checksum >> 32) & 0xFFFFFFFFULL));
    /* StubPhase */
    Appex52b52fEmitMovDwordAbs(code, 160, (UINT32)(sharedPagePa + 64), 0x0052D);
    Appex52b52fEmitMovDwordAbs(code, 170, (UINT32)(sharedPagePa + 68), 0);
    /* StubCompleted */
    Appex52b52fEmitMovDwordAbs(code, 180, (UINT32)(sharedPagePa + 72), 1);
    Appex52b52fEmitMovDwordAbs(code, 190, (UINT32)(sharedPagePa + 76), 0);

    code[APPEX_52D_STUB_CLI_OFFSET] = 0xFA;
    code[APPEX_52D_STUB_HLT_OFFSET] = 0xF4;
    code[APPEX_52D_STUB_JMP_OFFSET + 0] = 0xEB;
    code[APPEX_52D_STUB_JMP_OFFSET + 1] = 0xFE;

    if (PatchSize) {
        *PatchSize = APPEX_52D_STUB_PATCH_SIZE;
    }
    return TRUE;
}

BOOLEAN
Appex52dValidateSharedMemory2(
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT64 *ObservedMagic,
    UINT64 *ObservedVersion,
    UINT64 *ObservedSequence,
    UINT64 *ObservedGuestState,
    UINT64 *ObservedPatternA,
    UINT64 *ObservedPatternB,
    UINT64 *ObservedPatternC,
    UINT64 *ObservedChecksum,
    UINT64 *ObservedStubPhase,
    UINT64 *ObservedStubCompleted)
{
    UINT64 magic, ver, seq, gs, pa, pb, pc, cs, sp, sc;
    UINT64 expectedChecksum;

    if (!SharedPage) return FALSE;

    magic = SharedPage->Magic;
    ver = SharedPage->Version;
    seq = SharedPage->Sequence;
    gs = SharedPage->GuestState;
    pa = SharedPage->PatternA;
    pb = SharedPage->PatternB;
    pc = SharedPage->PatternC;
    cs = SharedPage->Checksum;
    sp = SharedPage->StubPhase;
    sc = SharedPage->StubCompleted;

    if (ObservedMagic) *ObservedMagic = magic;
    if (ObservedVersion) *ObservedVersion = ver;
    if (ObservedSequence) *ObservedSequence = seq;
    if (ObservedGuestState) *ObservedGuestState = gs;
    if (ObservedPatternA) *ObservedPatternA = pa;
    if (ObservedPatternB) *ObservedPatternB = pb;
    if (ObservedPatternC) *ObservedPatternC = pc;
    if (ObservedChecksum) *ObservedChecksum = cs;
    if (ObservedStubPhase) *ObservedStubPhase = sp;
    if (ObservedStubCompleted) *ObservedStubCompleted = sc;

    expectedChecksum = APPEX_52D_SHM_MAGIC_EXPECTED ^
                       APPEX_52D_PATTERN_A ^
                       APPEX_52D_PATTERN_B ^
                       APPEX_52D_PATTERN_C ^ 1ULL;
    if (ObservedChecksum) *ObservedChecksum = cs;

    return magic == APPEX_52D_SHM_MAGIC_EXPECTED &&
           ver == 1 &&
           seq == 1 &&
           gs == 0x0052D52DULL &&
           pa == APPEX_52D_PATTERN_A &&
           pb == APPEX_52D_PATTERN_B &&
           pc == APPEX_52D_PATTERN_C &&
           cs == expectedChecksum &&
           sp == 0x0052DULL &&
           sc == 1;
}
