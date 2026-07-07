// APPEXPlayer - Incremental 4-HLT Guest Stub Builder/Validator
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_54_stub4.h"

#define MOV_RBX_IMM64      0xBB
#define MOV_RAX_IMM64      0xB8
#define MOV_RBX_RAX_PREFIX 0x48
#define MOV_RBX_RAX_OPCODE 0x89
#define MOV_RBX_RAX_MODRM  0x43
#define HLT_OPCODE          0xF4
#define JMP_SHORT_OPCODE    0xEB
#define JMP_SHORT_MINUS2    0xFE

#define SHM_OFFSET_MAGIC    0x00
#define SHM_OFFSET_VERSION  0x08
#define SHM_OFFSET_SEQUENCE 0x10
#define SHM_OFFSET_MARKER0  0x18
#define SHM_OFFSET_MARKER1  0x20
#define SHM_OFFSET_MARKER2  0x28
#define SHM_OFFSET_MARKER3  0x30
#define SHM_OFFSET_DONE     0x38

static
VOID
Appex54Stub4WriteMovRbxImm64(
    _Out_writes_bytes_(10) UINT8* Ptr,
    _In_ UINT64 Value
)
{
    Ptr[0] = MOV_RBX_RAX_PREFIX;
    Ptr[1] = MOV_RBX_IMM64;
    *(UINT64*)(Ptr + 2) = Value;
}

static
VOID
Appex54Stub4WriteMovRaxImm64(
    _Out_writes_bytes_(10) UINT8* Ptr,
    _In_ UINT64 Value
)
{
    Ptr[0] = MOV_RBX_RAX_PREFIX;
    Ptr[1] = MOV_RAX_IMM64;
    *(UINT64*)(Ptr + 2) = Value;
}

static
VOID
Appex54Stub4WriteMovRbxOffsetRax(
    _Out_writes_bytes_(4) UINT8* Ptr,
    _In_ UINT8 Disp8
)
{
    Ptr[0] = MOV_RBX_RAX_PREFIX;
    Ptr[1] = MOV_RBX_RAX_OPCODE;
    Ptr[2] = MOV_RBX_RAX_MODRM;
    Ptr[3] = Disp8;
}

static
VOID
Appex54Stub4WriteHlt(
    _Out_writes_bytes_(1) UINT8* Ptr
)
{
    Ptr[0] = HLT_OPCODE;
}

static
VOID
Appex54Stub4WriteJmpDollar(
    _Out_writes_bytes_(2) UINT8* Ptr
)
{
    Ptr[0] = JMP_SHORT_OPCODE;
    Ptr[1] = JMP_SHORT_MINUS2;
}

NTSTATUS
Appex54Stub4Build(
    _Out_writes_bytes_(OutputSize) UINT8* Output,
    _In_ UINT32 OutputSize,
    _In_ UINT64 SharedMemoryGuestVa,
    _Out_ PAPPEX_54_STUB4_LAYOUT Layout
)
{
    UINT32 offset;

    if (!Output || !Layout) return STATUS_INVALID_PARAMETER;
    if (OutputSize < APPEX_54_STUB4_MAX_SIZE) return STATUS_BUFFER_TOO_SMALL;
    if (SharedMemoryGuestVa == 0) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Output, OutputSize);
    RtlZeroMemory(Layout, sizeof(*Layout));

    offset = 0;

    // mov rbx, SharedMemoryGuestVa
    Appex54Stub4WriteMovRbxImm64(Output + offset, SharedMemoryGuestVa);
    offset += 10;

    // mov rax, APPEX_54_STUB4_MAGIC
    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_MAGIC);
    offset += 10;
    // mov [rbx+0x00], rax
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_MAGIC);
    offset += 4;

    // mov rax, APPEX_54_STUB4_VERSION
    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_VERSION);
    offset += 10;
    // mov [rbx+0x08], rax
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_VERSION);
    offset += 4;

    // Block 1: Sequence=1, Marker0, HLT
    Appex54Stub4WriteMovRaxImm64(Output + offset, 1);
    Layout->SequenceWriteOffsets[0] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_SEQUENCE);
    offset += 4;

    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_MARKER0);
    Layout->MarkerWriteOffsets[0] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_MARKER0);
    offset += 4;

    Layout->HltOffsets[0] = offset;
    Appex54Stub4WriteHlt(Output + offset);
    offset += 1;

    // Block 2: Sequence=2, Marker1, HLT
    Appex54Stub4WriteMovRaxImm64(Output + offset, 2);
    Layout->SequenceWriteOffsets[1] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_SEQUENCE);
    offset += 4;

    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_MARKER1);
    Layout->MarkerWriteOffsets[1] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_MARKER1);
    offset += 4;

    Layout->HltOffsets[1] = offset;
    Appex54Stub4WriteHlt(Output + offset);
    offset += 1;

    // Block 3: Sequence=3, Marker2, HLT
    Appex54Stub4WriteMovRaxImm64(Output + offset, 3);
    Layout->SequenceWriteOffsets[2] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_SEQUENCE);
    offset += 4;

    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_MARKER2);
    Layout->MarkerWriteOffsets[2] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_MARKER2);
    offset += 4;

    Layout->HltOffsets[2] = offset;
    Appex54Stub4WriteHlt(Output + offset);
    offset += 1;

    // Block 4: Sequence=4, Marker3, Done, HLT
    Appex54Stub4WriteMovRaxImm64(Output + offset, 4);
    Layout->SequenceWriteOffsets[3] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_SEQUENCE);
    offset += 4;

    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_MARKER3);
    Layout->MarkerWriteOffsets[3] = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_MARKER3);
    offset += 4;

    Appex54Stub4WriteMovRaxImm64(Output + offset, APPEX_54_STUB4_DONE);
    Layout->DoneWriteOffset = offset;
    offset += 10;
    Appex54Stub4WriteMovRbxOffsetRax(Output + offset, SHM_OFFSET_DONE);
    offset += 4;

    Layout->HltOffsets[3] = offset;
    Appex54Stub4WriteHlt(Output + offset);
    offset += 1;

    // Final JMP $
    Layout->FinalJmpOffset = offset;
    Appex54Stub4WriteJmpDollar(Output + offset);
    offset += 2;

    Layout->Magic = APPEX_54_STUB4_MAGIC;
    Layout->Version = APPEX_54_STUB4_VERSION;
    Layout->StubSize = offset;
    Layout->HltCount = APPEX_54_STUB4_EXPECTED_HLTS;
    Layout->Valid = TRUE;
    Layout->IncrementalWrites = TRUE;
    Layout->FinalJmpAfterFourthHlt = TRUE;

    return STATUS_SUCCESS;
}

