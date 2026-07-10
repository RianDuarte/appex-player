#include <ntddk.h>
#include <ntstrsafe.h>
#include <intrin.h>
#include "appexhyper_official_clean.h"

PDEVICE_OBJECT g_AppexHyperDeviceObject = NULL;
UNICODE_STRING g_AppexHyperDeviceName;
UNICODE_STRING g_AppexHyperSymbolicLinkName;
volatile LONG64 g_AppexHyperPingCounter = 0;
volatile LONG g_AppexHyperVmxonOffEnabledOnceUsed = 0;
volatile LONG g_AppexHyperVmxOperationActive = 0;
volatile LONG g_AppexHyperVmcsAllocLoadOnceUsed = 0;
volatile LONG g_AppexHyperVmcsOperationActive = 0;
volatile LONG g_AppexHyperVmcsWriteHltOnceUsed = 0;
volatile LONG g_AppexHyperVmcsWriteOperationActive = 0;

static VOID AppexHyperOfficialCleanUnload(PDRIVER_OBJECT DriverObject);
static NTSTATUS AppexHyperOfficialCleanCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp);
static NTSTATUS AppexHyperOfficialCleanDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp);
static BOOLEAN AppexHyperVmwriteChecked(ULONG field, ULONG64 value, PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT wr);
static BOOLEAN AppexHyperVmreadChecked(ULONG field, PULONG64 valueOut, PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT wr);
static NTSTATUS AppexHyperExecuteVmcsWriteHltStateOnce(
    PVOID systemBuffer, ULONG outputLength, PULONG bytesReturned
);

// Assembly stubs (appexhyper_x64_asm.asm)
extern VOID AppexHyperAsmSgdt(VOID* gdtr);
extern VOID AppexHyperAsmSidt(VOID* idtr);
extern VOID AppexHyperAsmStr(unsigned short* trSelector);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    NTSTATUS status;
    UNREFERENCED_PARAMETER(RegistryPath);

    RtlInitUnicodeString(&g_AppexHyperDeviceName, APPEXHYPER_DEVICE_NAME_W);
    RtlInitUnicodeString(&g_AppexHyperSymbolicLinkName, APPEXHYPER_SYMBOLIC_LINK_W);

    status = IoCreateDevice(
        DriverObject,
        0,
        &g_AppexHyperDeviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &g_AppexHyperDeviceObject
    );
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = IoCreateSymbolicLink(&g_AppexHyperSymbolicLinkName, &g_AppexHyperDeviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(g_AppexHyperDeviceObject);
        g_AppexHyperDeviceObject = NULL;
        return status;
    }

    DriverObject->DriverUnload = AppexHyperOfficialCleanUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexHyperOfficialCleanCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexHyperOfficialCleanCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexHyperOfficialCleanDeviceControl;

    return STATUS_SUCCESS;
}

static VOID AppexHyperOfficialCleanUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);

    IoDeleteSymbolicLink(&g_AppexHyperSymbolicLinkName);
    if (g_AppexHyperDeviceObject != NULL) {
        IoDeleteDevice(g_AppexHyperDeviceObject);
        g_AppexHyperDeviceObject = NULL;
    }
}

static NTSTATUS AppexHyperOfficialCleanCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static VOID AppexHyperCleanupVmxonOff(
    PVOID* vmxonRegion,
    ULONG64* cr4Original,
    PAPPEXHYPER_VMXON_OFF_RESULT vr
) {
    if (vr->VmxonSucceeded && !vr->VmxoffAttempted) {
        __try {
            __vmx_off();
            vr->VmxoffAttempted = 1;
            vr->VmxoffSucceeded = 1;
        } __except(EXCEPTION_EXECUTE_HANDLER) {
            vr->VmxoffAttempted = 1;
            vr->VmxoffSucceeded = 0;
        }
    }
    if (vr->Cr4VmxeSetSucceeded && cr4Original) {
        __writecr4(*cr4Original);
        vr->Cr4Restored = 1;
    }
    if (vmxonRegion && *vmxonRegion) {
        ExFreePoolWithTag(*vmxonRegion, ' VMX');
        *vmxonRegion = NULL;
        vr->VmxonRegionFreed = 1;
    }
}

