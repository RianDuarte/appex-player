// APPEXPlayer - Incremental 4-HLT Guest Stub Builder/Validator
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>

#define APPEX_54_STUB4_MAGIC              0x4150504558543448ULL
#define APPEX_54_STUB4_VERSION            1
#define APPEX_54_STUB4_MAX_SIZE           512
#define APPEX_54_STUB4_EXPECTED_HLTS      4
#define APPEX_54_STUB4_MARKER0            0x5400000000000001ULL
#define APPEX_54_STUB4_MARKER1            0x5400000000000002ULL
#define APPEX_54_STUB4_MARKER2            0x5400000000000003ULL
#define APPEX_54_STUB4_MARKER3            0x5400000000000004ULL
#define APPEX_54_STUB4_DONE               0x5400D0AEE0000001ULL

typedef struct _APPEX_54_STUB4_LAYOUT {
    UINT64 Magic;
    UINT32 Version;
    UINT32 StubSize;
    UINT32 HltCount;
    UINT32 HltOffsets[4];
    UINT32 SequenceWriteOffsets[4];
    UINT32 MarkerWriteOffsets[4];
    UINT32 DoneWriteOffset;
    UINT32 FinalJmpOffset;
    BOOLEAN Valid;
    BOOLEAN IncrementalWrites;
    BOOLEAN FinalJmpAfterFourthHlt;
} APPEX_54_STUB4_LAYOUT;

typedef APPEX_54_STUB4_LAYOUT *PAPPEX_54_STUB4_LAYOUT;

NTSTATUS
Appex54Stub4Build(
    _Out_writes_bytes_(OutputSize) UINT8* Output,
    _In_ UINT32 OutputSize,
    _In_ UINT64 SharedMemoryGuestVa,
    _Out_ PAPPEX_54_STUB4_LAYOUT Layout
);

BOOLEAN
Appex54Stub4ValidateLayout(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
);

BOOLEAN
Appex54Stub4ValidateIncrementalContract(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
);

BOOLEAN
Appex54Stub4ValidateHltOffsets(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
);

BOOLEAN
Appex54Stub4ValidateFinalJmp(
    _In_reads_bytes_(StubSize) const UINT8* Stub,
    _In_ UINT32 StubSize,
    _In_ const APPEX_54_STUB4_LAYOUT* Layout
);

#ifdef __cplusplus
}
#endif
