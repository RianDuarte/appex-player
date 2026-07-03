#pragma once

#include <ntddk.h>
#include "appex_device.h"
#include "appex_51k_vm_lifecycle.h"

//
// Fase 5.1L — VMCS Host/Guest State Audit
//

// Segment descriptor helpers
BOOLEAN AppexBuildSegmentAccessRights(
    BOOLEAN IsCode,
    BOOLEAN Present,
    UINT8   Dpl,
    BOOLEAN Writable,
    BOOLEAN Readable,
    BOOLEAN Conforming,
    BOOLEAN Executable,
    BOOLEAN LongMode,
    BOOLEAN DefaultBig,
    BOOLEAN Granularity,
    PUINT64 AccessRights
);

VOID AppexBuildVmcsSegmentState(
    UINT32  Selector,
    UINT64  Base,
    UINT64  Limit,
    UINT64  AccessRights,
    PAPPEX_51L_SEGMENT_AUDIT Segment
);

BOOLEAN AppexValidateVmcsSegmentState(PAPPEX_51L_SEGMENT_AUDIT Segment,
                                       BOOLEAN IsCode, BOOLEAN IsTr);

// Flat 32-bit PM segment builder
VOID AppexBuildFlat32Segment(UINT32 Selector, BOOLEAN IsCode,
                              PAPPEX_51L_SEGMENT_AUDIT Segment);

// TR/LDTR synthetic builders
VOID AppexBuildMinimalTrSegment(PAPPEX_51L_SEGMENT_AUDIT Segment);
VOID AppexBuildUnusableLdtrSegment(PAPPEX_51L_SEGMENT_AUDIT Segment);

// Host state helpers
BOOLEAN AppexValidateHostSelector(USHORT Selector);
BOOLEAN AppexIsCanonicalAddress(UINT64 Value);

// Main audit function
NTSTATUS Appex51lVmcsStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                 PAPPEX_51L_VMCS_STATE_AUDIT_RESULT Result);