static NTSTATUS AppexHyperExecuteVmxonOffOnce(
    PVOID systemBuffer, ULONG outputLength, PULONG bytesReturned
) {
    if (outputLength < sizeof(APPEXHYPER_VMXON_OFF_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VMXON_OFF_RESULT));
    PAPPEXHYPER_VMXON_OFF_RESULT vr = (PAPPEXHYPER_VMXON_OFF_RESULT)systemBuffer;
    vr->Size = (ULONG)sizeof(*vr);
    vr->Version = APPEXHYPER_CONTRACT_VERSION;
    vr->Magic = APPEXHYPER_CONTRACT_MAGIC;
    vr->RuntimeAllowed = 0;
    vr->FinalHardBlock = 1;
    vr->RequestedEnabledOnce = 1;
    vr->VmxEnabledFinal = 0;
    vr->VmcsAllocatedFinal = 0;
    vr->VmlaunchAllowed = 0;
    vr->AndroidBootAllowed = 0;
    vr->NtStatus = 0;

    PVOID vmxonRegion = NULL;
    ULONG64 cr4Original = 0;
    ULONG64 vmxonPhysical = 0;

    // Re-validate capability (do not trust user-mode)
    int cpuInfo[4] = {0};
    __cpuidex(cpuInfo, 1, 0);
    vr->CpuidVmxSupported = (cpuInfo[2] >> 5) & 1;
    vr->FeatureControlLocked = 0;
    ULONGLONG vb = 0;
    __try {
        ULONGLONG fc = __readmsr(0x3A);
        vr->FeatureControlLocked = (ULONG)(fc & 1);
        vr->FeatureControlVmxOutsideSmx = (ULONG)((fc >> 2) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    __try {
        vb = __readmsr(0x480);
        vr->VmxBasicReadable = 1;
        vr->VmxRevisionId = (ULONG)(vb & 0x7FFFFFFF);
        vr->VmxRegionSize = (ULONG)((vb >> 32) & 0x1FFF);
        vr->VmxMemoryType = (ULONG)((vb >> 50) & 0xF);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vr->VmxBasicReadable = 0;
    }

    vr->VmxAllowedForNextPhase =
        (vr->CpuidVmxSupported == 1) &&
        (vr->FeatureControlLocked == 1) &&
        (vr->FeatureControlVmxOutsideSmx == 1) &&
        (vr->VmxBasicReadable == 1) ? 1 : 0;

    if (!vr->VmxAllowedForNextPhase) {
        vr->ErrorStage = APPEXHYPER_VMXON_STAGE_CAPABILITY;
        *bytesReturned = sizeof(*vr);
        return STATUS_SUCCESS;
    }

    // Allocate VMXON region
    ULONG regionSize = vr->VmxRegionSize > 0 ? vr->VmxRegionSize : 4096;
    if (regionSize < 4096) regionSize = 4096;
    vmxonRegion = ExAllocatePool2(POOL_FLAG_NON_PAGED, regionSize, ' VMX');
    if (!vmxonRegion) {
        vr->ErrorStage = APPEXHYPER_VMXON_STAGE_ALLOC;
        *bytesReturned = sizeof(*vr);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(vmxonRegion, regionSize);
    vr->VmxonRegionAllocated = 1;

    // Write revision ID
    *(ULONG*)vmxonRegion = vr->VmxRevisionId & 0x7FFFFFFF;
    vr->VmxonRevisionWritten = 1;

    // Get physical address
    PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmxonRegion);
    vmxonPhysical = pa.QuadPart;
    vr->VmxonPhysicalAddress = vmxonPhysical;

    // Set CR4.VMXE
    cr4Original = __readcr4();
    vr->Cr4Before = cr4Original;
    vr->Cr4VmxeSetAttempted = 1;
    __writecr4(cr4Original | (1ULL << 13));
    vr->Cr4AfterSet = __readcr4();
    if (__readcr4() & (1ULL << 13)) {
        vr->Cr4VmxeSetSucceeded = 1;
    }

    // VMXON
    vr->VmxonAttempted = 1;
    UCHAR vmxonStatus = 0;
    __try {
        vmxonStatus = __vmx_on(&vmxonPhysical);
        if (vmxonStatus == 0) {
            vr->VmxonSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vr->VmxonSucceeded = 0;
        vr->NtStatus = (ULONG)STATUS_PRIVILEGED_INSTRUCTION;
        vr->ErrorStage = APPEXHYPER_VMXON_STAGE_VMXON;
    }

    if (vr->VmxonSucceeded) {
        // VMXOFF (void return — succeeds or throws SEH)
        vr->VmxoffAttempted = 1;
        __try {
            __vmx_off();
            vr->VmxoffSucceeded = 1;
        } __except(EXCEPTION_EXECUTE_HANDLER) {
            vr->VmxoffSucceeded = 0;
        }
    }

    // Restore CR4
    __writecr4(cr4Original);
    vr->Cr4Restored = 1;
    vr->Cr4AfterRestore = __readcr4();

    // Free VMXON region
    if (vmxonRegion) {
        ExFreePoolWithTag(vmxonRegion, ' VMX');
        vmxonRegion = NULL;
        vr->VmxonRegionFreed = 1;
    }

    vr->VmxEnabledFinal = 0;
    *bytesReturned = sizeof(*vr);
    return STATUS_SUCCESS;
}

static VOID AppexHyperDecodeControlMsrPair(PAPPEXHYPER_VMX_CONTROL_MSR_PAIR pair) {
    pair->Allowed0 = (ULONG)(pair->Raw & 0xFFFFFFFF);
    pair->Allowed1 = (ULONG)(pair->Raw >> 32);
}

static ULONG AppexHyperAdjustVmxControls(ULONG desired, PAPPEXHYPER_VMX_CONTROL_MSR_PAIR pair) {
    ULONG adjusted = desired;
    adjusted |= pair->Allowed0;
    adjusted &= pair->Allowed1;
    return adjusted;
}

static VOID AppexHyperReadControlMsr(ULONG msr, APPEXHYPER_VMX_CONTROL_MSR_PAIR* pair) {
    pair->Msr = msr;
    __try {
        ULONGLONG raw = __readmsr(msr);
        pair->Raw = raw;
        pair->Readable = 1;
        AppexHyperDecodeControlMsrPair(pair);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        pair->Readable = 0;
        pair->Raw = 0;
        pair->Allowed0 = 0;
        pair->Allowed1 = 0;
    }
}

static BOOLEAN AppexHyperVmwriteChecked(ULONG field, ULONG64 value, PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT wr) {
    BOOLEAN ok = FALSE;
    wr->VmwriteAttempted++;
    __try {
        UCHAR vmxStatus = __vmx_vmwrite(field, value);
        if (vmxStatus == 0) {
            ok = TRUE;
            wr->VmwriteSucceededCount++;
        } else {
            wr->VmwriteFailedCount++;
            if (wr->VmwriteFailedField == 0) {
                wr->VmwriteFailedField = field;
                wr->VmwriteFailedValue = value;
                wr->VmwriteFailedStatus = vmxStatus;
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        wr->VmwriteFailedCount++;
        if (wr->VmwriteFailedField == 0) {
            wr->VmwriteFailedField = field;
            wr->VmwriteFailedValue = value;
            wr->VmwriteFailedStatus = 0xFF;
        }
    }
    return ok;
}

static BOOLEAN AppexHyperVmreadChecked(ULONG field, PULONG64 valueOut, PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT wr) {
    BOOLEAN ok = FALSE;
    ULONG64 val = 0;
    wr->VmreadAttempted++;
    __try {
        UCHAR vmxStatus = __vmx_vmread(field, &val);
        if (vmxStatus == 0) {
            ok = TRUE;
            *valueOut = val;
            wr->VmreadSucceededCount++;
        } else {
            wr->VmreadFailedCount++;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        wr->VmreadFailedCount++;
    }
    return ok;
}

static NTSTATUS AppexHyperExecuteVmcsWriteHltStateOnce(
    PVOID systemBuffer, ULONG outputLength, PULONG bytesReturned
) {
    if (outputLength < sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT));
    PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT wr = (PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT)systemBuffer;
    wr->Size = (ULONG)sizeof(*wr);
    wr->Version = APPEXHYPER_CONTRACT_VERSION;
    wr->Magic = APPEXHYPER_CONTRACT_MAGIC;
    wr->RuntimeAllowed = 0;
    wr->FinalHardBlock = 1;
    wr->VmlaunchAllowed = 0;
    wr->AndroidBootAllowed = 0;
    wr->VmxEnabledFinal = 0;
    wr->VmcsAllocatedFinal = 0;
    wr->VmcsLoadedFinal = 0;
    wr->NtStatus = 0;

    PVOID vmxonRegion = NULL;
    PVOID vmcsRegion = NULL;
    PVOID guestPage = NULL;
    ULONG64 cr4Original = 0;
    ULONG64 vmxonPhysical = 0;
    ULONG64 vmcsPhysical = 0;
    ULONG64 guestPhysical = 0;
    ULONG regionSize = 0;
    UCHAR vmxStatus = 0;

    int cpuInfo[4] = {0};
    __cpuidex(cpuInfo, 1, 0);
    ULONG cpuidVmxSupported = (cpuInfo[2] >> 5) & 1;
    ULONG featureControlLocked = 0;
    ULONG featureControlVmxOutsideSmx = 0;
    __try {
        ULONGLONG fc = __readmsr(0x3A);
        featureControlLocked = (ULONG)(fc & 1);
        featureControlVmxOutsideSmx = (ULONG)((fc >> 2) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    ULONG vmxBasicReadable = 0;
    ULONGLONG vb = 0;
    __try {
        vb = __readmsr(0x480);
        vmxBasicReadable = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    wr->VmxRevisionId = (ULONG)(vb & 0x7FFFFFFF);
    wr->VmxRegionSize = (ULONG)((vb >> 32) & 0x1FFF);
    wr->VmxMemoryType = (ULONG)((vb >> 50) & 0xF);
    wr->VmxAllowedForNextPhase =
        (cpuidVmxSupported == 1) &&
        (featureControlLocked == 1) &&
        (featureControlVmxOutsideSmx == 1) &&
        (vmxBasicReadable == 1) ? 1 : 0;
    if (!wr->VmxAllowedForNextPhase) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_CAPABILITY;
        *bytesReturned = sizeof(*wr);
        return STATUS_SUCCESS;
    }

    ULONG msrCapsValid = 1;
    {
        APPEXHYPER_VMX_CONTROL_MSR_PAIR pin, primary, exitC, entryC;
        AppexHyperReadControlMsr(0x481, &pin);
        AppexHyperReadControlMsr(0x482, &primary);
        AppexHyperReadControlMsr(0x483, &exitC);
        AppexHyperReadControlMsr(0x484, &entryC);
        if (!pin.Readable || !primary.Readable || !exitC.Readable || !entryC.Readable) {
            msrCapsValid = 0;
        }
    }
    wr->MsrCapsValid = msrCapsValid;
    if (!msrCapsValid) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_MSR_CAPS;
        *bytesReturned = sizeof(*wr);
        return STATUS_SUCCESS;
    }

    regionSize = wr->VmxRegionSize > 0 ? wr->VmxRegionSize : 4096;
    if (regionSize < 4096) regionSize = 4096;
    vmxonRegion = ExAllocatePool2(POOL_FLAG_NON_PAGED, regionSize, ' VMX');
    if (!vmxonRegion) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMXON_ALLOC;
        *bytesReturned = sizeof(*wr);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(vmxonRegion, regionSize);
    wr->VmxonRegionAllocated = 1;
    *(ULONG*)vmxonRegion = wr->VmxRevisionId & 0x7FFFFFFF;
    wr->VmxonRevisionWritten = 1;
    {
        PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmxonRegion);
        vmxonPhysical = pa.QuadPart;
        wr->VmxonPhysicalAddress = vmxonPhysical;
    }

    vmcsRegion = ExAllocatePool2(POOL_FLAG_NON_PAGED, regionSize, ' VMX');
    if (!vmcsRegion) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMCS_ALLOC;
        goto cleanup;
    }
    RtlZeroMemory(vmcsRegion, regionSize);
    wr->VmcsRegionAllocated = 1;
    *(ULONG*)vmcsRegion = wr->VmxRevisionId & 0x7FFFFFFF;
    wr->VmcsRevisionWritten = 1;
    {
        PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmcsRegion);
        vmcsPhysical = pa.QuadPart;
        wr->VmcsPhysicalAddress = vmcsPhysical;
    }

    guestPage = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, ' VMX');
    if (!guestPage) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_GUEST_PAGE;
        goto cleanup;
    }
    RtlZeroMemory(guestPage, PAGE_SIZE);
    *(UCHAR*)guestPage = 0xF4;
    wr->GuestPageAllocated = 1;
    {
        PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(guestPage);
        guestPhysical = pa.QuadPart;
        wr->GuestPhysicalAddress = guestPhysical;
        wr->GuestVirtualAddress = (ULONGLONG)guestPage;
    }

    cr4Original = __readcr4();
    wr->Cr4Before = cr4Original;
    wr->Cr4VmxeSetAttempted = 1;
    __writecr4(cr4Original | (1ULL << 13));
    wr->Cr4AfterSet = __readcr4();
    if (__readcr4() & (1ULL << 13)) {
        wr->Cr4VmxeSetSucceeded = 1;
    }

    wr->VmxonAttempted = 1;
    __try {
        vmxStatus = __vmx_on(&vmxonPhysical);
        if (vmxStatus == 0) {
            wr->VmxonSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        wr->VmxonSucceeded = 0;
        wr->NtStatus = (ULONG)STATUS_PRIVILEGED_INSTRUCTION;
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMXON;
        goto cleanup_vmx;
    }
    if (!wr->VmxonSucceeded) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMXON;
        goto cleanup_vmx;
    }

    wr->VmcsClearAttempted = 1;
    __try {
        vmxStatus = __vmx_vmclear(&vmcsPhysical);
        if (vmxStatus == 0) {
            wr->VmcsClearSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        wr->VmcsClearSucceeded = 0;
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMCLEAR;
        goto cleanup_vmx;
    }
    if (!wr->VmcsClearSucceeded) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMCLEAR;
        goto cleanup_vmx;
    }

    wr->VmcsLoadAttempted = 1;
    __try {
        vmxStatus = __vmx_vmptrld(&vmcsPhysical);
        if (vmxStatus == 0) {
            wr->VmcsLoadSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        wr->VmcsLoadSucceeded = 0;
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMPTRLD;
        goto cleanup_vmx;
    }
    if (!wr->VmcsLoadSucceeded) {
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMPTRLD;
        goto cleanup_vmx;
    }

    wr->ControlsWritten = 1;
    wr->HostStateWritten = 1;
    wr->GuestStateWritten = 1;
    wr->GuestHltWritten = 1;

    AppexHyperVmwriteChecked(VMCS_PIN_BASED_CTLS, 0, wr);
    AppexHyperVmwriteChecked(VMCS_PRIMARY_PROCESSOR_BASED_CTLS, 0, wr);
    AppexHyperVmwriteChecked(VMCS_SECONDARY_PROCESSOR_BASED_CTLS, 0, wr);
    AppexHyperVmwriteChecked(VMCS_EXIT_CTLS, (1ULL << 9), wr);
    AppexHyperVmwriteChecked(VMCS_ENTRY_CTLS, 0, wr);
    AppexHyperVmwriteChecked(VMCS_CR0_MASK, 0, wr);
    AppexHyperVmwriteChecked(VMCS_CR4_MASK, 0, wr);
    AppexHyperVmwriteChecked(VMCS_CR0_READ_SHADOW, 0, wr);
    AppexHyperVmwriteChecked(VMCS_CR4_READ_SHADOW, 0, wr);
    AppexHyperVmwriteChecked(VMCS_EXCEPTION_BITMAP, 0xFFFFFFFF, wr);

    ULONG64 hostCr0 = __readcr0();
    ULONG64 hostCr3 = __readcr3();
    ULONG64 hostCr4 = __readcr4();

#pragma pack(push, 1)
    struct {
        unsigned short Limit;
        ULONG64 Base;
    } gdtr;
    struct {
        unsigned short Limit;
        ULONG64 Base;
    } idtr;
#pragma pack(pop)
    AppexHyperAsmSgdt(&gdtr);
    AppexHyperAsmSidt(&idtr);

    unsigned short trSelector = 0;
    AppexHyperAsmStr(&trSelector);

    ULONG64 hostFsBase = 0;
    ULONG64 hostGsBase = 0;
    ULONG64 hostSysenterCs = 0;
    ULONG64 hostSysenterEsp = 0;
    ULONG64 hostSysenterEip = 0;
    __try { hostFsBase = __readmsr(0xC0000100); } __except(EXCEPTION_EXECUTE_HANDLER) {}
    __try { hostGsBase = __readmsr(0xC0000101); } __except(EXCEPTION_EXECUTE_HANDLER) {}
    __try { hostSysenterCs = __readmsr(0x174); } __except(EXCEPTION_EXECUTE_HANDLER) {}
    __try { hostSysenterEsp = __readmsr(0x175); } __except(EXCEPTION_EXECUTE_HANDLER) {}
    __try { hostSysenterEip = __readmsr(0x176); } __except(EXCEPTION_EXECUTE_HANDLER) {}

    ULONG64 hostRip = (ULONG64)(ULONG_PTR)AppexHyperExecuteVmcsWriteHltStateOnce;
    ULONG64 hostRsp = (ULONG64)(ULONG_PTR)&wr;

    AppexHyperVmwriteChecked(VMCS_HOST_CR0, hostCr0, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_CR3, hostCr3, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_CR4, hostCr4, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_CS_SELECTOR, 0x10, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_SS_SELECTOR, 0x08, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_DS_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_ES_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_FS_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_GS_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_TR_SELECTOR, (ULONG64)trSelector, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_GDTR_BASE, gdtr.Base, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_IDTR_BASE, idtr.Base, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_TR_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_FS_BASE, hostFsBase, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_GS_BASE, hostGsBase, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_SYSENTER_CS, hostSysenterCs, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_SYSENTER_ESP, hostSysenterEsp, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_SYSENTER_EIP, hostSysenterEip, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_RSP, hostRsp, wr);
    AppexHyperVmwriteChecked(VMCS_HOST_RIP, hostRip, wr);

    AppexHyperVmwriteChecked(VMCS_GUEST_CR0, hostCr0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_CR3, hostCr3, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_CR4, hostCr4, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_CS_SELECTOR, 0x10, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SS_SELECTOR, 0x08, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_DS_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_ES_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_FS_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_GS_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_LDTR_SELECTOR, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_TR_SELECTOR, (ULONG64)trSelector, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_CS_LIMIT, 0xFFFFFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SS_LIMIT, 0xFFFFFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_DS_LIMIT, 0xFFFFFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_ES_LIMIT, 0xFFFFFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_FS_LIMIT, 0xFFFFFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_GS_LIMIT, 0xFFFFFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_LDTR_LIMIT, 0xFFFF, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_TR_LIMIT, 0x20, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_CS_AR_BYTES, 0xC09B, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SS_AR_BYTES, 0xC093, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_DS_AR_BYTES, 0xC093, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_ES_AR_BYTES, 0xC093, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_FS_AR_BYTES, 0xC093, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_GS_AR_BYTES, 0xC093, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_LDTR_AR_BYTES, 0x10000, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_TR_AR_BYTES, 0x8B, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_CS_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SS_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_DS_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_ES_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_FS_BASE, hostFsBase, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_GS_BASE, hostGsBase, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_LDTR_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_TR_BASE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_GDTR_BASE, gdtr.Base, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_IDTR_BASE, idtr.Base, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_RFLAGS, 0x2, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_DR7, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_PENDING_DBG_EXCEPTIONS, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_ACTIVITY_STATE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_INTERRUPTIBILITY_STATE, 0, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SYSENTER_CS, hostSysenterCs, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SYSENTER_ESP, hostSysenterEsp, wr);
    AppexHyperVmwriteChecked(VMCS_GUEST_SYSENTER_EIP, hostSysenterEip, wr);
    wr->GuestRip = guestPhysical;
    AppexHyperVmwriteChecked(VMCS_GUEST_RIP, guestPhysical, wr);
    wr->GuestRsp = (ULONG64)(ULONG_PTR)&wr;
    AppexHyperVmwriteChecked(VMCS_GUEST_RSP, wr->GuestRsp, wr);
    // LINK_POINTER = no link (VM-exit to same VMCS, single VMCS operation)
    AppexHyperVmwriteChecked(VMCS_LINK_POINTER, 0xFFFFFFFFFFFFFFFF, wr);
    // GUEST_PHYSICAL_ADDRESS (0x2400) is VM-exit information (read-only), not written

    wr->HostRsp = hostRsp;
    wr->HostRip = hostRip;

    {
        ULONG64 readback = 0;
        AppexHyperVmreadChecked(VMCS_PIN_BASED_CTLS, &readback, wr);
        AppexHyperVmreadChecked(VMCS_HOST_CR0, &readback, wr);
        AppexHyperVmreadChecked(VMCS_GUEST_RIP, &readback, wr);
    }

    wr->VmxoffAttempted = 1;
    __try {
        __vmx_off();
        wr->VmxoffSucceeded = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        wr->VmxoffSucceeded = 0;
        wr->ErrorStage = APPEXHYPER_VMCS_WRITE_STAGE_VMXOFF;
    }

cleanup_vmx:
    if (wr->VmxonSucceeded && !wr->VmxoffAttempted) {
        wr->VmxoffAttempted = 1;
        __try {
            __vmx_off();
            wr->VmxoffSucceeded = 1;
        } __except(EXCEPTION_EXECUTE_HANDLER) {
            wr->VmxoffSucceeded = 0;
        }
    }
    if (wr->Cr4VmxeSetSucceeded) {
        __writecr4(cr4Original);
        wr->Cr4Restored = 1;
        wr->Cr4AfterRestore = __readcr4();
    }

cleanup:
    if (guestPage) {
        ExFreePoolWithTag(guestPage, ' VMX');
        guestPage = NULL;
        wr->GuestPageFreed = 1;
    }
    if (vmcsRegion) {
        ExFreePoolWithTag(vmcsRegion, ' VMX');
        vmcsRegion = NULL;
        wr->VmcsRegionFreed = 1;
    }
    if (vmxonRegion) {
        ExFreePoolWithTag(vmxonRegion, ' VMX');
        vmxonRegion = NULL;
        wr->VmxonRegionFreed = 1;
    }

    wr->VmxEnabledFinal = 0;
    wr->VmcsAllocatedFinal = 0;
    wr->VmcsLoadedFinal = 0;
    *bytesReturned = sizeof(*wr);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexHyperExecuteVmcsAllocLoadOnce(
    PVOID systemBuffer, ULONG outputLength, PULONG bytesReturned
) {
    if (outputLength < sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT));
    PAPPEXHYPER_VMCS_ALLOC_LOAD_RESULT vr = (PAPPEXHYPER_VMCS_ALLOC_LOAD_RESULT)systemBuffer;
    vr->Size = (ULONG)sizeof(*vr);
    vr->Version = APPEXHYPER_CONTRACT_VERSION;
    vr->Magic = APPEXHYPER_CONTRACT_MAGIC;
    vr->RuntimeAllowed = 0;
    vr->FinalHardBlock = 1;
    vr->VmlaunchAllowed = 0;
    vr->AndroidBootAllowed = 0;
    vr->VmxEnabledFinal = 0;
    vr->VmcsAllocatedFinal = 0;
    vr->VmcsLoadedFinal = 0;
    vr->NtStatus = 0;

    PVOID vmxonRegion = NULL;
    PVOID vmcsRegion = NULL;
    ULONG64 cr4Original = 0;
    ULONG64 vmxonPhysical = 0;
    ULONG64 vmcsPhysical = 0;
    ULONG regionSize = 0;
    UCHAR vmxStatus = 0;

    int cpuInfo[4] = {0};
    __cpuidex(cpuInfo, 1, 0);
    ULONG cpuidVmxSupported = (cpuInfo[2] >> 5) & 1;
    ULONG featureControlLocked = 0;
    ULONG featureControlVmxOutsideSmx = 0;
    __try {
        ULONGLONG fc = __readmsr(0x3A);
        featureControlLocked = (ULONG)(fc & 1);
        featureControlVmxOutsideSmx = (ULONG)((fc >> 2) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    ULONG vmxBasicReadable = 0;
    ULONGLONG vb = 0;
    __try {
        vb = __readmsr(0x480);
        vmxBasicReadable = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    vr->VmxRevisionId = (ULONG)(vb & 0x7FFFFFFF);
    vr->VmxRegionSize = (ULONG)((vb >> 32) & 0x1FFF);
    vr->VmxMemoryType = (ULONG)((vb >> 50) & 0xF);
    vr->VmxAllowedForNextPhase =
        (cpuidVmxSupported == 1) &&
        (featureControlLocked == 1) &&
        (featureControlVmxOutsideSmx == 1) &&
        (vmxBasicReadable == 1) ? 1 : 0;
    if (!vr->VmxAllowedForNextPhase) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_CAPABILITY;
        *bytesReturned = sizeof(*vr);
        return STATUS_SUCCESS;
    }

    ULONG msrCapsValid = 1;
    {
        APPEXHYPER_VMX_CONTROL_MSR_PAIR pin, primary, exitC, entryC;
        AppexHyperReadControlMsr(0x481, &pin);
        AppexHyperReadControlMsr(0x482, &primary);
        AppexHyperReadControlMsr(0x483, &exitC);
        AppexHyperReadControlMsr(0x484, &entryC);
        if (!pin.Readable || !primary.Readable || !exitC.Readable || !entryC.Readable) {
            msrCapsValid = 0;
        }
    }
    vr->MsrCapsValid = msrCapsValid;
    if (!msrCapsValid) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_MSR_CAPS;
        *bytesReturned = sizeof(*vr);
        return STATUS_SUCCESS;
    }

    regionSize = vr->VmxRegionSize > 0 ? vr->VmxRegionSize : 4096;
    if (regionSize < 4096) regionSize = 4096;
    vmxonRegion = ExAllocatePool2(POOL_FLAG_NON_PAGED, regionSize, ' VMX');
    if (!vmxonRegion) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMXON_ALLOC;
        *bytesReturned = sizeof(*vr);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(vmxonRegion, regionSize);
    vr->VmxonRegionAllocated = 1;
    *(ULONG*)vmxonRegion = vr->VmxRevisionId & 0x7FFFFFFF;
    vr->VmxonRevisionWritten = 1;
    {
        PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmxonRegion);
        vmxonPhysical = pa.QuadPart;
        vr->VmxonPhysicalAddress = vmxonPhysical;
    }

    vmcsRegion = ExAllocatePool2(POOL_FLAG_NON_PAGED, regionSize, ' VMX');
    if (!vmcsRegion) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMCS_ALLOC;
        goto cleanup;
    }
    RtlZeroMemory(vmcsRegion, regionSize);
    vr->VmcsRegionAllocated = 1;
    *(ULONG*)vmcsRegion = vr->VmxRevisionId & 0x7FFFFFFF;
    vr->VmcsRevisionWritten = 1;
    {
        PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmcsRegion);
        vmcsPhysical = pa.QuadPart;
        vr->VmcsPhysicalAddress = vmcsPhysical;
    }

    cr4Original = __readcr4();
    vr->Cr4Before = cr4Original;
    vr->Cr4VmxeSetAttempted = 1;
    __writecr4(cr4Original | (1ULL << 13));
    vr->Cr4AfterSet = __readcr4();
    if (__readcr4() & (1ULL << 13)) {
        vr->Cr4VmxeSetSucceeded = 1;
    }

    vr->VmxonAttempted = 1;
    __try {
        vmxStatus = __vmx_on(&vmxonPhysical);
        if (vmxStatus == 0) {
            vr->VmxonSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vr->VmxonSucceeded = 0;
        vr->NtStatus = (ULONG)STATUS_PRIVILEGED_INSTRUCTION;
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMXON;
        goto cleanup_vmx;
    }
    if (!vr->VmxonSucceeded) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMXON;
        goto cleanup_vmx;
    }

    vr->VmcsClearAttempted = 1;
    __try {
        vmxStatus = __vmx_vmclear(&vmcsPhysical);
        if (vmxStatus == 0) {
            vr->VmcsClearSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vr->VmcsClearSucceeded = 0;
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMCLEAR;
        goto cleanup_vmx;
    }
    if (!vr->VmcsClearSucceeded) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMCLEAR;
        goto cleanup_vmx;
    }

    vr->VmcsLoadAttempted = 1;
    __try {
        vmxStatus = __vmx_vmptrld(&vmcsPhysical);
        if (vmxStatus == 0) {
            vr->VmcsLoadSucceeded = 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vr->VmcsLoadSucceeded = 0;
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMPTRLD;
        goto cleanup_vmx;
    }
    if (!vr->VmcsLoadSucceeded) {
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMPTRLD;
        goto cleanup_vmx;
    }

    vr->VmxoffAttempted = 1;
    __try {
        __vmx_off();
        vr->VmxoffSucceeded = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vr->VmxoffSucceeded = 0;
        vr->ErrorStage = APPEXHYPER_VMCS_STAGE_VMXOFF;
    }

cleanup_vmx:
    if (vr->VmxonSucceeded && !vr->VmxoffAttempted) {
        vr->VmxoffAttempted = 1;
        __try {
            __vmx_off();
            vr->VmxoffSucceeded = 1;
        } __except(EXCEPTION_EXECUTE_HANDLER) {
            vr->VmxoffSucceeded = 0;
        }
    }
    if (vr->Cr4VmxeSetSucceeded) {
        __writecr4(cr4Original);
        vr->Cr4Restored = 1;
        vr->Cr4AfterRestore = __readcr4();
    }

cleanup:
    if (vmcsRegion) {
        ExFreePoolWithTag(vmcsRegion, ' VMX');
        vmcsRegion = NULL;
        vr->VmcsRegionFreed = 1;
    }
    if (vmxonRegion) {
        ExFreePoolWithTag(vmxonRegion, ' VMX');
        vmxonRegion = NULL;
        vr->VmxonRegionFreed = 1;
    }

    vr->VmxEnabledFinal = 0;
    vr->VmcsAllocatedFinal = 0;
    vr->VmcsLoadedFinal = 0;
    *bytesReturned = sizeof(*vr);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexHyperHandleGetVmxMsrCaps(
    PVOID systemBuffer, ULONG outputLength, PULONG bytesReturned
) {
    if (outputLength < sizeof(APPEXHYPER_VMX_MSR_CAPS_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VMX_MSR_CAPS_RESULT));
    PAPPEXHYPER_VMX_MSR_CAPS_RESULT mc = (PAPPEXHYPER_VMX_MSR_CAPS_RESULT)systemBuffer;
    mc->Size = (ULONG)sizeof(*mc);
    mc->Version = APPEXHYPER_CONTRACT_VERSION;
    mc->Magic = APPEXHYPER_CONTRACT_MAGIC;
    mc->RuntimeAllowed = 0;
    mc->FinalHardBlock = 1;
    mc->VmxEnabled = 0;
    mc->VmcsAllocated = 0;
    mc->VmlaunchAllowed = 0;
    mc->AndroidBootAllowed = 0;
    mc->NtStatus = 0;

    // Re-validate capability
    int cpuInfo[4] = {0};
    __cpuidex(cpuInfo, 1, 0);
    ULONG cpuidVmxSupported = (cpuInfo[2] >> 5) & 1;
    ULONG featureControlLocked = 0;
    ULONG featureControlVmxOutsideSmx = 0;
    __try {
        ULONGLONG fc = __readmsr(0x3A);
        featureControlLocked = (ULONG)(fc & 1);
        featureControlVmxOutsideSmx = (ULONG)((fc >> 2) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}

    ULONG vmxBasicReadable = 0;
    ULONG vmxTrueControlsSupported = 0;
    __try {
        ULONGLONG vb = __readmsr(0x480);
        vmxBasicReadable = 1;
        vmxTrueControlsSupported = (ULONG)((vb >> 55) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}

    mc->VmxAllowedForNextPhase =
        (cpuidVmxSupported == 1) &&
        (featureControlLocked == 1) &&
        (featureControlVmxOutsideSmx == 1) &&
        (vmxBasicReadable == 1) ? 1 : 0;

    if (!mc->VmxAllowedForNextPhase) {
        mc->ErrorStage = APPEXHYPER_MSR_CAPS_STAGE_CAPABILITY;
        *bytesReturned = sizeof(*mc);
        return STATUS_SUCCESS;
    }

    mc->VmxBasicTrueControlsSupported = vmxTrueControlsSupported;

    // Read legacy controls (always readable if VMX_BASIC is readable)
    AppexHyperReadControlMsr(0x481, &mc->PinBased);
    AppexHyperReadControlMsr(0x482, &mc->PrimaryProcessorBased);
    AppexHyperReadControlMsr(0x483, &mc->ExitControls);
    AppexHyperReadControlMsr(0x484, &mc->EntryControls);

    // Read true controls if supported
    if (vmxTrueControlsSupported) {
        AppexHyperReadControlMsr(0x48D, &mc->TruePinBased);
        AppexHyperReadControlMsr(0x48E, &mc->TruePrimaryProcessorBased);
        AppexHyperReadControlMsr(0x48F, &mc->TrueExitControls);
        AppexHyperReadControlMsr(0x490, &mc->TrueEntryControls);
    }

    // Use true controls as basis if supported
    PAPPEXHYPER_VMX_CONTROL_MSR_PAIR pinRef;
    PAPPEXHYPER_VMX_CONTROL_MSR_PAIR primaryRef;
    PAPPEXHYPER_VMX_CONTROL_MSR_PAIR exitRef;
    PAPPEXHYPER_VMX_CONTROL_MSR_PAIR entryRef;

    if (vmxTrueControlsSupported && mc->TruePinBased.Readable) {
        pinRef = &mc->TruePinBased;
        primaryRef = &mc->TruePrimaryProcessorBased;
        exitRef = &mc->TrueExitControls;
        entryRef = &mc->TrueEntryControls;
    } else {
        pinRef = &mc->PinBased;
        primaryRef = &mc->PrimaryProcessorBased;
        exitRef = &mc->ExitControls;
        entryRef = &mc->EntryControls;
    }

    // Read secondary controls if allowed by primary processor controls
    if ((primaryRef->Allowed1 & (1 << 31)) != 0) {
        AppexHyperReadControlMsr(0x48B, &mc->SecondaryProcessorBased);
        mc->SecondaryControlsAvailable = mc->SecondaryProcessorBased.Readable;
    }

    // Read EPT/VPID cap if secondary controls available
    if (mc->SecondaryControlsAvailable) {
        __try {
            mc->EptVpidCapRaw = __readmsr(0x48C);
            mc->EptVpidCapReadable = 1;
        } __except(EXCEPTION_EXECUTE_HANDLER) {
            mc->EptVpidCapReadable = 0;
            mc->EptVpidCapRaw = 0;
        }
    }

    // Read CR fixed MSRs
    __try {
        mc->Cr0Fixed0Raw = __readmsr(0x486);
        mc->Cr0Fixed0Readable = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        mc->Cr0Fixed0Readable = 0;
    }
    __try {
        mc->Cr0Fixed1Raw = __readmsr(0x487);
        mc->Cr0Fixed1Readable = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        mc->Cr0Fixed1Readable = 0;
    }
    __try {
        mc->Cr4Fixed0Raw = __readmsr(0x488);
        mc->Cr4Fixed0Readable = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        mc->Cr4Fixed0Readable = 0;
    }
    __try {
        mc->Cr4Fixed1Raw = __readmsr(0x489);
        mc->Cr4Fixed1Readable = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        mc->Cr4Fixed1Readable = 0;
    }

    // Plan minimal controls
    ULONG desiredPin = 0;
    ULONG desiredPrimary = 0;
    ULONG desiredExit = 0;
    ULONG desiredEntry = 0;
    ULONG desiredSecondary = 0;

    // Exit: set host address-space size on x64
#if defined(_M_AMD64) || defined(_WIN64)
    desiredExit = (1 << 9); // VM_EXIT_HOST_ADDR_SPACE_SIZE
#endif

    mc->PlannedPinBasedControls = AppexHyperAdjustVmxControls(desiredPin, pinRef);
    mc->PlannedPrimaryProcessorControls = AppexHyperAdjustVmxControls(desiredPrimary, primaryRef);

    if (mc->SecondaryControlsAvailable && mc->SecondaryProcessorBased.Readable) {
        mc->PlannedSecondaryProcessorControls = AppexHyperAdjustVmxControls(desiredSecondary, &mc->SecondaryProcessorBased);
        // If secondary controls are planned, activate them in primary
        if (mc->PlannedSecondaryProcessorControls != 0) {
            mc->PlannedPrimaryProcessorControls |= (1 << 31); // activate secondary controls
            mc->PlannedPrimaryProcessorControls = AppexHyperAdjustVmxControls(mc->PlannedPrimaryProcessorControls, primaryRef);
        }
    }

    mc->PlannedExitControls = AppexHyperAdjustVmxControls(desiredExit, exitRef);
    mc->PlannedEntryControls = AppexHyperAdjustVmxControls(desiredEntry, entryRef);

    // Validate all planned controls
    mc->PlannedControlsValid = 1;
    {
        ULONG adj;
        adj = mc->PlannedPinBasedControls;
        if ((adj & pinRef->Allowed0) != pinRef->Allowed0 ||
            (adj & ~pinRef->Allowed1) != 0) {
            mc->PlannedControlsValid = 0;
        }
        adj = mc->PlannedPrimaryProcessorControls;
        if ((adj & primaryRef->Allowed0) != primaryRef->Allowed0 ||
            (adj & ~primaryRef->Allowed1) != 0) {
            mc->PlannedControlsValid = 0;
        }
        adj = mc->PlannedExitControls;
        if ((adj & exitRef->Allowed0) != exitRef->Allowed0 ||
            (adj & ~exitRef->Allowed1) != 0) {
            mc->PlannedControlsValid = 0;
        }
        adj = mc->PlannedEntryControls;
        if ((adj & entryRef->Allowed0) != entryRef->Allowed0 ||
            (adj & ~entryRef->Allowed1) != 0) {
            mc->PlannedControlsValid = 0;
        }
        if (mc->SecondaryControlsAvailable && mc->SecondaryProcessorBased.Readable) {
            adj = mc->PlannedSecondaryProcessorControls;
            PAPPEXHYPER_VMX_CONTROL_MSR_PAIR secRef = &mc->SecondaryProcessorBased;
            if ((adj & secRef->Allowed0) != secRef->Allowed0 ||
                (adj & ~secRef->Allowed1) != 0) {
                mc->PlannedControlsValid = 0;
            }
        }
    }

    mc->ErrorStage = APPEXHYPER_MSR_CAPS_STAGE_NONE;
    *bytesReturned = sizeof(*mc);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexHyperOfficialCleanHandleGetVmxCapability(
    PVOID systemBuffer, ULONG outputLength, PULONG bytesReturned
) {
    if (outputLength < sizeof(APPEXHYPER_VMX_CAPABILITY_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VMX_CAPABILITY_RESULT));
    PAPPEXHYPER_VMX_CAPABILITY_RESULT vc = (PAPPEXHYPER_VMX_CAPABILITY_RESULT)systemBuffer;
    vc->Size = (ULONG)sizeof(*vc);
    vc->Version = APPEXHYPER_CONTRACT_VERSION;
    vc->Magic = APPEXHYPER_CONTRACT_MAGIC;
    vc->RuntimeAllowed = 0;
    vc->FinalHardBlock = 1;
    vc->VmxEnabled = 0;
    vc->VmcsAllocated = 0;
    vc->VmlaunchAllowed = 0;
    vc->AndroidBootAllowed = 0;

    // CPUID leaf 1 — read-only
    int cpuInfo[4] = {0};
    __cpuidex(cpuInfo, 1, 0);
    vc->CpuidVmxSupported = (cpuInfo[2] >> 5) & 1;
    vc->CpuidHypervisorPresent = (cpuInfo[2] >> 31) & 1;

    // IA32_FEATURE_CONTROL MSR 0x3A — read-only with SEH
    __try {
        ULONGLONG fc = __readmsr(0x3A);
        vc->FeatureControlMsrReadable = 1;
        vc->FeatureControlLocked = (ULONG)(fc & 1);
        vc->FeatureControlVmxInsideSmx = (ULONG)((fc >> 1) & 1);
        vc->FeatureControlVmxOutsideSmx = (ULONG)((fc >> 2) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vc->FeatureControlMsrReadable = 0;
        vc->FeatureControlLocked = 0;
        vc->FeatureControlVmxInsideSmx = 0;
        vc->FeatureControlVmxOutsideSmx = 0;
    }

    // IA32_VMX_BASIC MSR 0x480 — read-only with SEH
    __try {
        ULONGLONG vb = __readmsr(0x480);
        vc->VmxBasicMsrReadable = 1;
        vc->VmxBasicRaw = vb;
        vc->VmxRevisionId = (ULONG)(vb & 0x7FFFFFFF);
        vc->VmxRegionSize = (ULONG)((vb >> 32) & 0x1FFF);
        vc->VmxMemoryType = (ULONG)((vb >> 50) & 0xF);
        vc->VmxTrueControlsSupported = (ULONG)((vb >> 55) & 1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        vc->VmxBasicMsrReadable = 0;
        vc->VmxBasicRaw = 0;
        vc->VmxRevisionId = 0;
        vc->VmxRegionSize = 0;
        vc->VmxMemoryType = 0;
        vc->VmxTrueControlsSupported = 0;
    }

    // VmxAllowedForNextPhase = 1 only if all conditions met
    vc->VmxAllowedForNextPhase =
        (vc->CpuidVmxSupported == 1) &&
        (vc->FeatureControlMsrReadable == 1) &&
        (vc->FeatureControlLocked == 1) &&
        (vc->FeatureControlVmxOutsideSmx == 1) &&
        (vc->VmxBasicMsrReadable == 1) ? 1 : 0;

    *bytesReturned = sizeof(*vc);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexHyperOfficialCleanDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);

    PIO_STACK_LOCATION irpSp = IoGetCurrentIrpStackLocation(Irp);
    ULONG ioctlCode = irpSp->Parameters.DeviceIoControl.IoControlCode;
    ULONG outputLength = irpSp->Parameters.DeviceIoControl.OutputBufferLength;
    PVOID systemBuffer = Irp->AssociatedIrp.SystemBuffer;
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    ULONG bytesReturned = 0;

    if (systemBuffer == NULL && outputLength > 0) {
        Irp->IoStatus.Status = STATUS_INVALID_USER_BUFFER;
        Irp->IoStatus.Information = 0;
        IoCompleteRequest(Irp, IO_NO_INCREMENT);
        return STATUS_INVALID_USER_BUFFER;
    }

    switch (ioctlCode) {
        case IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY:
            if (outputLength < sizeof(APPEXHYPER_BUILD_IDENTITY)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_BUILD_IDENTITY));
            {
                PAPPEXHYPER_BUILD_IDENTITY bi = (PAPPEXHYPER_BUILD_IDENTITY)systemBuffer;
                bi->Size = (ULONG)sizeof(*bi);
                bi->Version = APPEXHYPER_CONTRACT_VERSION;
                bi->Magic = APPEXHYPER_CONTRACT_MAGIC;
                bi->RuntimeAllowed = 0;
                bi->FinalHardBlock = 1;
                RtlStringCbCopyA(bi->DriverName, sizeof(bi->DriverName), APPEXHYPER_DRIVER_NAME_A);
                RtlStringCbCopyA(bi->PhaseName, sizeof(bi->PhaseName), APPEXHYPER_PHASE_NAME_A);
                RtlStringCbCopyA(bi->BuildId, sizeof(bi->BuildId), __DATE__);
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), " ");
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), __TIME__);
                bytesReturned = sizeof(*bi);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_PING:
            if (outputLength < sizeof(APPEXHYPER_PING_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_PING_RESULT));
            {
                PAPPEXHYPER_PING_RESULT pr = (PAPPEXHYPER_PING_RESULT)systemBuffer;
                pr->Size = (ULONG)sizeof(*pr);
                pr->Version = APPEXHYPER_CONTRACT_VERSION;
                pr->Magic = APPEXHYPER_CONTRACT_MAGIC;
                pr->PingOk = 1;
                pr->RuntimeAllowed = 0;
                pr->FinalHardBlock = 1;
                pr->Counter = (ULONGLONG)InterlockedIncrement64(&g_AppexHyperPingCounter);
                bytesReturned = sizeof(*pr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_VERSION:
            if (outputLength < sizeof(APPEXHYPER_VERSION_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VERSION_RESULT));
            {
                PAPPEXHYPER_VERSION_RESULT vr = (PAPPEXHYPER_VERSION_RESULT)systemBuffer;
                vr->Size = (ULONG)sizeof(*vr);
                vr->Version = APPEXHYPER_CONTRACT_VERSION;
                vr->Magic = APPEXHYPER_CONTRACT_MAGIC;
                vr->Major = 1;
                vr->Minor = 0;
                vr->Patch = 0;
                vr->RuntimeAllowed = 0;
                vr->FinalHardBlock = 1;
                bytesReturned = sizeof(*vr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_STATUS:
            if (outputLength < sizeof(APPEXHYPER_STATUS_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_STATUS_RESULT));
            {
                PAPPEXHYPER_STATUS_RESULT sr = (PAPPEXHYPER_STATUS_RESULT)systemBuffer;
                sr->Size = (ULONG)sizeof(*sr);
                sr->Version = APPEXHYPER_CONTRACT_VERSION;
                sr->Magic = APPEXHYPER_CONTRACT_MAGIC;
                sr->DriverLoaded = 1;
                sr->DeviceReady = 1;
                sr->RuntimeAllowed = 0;
                sr->FinalHardBlock = 1;
                sr->VmxAvailableReported = 0;
                sr->VmxEnabled = 0;
                sr->VmcsAllocated = 0;
                sr->HyperPlatformLinked = 0;
                bytesReturned = sizeof(*sr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_SAFETY_FLAGS:
            if (outputLength < sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT));
            {
                PAPPEXHYPER_SAFETY_FLAGS_RESULT sf = (PAPPEXHYPER_SAFETY_FLAGS_RESULT)systemBuffer;
                sf->Size = (ULONG)sizeof(*sf);
                sf->Version = APPEXHYPER_CONTRACT_VERSION;
                sf->Magic = APPEXHYPER_CONTRACT_MAGIC;
                sf->RuntimeAllowed = 0;
                sf->FinalHardBlock = 1;
                sf->LegacyDriverCompiled = 0;
                sf->LegacyDriverLoaded = 0;
                sf->HyperPlatformLinked = 0;
                sf->VmxCodePresent = 0;
                sf->VmcsCodePresent = 0;
                sf->AndroidBootAllowed = 0;
                sf->Reserved = 0;
                bytesReturned = sizeof(*sf);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_BUILD_INFO:
            if (outputLength < sizeof(APPEXHYPER_BUILD_INFO_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_BUILD_INFO_RESULT));
            {
                PAPPEXHYPER_BUILD_INFO_RESULT bi2 = (PAPPEXHYPER_BUILD_INFO_RESULT)systemBuffer;
                bi2->Size = (ULONG)sizeof(*bi2);
                bi2->Version = APPEXHYPER_CONTRACT_VERSION;
                bi2->Magic = APPEXHYPER_CONTRACT_MAGIC;
                bi2->RuntimeAllowed = 0;
                bi2->FinalHardBlock = 1;
                RtlStringCbCopyA(bi2->DriverName, sizeof(bi2->DriverName), APPEXHYPER_DRIVER_NAME_A);
                RtlStringCbCopyA(bi2->PhaseName, sizeof(bi2->PhaseName), APPEXHYPER_PHASE_NAME_A);
                RtlStringCbCopyA(bi2->BuildId, sizeof(bi2->BuildId), __DATE__);
                RtlStringCbCatA(bi2->BuildId, sizeof(bi2->BuildId), " ");
                RtlStringCbCatA(bi2->BuildId, sizeof(bi2->BuildId), __TIME__);
                RtlStringCbCopyA(bi2->SourceMode, sizeof(bi2->SourceMode), "OFFICIAL_CLEAN_CORE");
                RtlStringCbCopyA(bi2->SafetyMode, sizeof(bi2->SafetyMode), "NO_VMX_NO_RUNTIME_FINAL_HARDBLOCK");
                bytesReturned = sizeof(*bi2);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_ABI_SUMMARY:
            if (outputLength < sizeof(APPEXHYPER_ABI_SUMMARY)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_ABI_SUMMARY));
            {
                PAPPEXHYPER_ABI_SUMMARY abi = (PAPPEXHYPER_ABI_SUMMARY)systemBuffer;
                abi->Size = (ULONG)sizeof(*abi);
                abi->Version = APPEXHYPER_CONTRACT_VERSION;
                abi->Magic = APPEXHYPER_CONTRACT_MAGIC;
                abi->AbiVersion = APPEXHYPER_CONTRACT_ABI_VERSION;
                abi->BuildIdentitySize = (ULONG)sizeof(APPEXHYPER_BUILD_IDENTITY);
                abi->PingResultSize = (ULONG)sizeof(APPEXHYPER_PING_RESULT);
                abi->VersionResultSize = (ULONG)sizeof(APPEXHYPER_VERSION_RESULT);
                abi->StatusResultSize = (ULONG)sizeof(APPEXHYPER_STATUS_RESULT);
                abi->SafetyFlagsResultSize = (ULONG)sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT);
                abi->BuildInfoResultSize = (ULONG)sizeof(APPEXHYPER_BUILD_INFO_RESULT);
                abi->VmxCapabilityResultSize = (ULONG)sizeof(APPEXHYPER_VMX_CAPABILITY_RESULT);
                abi->VmxonOffResultSize = (ULONG)sizeof(APPEXHYPER_VMXON_OFF_RESULT);
                abi->VmxMsrCapsResultSize = (ULONG)sizeof(APPEXHYPER_VMX_MSR_CAPS_RESULT);
                abi->VmcsAllocLoadResultSize = (ULONG)sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT);
                abi->VmcsWriteHltStateResultSize = (ULONG)sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT);
                abi->RuntimeAllowed = 0;
                abi->FinalHardBlock = 1;
                bytesReturned = sizeof(*abi);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_VMX_CAPABILITY:
            status = AppexHyperOfficialCleanHandleGetVmxCapability(
                systemBuffer, outputLength, &bytesReturned);
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_VMX_MSR_CAPS:
            status = AppexHyperHandleGetVmxMsrCaps(
                systemBuffer, outputLength, &bytesReturned);
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_VMXON_OFF_BLOCKED_CHECK:
            if (outputLength < sizeof(APPEXHYPER_VMXON_OFF_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_VMXON_OFF_RESULT));
            {
                PAPPEXHYPER_VMXON_OFF_RESULT vr = (PAPPEXHYPER_VMXON_OFF_RESULT)systemBuffer;
                vr->Size = (ULONG)sizeof(*vr);
                vr->Version = APPEXHYPER_CONTRACT_VERSION;
                vr->Magic = APPEXHYPER_CONTRACT_MAGIC;
                vr->RuntimeAllowed = 0;
                vr->FinalHardBlock = 1;
                vr->BlockedByDefault = 1;
                vr->VmxonAttempted = 0;
                vr->VmxonSucceeded = 0;
                vr->VmxoffAttempted = 0;
                vr->VmxoffSucceeded = 0;
                vr->VmxEnabledFinal = 0;
                vr->VmcsAllocatedFinal = 0;
                vr->VmlaunchAllowed = 0;
                vr->AndroidBootAllowed = 0;
                vr->ErrorStage = APPEXHYPER_VMXON_STAGE_BLOCKED;
                bytesReturned = sizeof(*vr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_VMXON_OFF_ENABLED_ONCE:
            // Guard: only execute once ever
            if (InterlockedCompareExchange(&g_AppexHyperVmxonOffEnabledOnceUsed, 1, 0) != 0) {
                status = STATUS_ACCESS_DENIED;
                bytesReturned = 0;
                break;
            }
            // Guard: only one operation at a time
            if (InterlockedCompareExchange(&g_AppexHyperVmxOperationActive, 1, 0) != 0) {
                status = STATUS_DEVICE_BUSY;
                bytesReturned = 0;
                break;
            }
            status = AppexHyperExecuteVmxonOffOnce(
                systemBuffer, outputLength, &bytesReturned);
            InterlockedExchange(&g_AppexHyperVmxOperationActive, 0);
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_VMCS_ALLOC_LOAD_ONCE:
            // Guard: only execute once per driver load
            if (InterlockedCompareExchange(&g_AppexHyperVmcsAllocLoadOnceUsed, 1, 0) != 0) {
                status = STATUS_ACCESS_DENIED;
                bytesReturned = 0;
                break;
            }
            // Guard: only one operation at a time
            if (InterlockedCompareExchange(&g_AppexHyperVmcsOperationActive, 1, 0) != 0) {
                status = STATUS_DEVICE_BUSY;
                bytesReturned = 0;
                break;
            }
            status = AppexHyperExecuteVmcsAllocLoadOnce(
                systemBuffer, outputLength, &bytesReturned);
            InterlockedExchange(&g_AppexHyperVmcsOperationActive, 0);
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_VMCS_WRITE_HLT_STATE_ONCE:
            if (InterlockedCompareExchange(&g_AppexHyperVmcsWriteHltOnceUsed, 1, 0) != 0) {
                status = STATUS_ACCESS_DENIED;
                bytesReturned = 0;
                break;
            }
            if (InterlockedCompareExchange(&g_AppexHyperVmcsWriteOperationActive, 1, 0) != 0) {
                status = STATUS_DEVICE_BUSY;
                bytesReturned = 0;
                break;
            }
            status = AppexHyperExecuteVmcsWriteHltStateOnce(
                systemBuffer, outputLength, &bytesReturned);
            InterlockedExchange(&g_AppexHyperVmcsWriteOperationActive, 0);
            break;

        default:
            status = STATUS_NOT_SUPPORTED;
            bytesReturned = 0;
            break;
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = bytesReturned;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}