BOOLEAN
Appex54Stub4ValidateLayout(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
)
{
    UINT32 i;

    if (!Stub || !Layout) return FALSE;
    if (Layout->Magic != APPEX_54_STUB4_MAGIC) return FALSE;
    if (Layout->Version != APPEX_54_STUB4_VERSION) return FALSE;
    if (Layout->StubSize != StubSize) return FALSE;
    if (Layout->StubSize > APPEX_54_STUB4_MAX_SIZE) return FALSE;
    if (Layout->HltCount != APPEX_54_STUB4_EXPECTED_HLTS) return FALSE;

    for (i = 0; i < Layout->HltCount; i++) {
        if (Layout->HltOffsets[i] >= StubSize) return FALSE;
        if (Stub[Layout->HltOffsets[i]] != HLT_OPCODE) return FALSE;
    }

    for (i = 0; i < Layout->HltCount; i++) {
        if (Layout->SequenceWriteOffsets[i] + 10 > StubSize) return FALSE;
        if (Layout->MarkerWriteOffsets[i] + 10 > StubSize) return FALSE;
    }

    if (Layout->HltCount > 0) {
        if (Layout->DoneWriteOffset + 10 > StubSize) return FALSE;
    }

    if (Layout->FinalJmpOffset + 2 > StubSize) return FALSE;

    if (Layout->FinalJmpOffset == 0) return FALSE;

    return TRUE;
}

BOOLEAN
Appex54Stub4ValidateIncrementalContract(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
)
{
    UINT32 i;

    if (!Stub || !Layout) return FALSE;
    if (!Appex54Stub4ValidateLayout(Stub, StubSize, Layout)) return FALSE;

    // Check HLT offsets are in ascending order
    for (i = 1; i < Layout->HltCount; i++) {
        if (Layout->HltOffsets[i] <= Layout->HltOffsets[i - 1]) return FALSE;
    }

    // Check sequence writes are before their respective HLTs
    for (i = 0; i < Layout->HltCount; i++) {
        UINT32 seqWrite = Layout->SequenceWriteOffsets[i];
        if (seqWrite >= Layout->HltOffsets[i]) return FALSE;

        // Sequence write must be after previous HLT (if not first)
        if (i > 0 && seqWrite <= Layout->HltOffsets[i - 1]) return FALSE;
    }

    // Check marker writes are before their respective HLTs and after previous HLTs
    for (i = 0; i < Layout->HltCount; i++) {
        UINT32 markerWrite = Layout->MarkerWriteOffsets[i];
        if (markerWrite >= Layout->HltOffsets[i]) return FALSE;

        // Marker write must be after previous HLT (if not first)
        if (i > 0 && markerWrite <= Layout->HltOffsets[i - 1]) return FALSE;
    }

    // Check Done write is before last HLT and after second-to-last HLT
    if (Layout->HltCount >= 2) {
        UINT32 doneWrite = Layout->DoneWriteOffset;
        if (doneWrite >= Layout->HltOffsets[Layout->HltCount - 1]) return FALSE;
        if (Layout->HltCount >= 2 && doneWrite <= Layout->HltOffsets[Layout->HltCount - 2]) return FALSE;
    }

    return TRUE;
}

BOOLEAN
Appex54Stub4ValidateHltOffsets(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
)
{
    UINT32 i;

    if (!Stub || !Layout) return FALSE;
    if (!Appex54Stub4ValidateLayout(Stub, StubSize, Layout)) return FALSE;

    for (i = 0; i < Layout->HltCount; i++) {
        if (Layout->HltOffsets[i] >= StubSize) return FALSE;
        if (Stub[Layout->HltOffsets[i]] != HLT_OPCODE) return FALSE;
    }

    return TRUE;
}

BOOLEAN
Appex54Stub4ValidateFinalJmp(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
)
{
    if (!Stub || !Layout) return FALSE;
    if (!Appex54Stub4ValidateLayout(Stub, StubSize, Layout)) return FALSE;

    if (Layout->FinalJmpOffset + 2 > StubSize) return FALSE;
    if (Stub[Layout->FinalJmpOffset] != JMP_SHORT_OPCODE) return FALSE;
    if (Stub[Layout->FinalJmpOffset + 1] != JMP_SHORT_MINUS2) return FALSE;

    return TRUE;
}
