#pragma once

#include <ntddk.h>
#include "appex_device.h"

//
// Fase 5.1K — VMX Lifecycle Hardening
// Based on open-source reference audit (hvpp, jonomango/hv, hypervisor-for-beginners)
//

// ---- PARTE A: CR0/CR4 fixed bits ----

UINT64 AppexVmxApplyFixedBits64(UINT64 Value, UINT64 Fixed0, UINT64 Fixed1);
UINT64 AppexVmxAdjustCr0(UINT64 Value);
UINT64 AppexVmxAdjustCr4(UINT64 Value);
VOID   AppexVmxReadFixedBits(PUINT64 Cr0Fixed0, PUINT64 Cr0Fixed1,
                             PUINT64 Cr4Fixed0, PUINT64 Cr4Fixed1);
BOOLEAN AppexVmxValidateCr0Cr4(UINT64 Cr0, UINT64 Cr4,
                                UINT64 FixedCr0Must1, UINT64 FixedCr0Allowed1,
                                UINT64 FixedCr4Must1, UINT64 FixedCr4Allowed1);

// ---- PARTE C: MSR capability audit ----

UINT64 AppexVmxAdjustControls(UINT64 Requested, UINT64 MsrValue);
VOID   AppexVmxCapabilityAudit(PUINT64 VmxBasic,
                                PUINT64 TrueControlsAvailable,
                                PUINT64 EptSupported,
                                PUINT64 InveptSupported,
                                PUINT64 InveptAllContextSupported,
                                PUINT64 MsrBitmapsSupported,
                                PUINT64 SecondaryControlsSupported,
                                PUINT64 UnrestrictedGuestSupported);

// ---- PARTE D: INVEPT audit ----

VOID   AppexVmxInveptAudit(PUINT64 InveptSupported,
                           PUINT64 InveptSingleContextSupported,
                           PUINT64 InveptAllContextSupported);

// ---- PARTE E: MSR bitmap preparation (audit-only) ----

NTSTATUS AppexVmxMsrBitmapAudit(PUINT64 MsrBitmapAllocated,
                                PUINT64 MsrBitmapSize,
                                PUINT64 MsrBitmapPa,
                                PUINT64 MsrBitmapFreed);
VOID     AppexVmxMsrBitmapCleanup(VOID);

// ---- PARTE F: Main lifecycle audit function ----

NTSTATUS Appex51kVmxLifecycleAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT Result);
