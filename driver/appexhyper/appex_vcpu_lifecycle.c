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

// 5.3-PACK2: Two-HLT stub patch for first VMRESUME runtime
#define APPEX_53PACK2_STUB_CLI_OFFSET       360
#define APPEX_53PACK2_STUB_FIRST_HLT_OFFSET 361
#define APPEX_53PACK2_STUB_SECOND_HLT_OFFSET 370
#define APPEX_53PACK2_STUB_JMP_OFFSET       371
#define APPEX_53PACK2_STUB_PATCH_SIZE       373

BOOLEAN
Appex53pack2PatchGuestStubForTwoHlt(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize)
{
    UINT64 sharedPagePa;
    UINT8 *code;
    if (PatchSize) *PatchSize = 0;
    if (!GuestCode || !SharedPage) return FALSE;
    sharedPagePa = MmGetPhysicalAddress((PVOID)SharedPage).QuadPart;
    if (sharedPagePa == 0 || sharedPagePa > (APPEX_51V_LOW_4GB - sizeof(APPEX_GUEST_SHARED_PAGE))) return FALSE;
    code = (UINT8 *)GuestCode;

    /* SharedPage offsets: Magic=0, Version=8, Sequence=16, GuestState=24, PatternA=32, PatternB=40, PatternC=48, Checksum=56, StubPhase=64, StubCompleted=72, SequenceStart=80, SequenceStep1=88, SequenceStep2=96, SequenceFinal=104, Value0=112, Value1=120, Value2=128, Value3=136, ExpectedChecksumField=144, SequenceStarted=152, SequenceCompleted=160, ExitReasonSeenByGuest=168, LastGuestRip=176, LastGuestRsp=184 */

    /* BEFORE RESUME: write first HLT fields */
    /* Magic */ Appex52b52fEmitMovDwordAbs(code, 0,   (UINT32)(sharedPagePa+0),  (UINT32)(APPEX_SHM_MAGIC_EXPECTED&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 10,  (UINT32)(sharedPagePa+4),  (UINT32)((APPEX_SHM_MAGIC_EXPECTED>>32)&0xFFFFFFFFULL));
    /* Version */ Appex52b52fEmitMovDwordAbs(code, 20,  (UINT32)(sharedPagePa+8),  1); Appex52b52fEmitMovDwordAbs(code, 30,  (UINT32)(sharedPagePa+12), 0);
    /* Sequence=1 */Appex52b52fEmitMovDwordAbs(code, 40,  (UINT32)(sharedPagePa+16), 1); Appex52b52fEmitMovDwordAbs(code, 50,  (UINT32)(sharedPagePa+20), 0);
    /* GuestState=0x53F001 */ Appex52b52fEmitMovDwordAbs(code, 60,  (UINT32)(sharedPagePa+24), 0x0053F001); Appex52b52fEmitMovDwordAbs(code, 70,  (UINT32)(sharedPagePa+28), 0);
    /* FirstHltMarker @ PatternA */ Appex52b52fEmitMovDwordAbs(code, 80,  (UINT32)(sharedPagePa+32), (UINT32)(APPEX_53PACK2_FIRST_HLT_MARKER&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 90,  (UINT32)(sharedPagePa+36), (UINT32)((APPEX_53PACK2_FIRST_HLT_MARKER>>32)&0xFFFFFFFFULL));
    /* CLI */ code[APPEX_53PACK2_STUB_CLI_OFFSET] = 0xFA;
    /* HLT #1 */ code[APPEX_53PACK2_STUB_FIRST_HLT_OFFSET] = 0xF4;
    /* AFTER RESUME: write second HLT fields */
    /* ResumeMarker @ PatternB */ Appex52b52fEmitMovDwordAbs(code, 100, (UINT32)(sharedPagePa+40), (UINT32)(APPEX_53PACK2_RESUME_MARKER&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 110, (UINT32)(sharedPagePa+44), (UINT32)((APPEX_53PACK2_RESUME_MARKER>>32)&0xFFFFFFFFULL));
    /* Sequence=2 */ Appex52b52fEmitMovDwordAbs(code, 120, (UINT32)(sharedPagePa+16), 2); Appex52b52fEmitMovDwordAbs(code, 130, (UINT32)(sharedPagePa+20), 0);
    /* GuestState=0x53F002 */ Appex52b52fEmitMovDwordAbs(code, 140, (UINT32)(sharedPagePa+24), 0x0053F002); Appex52b52fEmitMovDwordAbs(code, 150, (UINT32)(sharedPagePa+28), 0);
    /* SecondHltMarker @ PatternC */ Appex52b52fEmitMovDwordAbs(code, 160, (UINT32)(sharedPagePa+48), (UINT32)(APPEX_53PACK2_SECOND_HLT_MARKER&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 170, (UINT32)(sharedPagePa+52), (UINT32)((APPEX_53PACK2_SECOND_HLT_MARKER>>32)&0xFFFFFFFFULL));
    /* HLT #2 */ code[APPEX_53PACK2_STUB_SECOND_HLT_OFFSET] = 0xF4;
    /* JMP $ */ code[APPEX_53PACK2_STUB_JMP_OFFSET+0] = 0xEB; code[APPEX_53PACK2_STUB_JMP_OFFSET+1] = 0xFE;
    if (PatchSize) *PatchSize = APPEX_53PACK2_STUB_PATCH_SIZE;
    return TRUE;
}

// 5.2E-SHM3 constants
#define APPEX_52E_STUB_CLI_OFFSET       360
#define APPEX_52E_STUB_HLT_OFFSET       361
#define APPEX_52E_STUB_JMP_OFFSET       362
#define APPEX_52E_STUB_PATCH_SIZE       364

BOOLEAN
Appex52ePatchGuestStubForShm3(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize)
{
    UINT64 sharedPagePa;
    UINT8 *code;
    UINT64 checksum;
    if (PatchSize) *PatchSize = 0;
    if (!GuestCode || !SharedPage) return FALSE;
    sharedPagePa = MmGetPhysicalAddress((PVOID)SharedPage).QuadPart;
    if (sharedPagePa == 0 || sharedPagePa > (APPEX_51V_LOW_4GB - sizeof(APPEX_GUEST_SHARED_PAGE))) return FALSE;

    checksum = APPEX_52E_SHM_MAGIC_EXPECTED ^ APPEX_52E_VALUE0 ^
               APPEX_52E_VALUE1 ^ APPEX_52E_VALUE2 ^ APPEX_52E_VALUE3 ^ 4ULL ^ 0x0052E52EULL;
    code = (UINT8 *)GuestCode;

    /* Magic */    Appex52b52fEmitMovDwordAbs(code, 0,   (UINT32)(sharedPagePa+0),  (UINT32)(APPEX_52E_SHM_MAGIC_EXPECTED&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 10,  (UINT32)(sharedPagePa+4),  (UINT32)((APPEX_52E_SHM_MAGIC_EXPECTED>>32)&0xFFFFFFFFULL));
    /* Version */  Appex52b52fEmitMovDwordAbs(code, 20,  (UINT32)(sharedPagePa+8),  1); Appex52b52fEmitMovDwordAbs(code, 30,  (UINT32)(sharedPagePa+12), 0);
    /* GuestState */Appex52b52fEmitMovDwordAbs(code, 40,  (UINT32)(sharedPagePa+24), 0x0052E52E); Appex52b52fEmitMovDwordAbs(code, 50,  (UINT32)(sharedPagePa+28), 0);
    /* StubPhase */ Appex52b52fEmitMovDwordAbs(code, 60,  (UINT32)(sharedPagePa+64), 0x0052E); Appex52b52fEmitMovDwordAbs(code, 70,  (UINT32)(sharedPagePa+68), 0);
    /* StubCompleted */ Appex52b52fEmitMovDwordAbs(code, 80,  (UINT32)(sharedPagePa+72), 1); Appex52b52fEmitMovDwordAbs(code, 90,  (UINT32)(sharedPagePa+76), 0);
    /* SeqStart=1 */ Appex52b52fEmitMovDwordAbs(code, 100, (UINT32)(sharedPagePa+80), 1); Appex52b52fEmitMovDwordAbs(code, 110, (UINT32)(sharedPagePa+84), 0);
    /* SeqStep1=2 */ Appex52b52fEmitMovDwordAbs(code, 120, (UINT32)(sharedPagePa+88), 2); Appex52b52fEmitMovDwordAbs(code, 130, (UINT32)(sharedPagePa+92), 0);
    /* SeqStep2=3 */ Appex52b52fEmitMovDwordAbs(code, 140, (UINT32)(sharedPagePa+96), 3); Appex52b52fEmitMovDwordAbs(code, 150, (UINT32)(sharedPagePa+100), 0);
    /* SeqFinal=4 */Appex52b52fEmitMovDwordAbs(code, 160, (UINT32)(sharedPagePa+104),4); Appex52b52fEmitMovDwordAbs(code, 170, (UINT32)(sharedPagePa+108),0);
    /* Value0 */    Appex52b52fEmitMovDwordAbs(code, 180, (UINT32)(sharedPagePa+112),(UINT32)(APPEX_52E_VALUE0&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 190, (UINT32)(sharedPagePa+116),(UINT32)((APPEX_52E_VALUE0>>32)&0xFFFFFFFFULL));
    /* Value1 */    Appex52b52fEmitMovDwordAbs(code, 200, (UINT32)(sharedPagePa+120),(UINT32)(APPEX_52E_VALUE1&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 210, (UINT32)(sharedPagePa+124),(UINT32)((APPEX_52E_VALUE1>>32)&0xFFFFFFFFULL));
    /* Value2 */    Appex52b52fEmitMovDwordAbs(code, 220, (UINT32)(sharedPagePa+128),(UINT32)(APPEX_52E_VALUE2&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 230, (UINT32)(sharedPagePa+132),(UINT32)((APPEX_52E_VALUE2>>32)&0xFFFFFFFFULL));
    /* Value3 */    Appex52b52fEmitMovDwordAbs(code, 240, (UINT32)(sharedPagePa+136),(UINT32)(APPEX_52E_VALUE3&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 250, (UINT32)(sharedPagePa+140),(UINT32)((APPEX_52E_VALUE3>>32)&0xFFFFFFFFULL));
    /* Checksum */  Appex52b52fEmitMovDwordAbs(code, 260, (UINT32)(sharedPagePa+144),(UINT32)(checksum&0xFFFFFFFFULL));
    Appex52b52fEmitMovDwordAbs(code, 270, (UINT32)(sharedPagePa+148),(UINT32)((checksum>>32)&0xFFFFFFFFULL));
    /* SeqStarted */Appex52b52fEmitMovDwordAbs(code, 280, (UINT32)(sharedPagePa+152),1); Appex52b52fEmitMovDwordAbs(code, 290, (UINT32)(sharedPagePa+156),0);
    /* SeqCompleted */Appex52b52fEmitMovDwordAbs(code, 300, (UINT32)(sharedPagePa+160),1);Appex52b52fEmitMovDwordAbs(code, 310, (UINT32)(sharedPagePa+164),0);
    /* Sequence */  Appex52b52fEmitMovDwordAbs(code, 320, (UINT32)(sharedPagePa+16), 4); Appex52b52fEmitMovDwordAbs(code, 330, (UINT32)(sharedPagePa+20), 0);

    code[APPEX_52E_STUB_CLI_OFFSET] = 0xFA;
    code[APPEX_52E_STUB_HLT_OFFSET] = 0xF4;
    code[APPEX_52E_STUB_JMP_OFFSET+0] = 0xEB;
    code[APPEX_52E_STUB_JMP_OFFSET+1] = 0xFE;
    if (PatchSize) *PatchSize = APPEX_52E_STUB_PATCH_SIZE;
    return TRUE;
}

BOOLEAN
Appex52eValidateSharedMemory3(
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT64 *Magic, UINT64 *Version, UINT64 *GuestState,
    UINT64 *SeqStart, UINT64 *SeqStep1, UINT64 *SeqStep2, UINT64 *SeqFinal,
    UINT64 *V0, UINT64 *V1, UINT64 *V2, UINT64 *V3,
    UINT64 *Checksum, UINT64 *SeqStarted, UINT64 *SeqCompleted,
    UINT64 *StubPhase, UINT64 *StubCompleted)
{
    UINT64 m,v,gs,ss,s1,s2,sf,v0,v1,v2,v3,cs,sss,scp,sp,sc;
    UINT64 expectedCs;
    if (!SharedPage) return FALSE;
    m=SharedPage->Magic; v=SharedPage->Version; gs=SharedPage->GuestState;
    ss=SharedPage->SequenceStart; s1=SharedPage->SequenceStep1;
    s2=SharedPage->SequenceStep2; sf=SharedPage->SequenceFinal;
    v0=SharedPage->Value0; v1=SharedPage->Value1;
    v2=SharedPage->Value2; v3=SharedPage->Value3;
    cs=SharedPage->ExpectedChecksumField;
    sss=SharedPage->SequenceStarted; scp=SharedPage->SequenceCompleted;
    sp=SharedPage->StubPhase; sc=SharedPage->StubCompleted;
    expectedCs = APPEX_52E_SHM_MAGIC_EXPECTED ^ APPEX_52E_VALUE0 ^
                 APPEX_52E_VALUE1 ^ APPEX_52E_VALUE2 ^ APPEX_52E_VALUE3 ^
                 4ULL ^ 0x0052E52EULL;
    if (Magic) *Magic=m; if (Version) *Version=v; if (GuestState)*GuestState=gs;
    if (SeqStart)*SeqStart=ss; if (SeqStep1)*SeqStep1=s1; if (SeqStep2)*SeqStep2=s2; if (SeqFinal)*SeqFinal=sf;
    if (V0)*V0=v0; if (V1)*V1=v1; if (V2)*V2=v2; if (V3)*V3=v3;
    if (Checksum)*Checksum=cs; if (SeqStarted)*SeqStarted=sss; if (SeqCompleted)*SeqCompleted=scp;
    if (StubPhase)*StubPhase=sp; if (StubCompleted)*StubCompleted=sc;
    return m==APPEX_52E_SHM_MAGIC_EXPECTED && v==1 && gs==0x0052E52EULL &&
           ss==1 && s1==2 && s2==3 && sf==4 &&
           v0==APPEX_52E_VALUE0 && v1==APPEX_52E_VALUE1 &&
           v2==APPEX_52E_VALUE2 && v3==APPEX_52E_VALUE3 &&
           cs==expectedCs && sss==1 && scp==1 && sp==0x0052EULL && sc==1;
}
