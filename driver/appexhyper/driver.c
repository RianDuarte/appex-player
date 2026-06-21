// APPEXPlayer - Native Hypervisor Driver
// appexhyper.sys — Kernel-mode driver entry point

#include <ntddk.h>
#include <intrin.h>
#include "inc/appexhyper.h"

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD AppexDriverUnload;
DRIVER_DISPATCH AppexCreateClose;
DRIVER_DISPATCH AppexDeviceControl;

NTSTATUS AppexDetectCpuCapabilities(OUT PAPPEX_CPU_CAPABILITIES Caps);

// ============================================================
// VMX per-processor state
// ============================================================
#define IA32_VMX_BASIC          0x00000480
#define IA32_VMX_PINBASED_CTLS  0x00000481
#define IA32_VMX_PROCBASED_CTLS 0x00000482
#define IA32_VMX_EXIT_CTLS      0x00000483
#define IA32_VMX_ENTRY_CTLS     0x00000484
#define IA32_VMX_PROCBASED_CTLS2 0x0000048B
#define MSR_FS_BASE             0xC0000100
#define MSR_GS_BASE             0xC0000101
#define CR4_VMXE                (1ULL << 13)
#define APPEX_MAX_PROCESSORS    64

// VMCS field encodings
#define VMCS_VM_INSTRUCTION_ERROR   0x00004400
#define VMCS_VM_EXIT_REASON         0x00004402
#define VMCS_EXIT_QUALIFICATION     0x00004404
#define VMCS_VM_EXIT_INSTRUCTION_LEN 0x0000440E
#define VMCS_PIN_BASED_CTLS         0x00004000
#define VMCS_CPU_BASED_CTLS         0x00004002
#define VMCS_CPU_BASED_CTLS2        0x00004004
#define VMCS_EXIT_CTLS              0x0000400C
#define VMCS_ENTRY_CTLS             0x00004012
#define VMCS_GUEST_VMCS_LINK_PTR    0x00002800

// VMCS guest state (16-bit, access=0 = full)
#define VMCS_GUEST_ES_SELECTOR      0x00000800
#define VMCS_GUEST_CS_SELECTOR      0x00000802
#define VMCS_GUEST_SS_SELECTOR      0x00000804
#define VMCS_GUEST_DS_SELECTOR      0x00000806
#define VMCS_GUEST_FS_SELECTOR      0x00000808
#define VMCS_GUEST_GS_SELECTOR      0x0000080A
#define VMCS_GUEST_LDTR_SELECTOR    0x0000080C
#define VMCS_GUEST_TR_SELECTOR      0x0000080E

// VMCS host state (16-bit, access=0 = full)
#define VMCS_HOST_CS_SELECTOR       0x00000C02
#define VMCS_HOST_SS_SELECTOR       0x00000C04
#define VMCS_HOST_DS_SELECTOR       0x00000C06
#define VMCS_HOST_ES_SELECTOR       0x00000C00
#define VMCS_HOST_FS_SELECTOR       0x00000C08
#define VMCS_HOST_GS_SELECTOR       0x00000C0A
#define VMCS_HOST_TR_SELECTOR       0x00000C0C

// VMCS guest state (32-bit: limit, access rights)
#define VMCS_GUEST_ES_LIMIT         0x00004800
#define VMCS_GUEST_CS_LIMIT         0x00004802
#define VMCS_GUEST_SS_LIMIT         0x00004804
#define VMCS_GUEST_DS_LIMIT         0x00004806
#define VMCS_GUEST_FS_LIMIT         0x00004808
#define VMCS_GUEST_GS_LIMIT         0x0000480A
#define VMCS_GUEST_LDTR_LIMIT       0x0000480C
#define VMCS_GUEST_TR_LIMIT         0x0000480E
#define VMCS_GUEST_GDTR_LIMIT       0x00004810
#define VMCS_GUEST_IDTR_LIMIT       0x00004812
#define VMCS_GUEST_ES_ACCESS_RIGHTS 0x00004814
#define VMCS_GUEST_CS_ACCESS_RIGHTS 0x00004816
#define VMCS_GUEST_SS_ACCESS_RIGHTS 0x00004818
#define VMCS_GUEST_DS_ACCESS_RIGHTS 0x0000481A
#define VMCS_GUEST_FS_ACCESS_RIGHTS 0x0000481C
#define VMCS_GUEST_GS_ACCESS_RIGHTS 0x0000481E
#define VMCS_GUEST_LDTR_ACCESS_RIGHTS 0x00004820
#define VMCS_GUEST_TR_ACCESS_RIGHTS 0x00004822
#define VMCS_GUEST_INTERRUPTIBILITY 0x00004824
#define VMCS_GUEST_ACTIVITY         0x00004826
#define VMCS_GUEST_SYSENTER_CS      0x0000482A

// VMCS guest state (64-bit)
#define VMCS_GUEST_CR0              0x00006800
#define VMCS_GUEST_CR3              0x00006802
#define VMCS_GUEST_CR4              0x00006804
#define VMCS_GUEST_ES_BASE          0x00006806
#define VMCS_GUEST_CS_BASE          0x00006808
#define VMCS_GUEST_SS_BASE          0x0000680A
#define VMCS_GUEST_DS_BASE          0x0000680C
#define VMCS_GUEST_FS_BASE          0x0000680E
#define VMCS_GUEST_GS_BASE          0x00006810
#define VMCS_GUEST_LDTR_BASE        0x00006812
#define VMCS_GUEST_TR_BASE          0x00006814
#define VMCS_GUEST_GDTR_BASE        0x00006816
#define VMCS_GUEST_IDTR_BASE        0x00006818
#define VMCS_GUEST_RSP              0x0000681C
#define VMCS_GUEST_RIP              0x0000681E
#define VMCS_GUEST_RFLAGS           0x00006820
#define VMCS_GUEST_PENDING_DBG      0x00006822
#define VMCS_GUEST_SYSENTER_ESP     0x00006824
#define VMCS_GUEST_SYSENTER_EIP     0x00006826

// VMCS host state (64-bit)
#define VMCS_HOST_CR0               0x00006C00
#define VMCS_HOST_CR3               0x00006C02
#define VMCS_HOST_CR4               0x00006C04
#define VMCS_HOST_FS_BASE           0x00006C06
#define VMCS_HOST_GS_BASE           0x00006C08
#define VMCS_HOST_TR_BASE           0x00006C0A
#define VMCS_HOST_GDTR_BASE         0x00006C0C
#define VMCS_HOST_IDTR_BASE         0x00006C0E
#define VMCS_HOST_SYSENTER_ESP      0x00006C10
#define VMCS_HOST_SYSENTER_EIP      0x00006C12
#define VMCS_HOST_RSP               0x00006C14
#define VMCS_HOST_RIP               0x00006C16

// VMCS host state (32-bit)
#define VMCS_HOST_SYSENTER_CS       0x00004C00

// Fase 4.5D: guest regions sizes
#define APPEX_GUEST_CODE_SIZE PAGE_SIZE
#define APPEX_GUEST_STACK_SIZE (PAGE_SIZE * 2)

// Additional MSRs
#define IA32_SYSENTER_CS            0x00000174
#define IA32_SYSENTER_ESP           0x00000175
#define IA32_SYSENTER_EIP           0x00000176
#define IA32_EFER                   0xC0000080
#define IA32_PAT                    0x00000277

typedef struct _APPEX_VMX_PROC_STATE {
    BOOLEAN VmxOn;
    ULONG   ProcessorNumber;
    NTSTATUS LastError;
    PVOID   Allocation;      // VMXON allocation (original ptr)
    PVOID   VmxonRegion;     // aligned VMXON region VA
    UINT64  VmxonRegionPa;
    ULONG   CleanupFailed;
    // VMCS state
    BOOLEAN VmcsLoaded;
    PVOID   VmcsAllocation;  // VMCS allocation (original ptr)
    PVOID   VmcsRegion;      // aligned VMCS region VA
    UINT64  VmcsRegionPa;
    // Fase 4.5B: host stack
    PVOID   HostStackAllocation;  // non-paged pool allocation
    // Fase 4.5D: guest regions
    PVOID   GuestCodeAllocation;  // guest HLT code
    PVOID   GuestStackAllocation; // guest stack
    // Fase 4.5E: VMLAUNCH result buffer
    PAPPEX_VMLAUNCH_RESULT VmlaunchResult;  // written by AppexVmExitStub
} APPEX_VMX_PROC_STATE;

typedef struct _APPEX_DEVICE_EXTENSION {
    PDEVICE_OBJECT          DeviceObject;
    UNICODE_STRING          SymbolicLink;
    APPEX_CPU_CAPABILITIES CpuCaps;
    APPEX_DRIVER_VERSION   DriverVersion;
    LONG                    OpenCount;
    KSPIN_LOCK              VmxLock;
    APPEX_VMX_PROC_STATE    VmxState[APPEX_MAX_PROCESSORS];
} APPEX_DEVICE_EXTENSION;

// Forward declarations for VMX helpers
static NTSTATUS AppexVmxOn(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexVmxOff(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetVmxState(APPEX_DEVICE_EXTENSION* DevExt,
                                  PAPPEX_VMX_STATUS Output);
static NTSTATUS AppexVmcsLoad(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexVmcsUnload(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetVmcsState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_VMCS_STATUS Output);
static NTSTATUS AppexVmcsWriteField(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_VMCS_FIELD_RW Access);
static NTSTATUS AppexVmcsReadField(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_FIELD_RW Access);
static UINT64   AppexAdjustVmxControls(UINT64 Desired, UINT64 MsrValue);
static NTSTATUS AppexVmcsSetupControls(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_VMCS_CONTROLS Controls);
static NTSTATUS AppexGetVmcsControls(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_VMCS_CONTROLS Controls);
static NTSTATUS AppexVmcsStateTest(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_STATE_TEST Test);
static NTSTATUS AppexGetCpuTableState(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_CPU_TABLE_STATE Output);
static NTSTATUS AppexAllocHostStack(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_HOST_STACK_STATE Output);
static NTSTATUS AppexFreeHostStack(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetHostStackState(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_HOST_STACK_STATE Output);
static NTSTATUS AppexVmcsSetupRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                         PAPPEX_REAL_STATE_INFO Info);
static NTSTATUS AppexGetRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_REAL_STATE_INFO Info);
static NTSTATUS AppexAllocGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_GUEST_REGION_STATE Output);
static NTSTATUS AppexFreeGuestRegions(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_GUEST_REGION_STATE Output);
static NTSTATUS AppexVmLaunchTest(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_VMLAUNCH_RESULT Result);
static VOID     AppexCleanupAllVmx(APPEX_DEVICE_EXTENSION* DevExt);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    NTSTATUS status;
    PDEVICE_OBJECT deviceObject = NULL;
    APPEX_DEVICE_EXTENSION* devExt = NULL;
    UNICODE_STRING deviceName;
    UNICODE_STRING symbolicLink;

    UNREFERENCED_PARAMETER(RegistryPath);

    DbgPrint("APPEX: DriverEntry v%u.%u.%u starting\n",
             APPEX_DRIVER_VERSION_MAJOR,
             APPEX_DRIVER_VERSION_MINOR,
             APPEX_DRIVER_VERSION_PATCH);

    // Register IRP handlers
    DriverObject->DriverUnload = AppexDriverUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexDeviceControl;

    // Create device
    RtlInitUnicodeString(&deviceName, APPEX_DEVICE_NAME);

    status = IoCreateDevice(
        DriverObject,
        sizeof(APPEX_DEVICE_EXTENSION),
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &deviceObject
    );

    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: IoCreateDevice failed: 0x%08lX\n", status);
        return status;
    }

    devExt = (APPEX_DEVICE_EXTENSION*)deviceObject->DeviceExtension;
    RtlZeroMemory(devExt, sizeof(APPEX_DEVICE_EXTENSION));
    devExt->DeviceObject = deviceObject;
    KeInitializeSpinLock(&devExt->VmxLock);

    // Create symbolic link
    RtlInitUnicodeString(&symbolicLink, APPEX_SYMBOLIC_LINK_NAME);

    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: IoCreateSymbolicLink failed: 0x%08lX\n", status);
        IoDeleteDevice(deviceObject);
        return status;
    }

    devExt->SymbolicLink = symbolicLink;

    // Initialize version
    devExt->DriverVersion.Major = APPEX_DRIVER_VERSION_MAJOR;
    devExt->DriverVersion.Minor = APPEX_DRIVER_VERSION_MINOR;
    devExt->DriverVersion.Patch = APPEX_DRIVER_VERSION_PATCH;
    devExt->DriverVersion.Reserved = 0;

    // Convert build date/time to wide char
    {
        ANSI_STRING ansiDate;
        ANSI_STRING ansiTime;
        UNICODE_STRING uniDate = { 0 };
        UNICODE_STRING uniTime = { 0 };

        RtlInitAnsiString(&ansiDate, __DATE__);
        RtlInitAnsiString(&ansiTime, __TIME__);

        status = RtlAnsiStringToUnicodeString(&uniDate, &ansiDate, TRUE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(devExt->DriverVersion.BuildDate, uniDate.Buffer,
                          min(uniDate.Length, (USHORT)(sizeof(devExt->DriverVersion.BuildDate) - sizeof(WCHAR))));
            RtlFreeUnicodeString(&uniDate);
        }

        status = RtlAnsiStringToUnicodeString(&uniTime, &ansiTime, TRUE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(devExt->DriverVersion.BuildTime, uniTime.Buffer,
                          min(uniTime.Length, (USHORT)(sizeof(devExt->DriverVersion.BuildTime) - sizeof(WCHAR))));
            RtlFreeUnicodeString(&uniTime);
        }
    }

    // Detect CPU capabilities
    status = AppexDetectCpuCapabilities(&devExt->CpuCaps);
    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: CPU detection failed: 0x%08lX (continuing)\n", status);
        RtlZeroMemory(&devExt->CpuCaps, sizeof(devExt->CpuCaps));
    }

    deviceObject->Flags &= ~DO_DEVICE_INITIALIZING;

    DbgPrint("APPEX: Driver loaded. Device: %ws\n", APPEX_DEVICE_NAME);
    return STATUS_SUCCESS;
}

VOID AppexDriverUnload(PDRIVER_OBJECT DriverObject)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PDEVICE_OBJECT deviceObject = DriverObject->DeviceObject;

    if (deviceObject) {
        devExt = (APPEX_DEVICE_EXTENSION*)deviceObject->DeviceExtension;

        // Attempt to clean up VMX state on all processors
        AppexCleanupAllVmx(devExt);

        if (devExt->SymbolicLink.Buffer) {
            IoDeleteSymbolicLink(&devExt->SymbolicLink);
        }
        IoDeleteDevice(deviceObject);
    }

    DbgPrint("APPEX: Driver unloaded\n");
}

// ============================================================
// AppexVmxOn — Execute VMXON on the current processor
// Binds affinity before setting CR4.VMXE and executing __vmx_on.
// Saves state immediately under lock on success.
// On any failure after __vmx_on success, rolls back with __vmx_off.
// ============================================================
static NTSTATUS AppexVmxOn(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG procNum;
    ULONG64 vmxBasic, cr4;
    UINT32 revisionId;
    PVOID allocation, vmxonRegion;
    PHYSICAL_ADDRESS pa;
    UINT64 physAddr64;
    unsigned char vmxStatus;
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    BOOLEAN vmxonExecuted = FALSE;

    procNum = KeGetCurrentProcessorNumber();

    if (procNum >= APPEX_MAX_PROCESSORS) {
        DbgPrint("APPEX: VMXON failed — processor %lu exceeds max\n", procNum);
        return STATUS_NOT_SUPPORTED;
    }

    if (!DevExt->CpuCaps.VmxSupported) {
        DbgPrint("APPEX: VMXON failed — VMX not supported by CPU\n");
        return STATUS_NOT_SUPPORTED;
    }
    if (!DevExt->CpuCaps.FeatureControlVmxEnabled) {
        DbgPrint("APPEX: VMXON failed — IA32_FEATURE_CONTROL VMX enable not set\n");
        return STATUS_DEVICE_NOT_READY;
    }

    // Read VMCS revision ID from IA32_VMX_BASIC MSR
    vmxBasic = __readmsr(IA32_VMX_BASIC);
    revisionId = (UINT32)vmxBasic & 0x7FFFFFFF;

    // Allocate memory for VMXON region (2 pages to guarantee 4KB alignment)
    allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'XMVX');
    if (!allocation) {
        DbgPrint("APPEX: VMXON failed — allocation error\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    // Align to 4KB boundary and prepare region
    vmxonRegion = (PVOID)(((ULONG_PTR)allocation + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    RtlZeroMemory(vmxonRegion, PAGE_SIZE);
    *(volatile UINT32*)vmxonRegion = revisionId;

    // Get physical address of aligned region
    pa = MmGetPhysicalAddress(vmxonRegion);
    physAddr64 = pa.QuadPart;

    DbgPrint("APPEX: VMXON Proc %lu, region VA=%p PA=%llx\n",
             procNum, vmxonRegion, physAddr64);

    // Phase 1 — Under lock: scan ALL processors for active VMXON
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            ExFreePoolWithTag(allocation, 'XMVX');
            DbgPrint("APPEX: VMXON failed — VMX already active on Proc %lu\n", i);
            return STATUS_ALREADY_COMMITTED;
        }
    }

    // Pin thread to this processor before VMXON
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << procNum));

    __try {
        cr4 = __readcr4();
        __writecr4(cr4 | CR4_VMXE);
        vmxStatus = __vmx_on(&physAddr64);
        if (vmxStatus != 0) {
            // VMXON instruction failed — restore CR4
            __writecr4(cr4);
            KeRevertToUserAffinityThreadEx(prevAff);
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            ExFreePoolWithTag(allocation, 'XMVX');
            DbgPrint("APPEX: VMXON instruction failed on Proc %lu (status=%u)\n",
                     procNum, vmxStatus);
            return STATUS_UNSUCCESSFUL;
        }
        vmxonExecuted = TRUE;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __writecr4(__readcr4() & ~CR4_VMXE);
        KeRevertToUserAffinityThreadEx(prevAff);
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        ExFreePoolWithTag(allocation, 'XMVX');
        DbgPrint("APPEX: VMXON exception on Proc %lu\n", procNum);
        return STATUS_UNSUCCESSFUL;
    }

    // __vmx_on succeeded — store state immediately under lock
    DevExt->VmxState[procNum].VmxOn = TRUE;
    DevExt->VmxState[procNum].ProcessorNumber = procNum;
    DevExt->VmxState[procNum].LastError = STATUS_SUCCESS;
    DevExt->VmxState[procNum].Allocation = allocation;
    DevExt->VmxState[procNum].VmxonRegion = vmxonRegion;
    DevExt->VmxState[procNum].VmxonRegionPa = physAddr64;
    DevExt->VmxState[procNum].CleanupFailed = 0;

    // Restore affinity
    KeRevertToUserAffinityThreadEx(prevAff);

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMXON success on Proc %lu (VmxOn=YES saved)\n", procNum);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmxOff — Execute VMXOFF (with affinity binding if needed)
// Finds the active VMXON state (current processor first, then scan),
// binds to that processor, executes VMXOFF, cleans up.
//
// CRITICAL: If VMXOFF fails, state is PRESERVED and memory is
// NOT freed. The processor stays in VMX root operation.
// ============================================================
static NTSTATUS AppexVmxOff(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG targetProc;
    ULONG currentProc;
    KIRQL oldIrql;
    PVOID allocation = NULL;
    ULONG_PTR prevAff = 0;
    BOOLEAN affinityChanged = FALSE;
    BOOLEAN vmxoffSuccess = FALSE;
    PVOID vmcsAlloc = NULL;
    UINT64 vmcsPa = 0;
    BOOLEAN haveVmcs = FALSE;

    currentProc = KeGetCurrentProcessorNumber();

    // Phase 1 — Under lock: find active VMXON state, cache allocations,
    // but do NOT clear VmxOn yet (prevents TOCTOU race).
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    if (currentProc < APPEX_MAX_PROCESSORS &&
        DevExt->VmxState[currentProc].VmxOn) {
        targetProc = currentProc;
        allocation = DevExt->VmxState[currentProc].Allocation;
        if (DevExt->VmxState[currentProc].VmcsLoaded) {
            haveVmcs = TRUE;
            vmcsAlloc = DevExt->VmxState[currentProc].VmcsAllocation;
            vmcsPa = DevExt->VmxState[currentProc].VmcsRegionPa;
        }
    } else {
        targetProc = APPEX_MAX_PROCESSORS;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].VmxOn) {
                targetProc = i;
                allocation = DevExt->VmxState[i].Allocation;
                if (DevExt->VmxState[i].VmcsLoaded) {
                    haveVmcs = TRUE;
                    vmcsAlloc = DevExt->VmxState[i].VmcsAllocation;
                    vmcsPa = DevExt->VmxState[i].VmcsRegionPa;
                }
                break;
            }
        }
        if (targetProc >= APPEX_MAX_PROCESSORS) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            DbgPrint("APPEX: VMXOFF failed — no active VMXON found\n");
            return STATUS_NOT_FOUND;
        }
    }

    DbgPrint("APPEX: VMXOFF found VmxOn on Proc %lu (scanned from Proc %lu)%s\n",
             targetProc, currentProc, haveVmcs ? ", has VMCS loaded" : "");

    // VmxOn stays TRUE (protects against concurrent VMXON on same CPU)
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    // Phase 2 — Bind to target processor if on a different CPU
    if (targetProc != KeGetCurrentProcessorNumber()) {
        prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
        affinityChanged = TRUE;
    }

    DbgPrint("APPEX: VMXOFF target Proc %lu (requested from Proc %lu)\n",
             targetProc, currentProc);

    // Phase 3 — If VMCS loaded, VMCLEAR + free VMCS first
    if (haveVmcs && vmcsPa != 0) {
        __try {
            UINT64 pa = vmcsPa;
            unsigned char st = __vmx_vmclear(&pa);
            if (st == 0) {
                DbgPrint("APPEX: VMXOFF VMCLEAR success on Proc %lu\n", targetProc);
                if (vmcsAlloc) {
                    ExFreePoolWithTag(vmcsAlloc, 'SMCV');
                }
            } else {
                DbgPrint("APPEX: VMXOFF VMCLEAR failed on Proc %lu (status=%u), "
                         "continuing with VMXOFF\n", targetProc, st);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            DbgPrint("APPEX: VMXOFF VMCLEAR exception on Proc %lu, "
                     "continuing with VMXOFF\n", targetProc);
        }
    }

    // Phase 4 — Execute VMXOFF (we are now on the target processor)
    __try {
        __vmx_off();
        __writecr4(__readcr4() & ~CR4_VMXE);
        vmxoffSuccess = TRUE;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __writecr4(__readcr4() & ~CR4_VMXE);
        DbgPrint("APPEX: VMXOFF exception on Proc %lu\n", targetProc);
    }

    // Phase 5 — Restore affinity
    if (affinityChanged) {
        KeRevertToUserAffinityThreadEx(prevAff);
    }

    // Phase 6 — Under lock: update state based on VMXOFF result
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    if (vmxoffSuccess) {
        // VMXOFF succeeded — clear state and free VMXON memory
        RtlZeroMemory(&DevExt->VmxState[targetProc],
                      sizeof(APPEX_VMX_PROC_STATE));
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        if (allocation) {
            ExFreePoolWithTag(allocation, 'XMVX');
        }

        DbgPrint("APPEX: VMXOFF success on Proc %lu\n", targetProc);
        return STATUS_SUCCESS;
    }

    // VMXOFF FAILED — PRESERVE state, do NOT free memory.
    // Processor remains in VMX root operation (critical).
    DevExt->VmxState[targetProc].LastError = STATUS_UNSUCCESSFUL;
    DevExt->VmxState[targetProc].CleanupFailed++;

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: CRITICAL — VMXOFF failed on Proc %lu, "
             "state preserved, memory NOT freed\n", targetProc);
    return STATUS_UNSUCCESSFUL;
}

// ============================================================
// AppexGetVmxState — Return VMX status (scans all processors)
// Returns the first processor with VmxOn == TRUE, or current
// processor state if none is active.
// ============================================================
static NTSTATUS AppexGetVmxState(APPEX_DEVICE_EXTENSION* DevExt,
                                  PAPPEX_VMX_STATUS Output)
{
    KIRQL oldIrql;

    RtlZeroMemory(Output, sizeof(APPEX_VMX_STATUS));

    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    // Scan all processors for active VMXON
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn) {
            Output->VmxOn = TRUE;
            Output->ProcessorNumber = DevExt->VmxState[i].ProcessorNumber;
            Output->VmxonRegionPa = DevExt->VmxState[i].VmxonRegionPa;
            Output->LastError = DevExt->VmxState[i].LastError;
            break;
        }
    }

    // If no active VMXON found, report current processor state
    if (!Output->VmxOn) {
        ULONG procNum = KeGetCurrentProcessorNumber();
        if (procNum < APPEX_MAX_PROCESSORS) {
            Output->LastError = DevExt->VmxState[procNum].LastError;
        }
        Output->ProcessorNumber = procNum;
    }

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    return STATUS_SUCCESS;
}

// ============================================================
// AppexAdjustVmxControls — Sanitize desired control value against
// the allowed masks from an IA32_VMX_xxx_CTLS MSR.
//
// MSR format (Intel SDM):
//   Bits [31:0]  = allowed 1-setting  (1 = can set this bit to 1)
//   Bits [63:32] = allowed 0-setting  (1 = can set this bit to 0)
//
// Adjusted result:
//   bits that must be 1 (NOT in allowed 0) are forced to 1
//   bits that must be 0 (NOT in allowed 1) are forced to 0
//
// Formula: adjusted = (desired | mustBe1) & allowed1
//   mustBe1  = ~allowed0  (bits that MUST be 1)
//   allowed1 =  allowed1  (bits that CAN be 1)
// ============================================================
static UINT64 AppexAdjustVmxControls(UINT64 Desired, UINT64 MsrValue)
{
    UINT64 allowed1 = MsrValue & 0xFFFFFFFFULL;     // can be 1
    UINT64 allowed0 = (MsrValue >> 32) & 0xFFFFFFFFULL; // can be 0
    UINT64 mustBe1 = (~allowed0) & 0xFFFFFFFFULL;      // MUST be 1

    return (Desired | mustBe1) & allowed1;
}

// ============================================================
// AppexVmcsSetupControls — Write all VMCS control fields and
// read back to verify. Uses AppexAdjustVmxControls to sanitize.
//
// Fields written (in order):
//   PinBasedCtls, CpuBasedCtls, CpuBasedCtls2 (if supported),
//   ExitCtls, EntryCtls, LinkPointer
//
// Each field is: VMWRITE → VMREAD → compare. On mismatch or
// VMX error, Status and VmInstructionError are set and the
// function continues to the next field (best-effort).
// ============================================================
static NTSTATUS AppexVmcsSetupControls(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_VMCS_CONTROLS Controls)
{
    UNREFERENCED_PARAMETER(DevExt);

    Controls->Status = STATUS_SUCCESS;
    Controls->VmInstructionError = 0;

#define VMCS_SET_VERIFY(FIELD_ENC, SRC_FIELD) \
    do { \
        UINT64 _written = Controls->SRC_FIELD; \
        UINT64 _readback = 0; \
        unsigned char _st; \
        _st = __vmx_vmwrite(FIELD_ENC, _written); \
        if (_st != 0) { \
            UINT64 _err = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
            Controls->VmInstructionError = (UINT32)_err; \
            Controls->Status = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: VMWRITE " #SRC_FIELD " failed, instr_err=%u\n", (UINT32)_err); \
        } else { \
            _st = __vmx_vmread(FIELD_ENC, &_readback); \
            if (_st != 0) { \
                UINT64 _err = 0; \
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
                Controls->VmInstructionError = (UINT32)_err; \
                Controls->Status = STATUS_UNSUCCESSFUL; \
                DbgPrint("APPEX: VMREAD " #SRC_FIELD " failed, instr_err=%u\n", (UINT32)_err); \
            } else if (_readback != _written) { \
                Controls->Status = STATUS_UNSUCCESSFUL; \
                DbgPrint("APPEX: " #SRC_FIELD " mismatch: wrote 0x%llX, read 0x%llX\n", \
                         _written, _readback); \
            } \
            Controls->SRC_FIELD = _readback; \
        } \
    } while(0)

    // Pin-based controls
    {
        UINT64 adjusted = AppexAdjustVmxControls(
            Controls->PinBasedCtls, __readmsr(IA32_VMX_PINBASED_CTLS));
        Controls->PinBasedCtls = adjusted;
        VMCS_SET_VERIFY(VMCS_PIN_BASED_CTLS, PinBasedCtls);
    }

    // Primary proc-based controls
    {
        UINT64 adjusted = AppexAdjustVmxControls(
            Controls->CpuBasedCtls, __readmsr(IA32_VMX_PROCBASED_CTLS));
        Controls->CpuBasedCtls = adjusted;
        VMCS_SET_VERIFY(VMCS_CPU_BASED_CTLS, CpuBasedCtls);
    }

    // Secondary proc-based controls (only if primary has activate-secondary bit)
    {
        UINT64 primary = Controls->CpuBasedCtls;
        if (primary & (1ULL << 31)) {  // CPU_BASED_ACTIVATE_SECONDARY_CONTROLS
            UINT64 adjusted = AppexAdjustVmxControls(
                Controls->CpuBasedCtls2, __readmsr(IA32_VMX_PROCBASED_CTLS2));
            Controls->CpuBasedCtls2 = adjusted;
            VMCS_SET_VERIFY(VMCS_CPU_BASED_CTLS2, CpuBasedCtls2);
        } else {
            Controls->CpuBasedCtls2 = 0;
        }
    }

    // VM-exit controls
    {
        UINT64 adjusted = AppexAdjustVmxControls(
            Controls->ExitCtls, __readmsr(IA32_VMX_EXIT_CTLS));
        Controls->ExitCtls = adjusted;
        VMCS_SET_VERIFY(VMCS_EXIT_CTLS, ExitCtls);
    }

    // VM-entry controls
    {
        UINT64 adjusted = AppexAdjustVmxControls(
            Controls->EntryCtls, __readmsr(IA32_VMX_ENTRY_CTLS));
        Controls->EntryCtls = adjusted;
        VMCS_SET_VERIFY(VMCS_ENTRY_CTLS, EntryCtls);
    }

    // VMCS link pointer (must be 0xFFFFFFFFFFFFFFFF for no-shadow)
    {
        Controls->LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
        VMCS_SET_VERIFY(VMCS_GUEST_VMCS_LINK_PTR, LinkPointer);
    }

#undef VMCS_SET_VERIFY

    DbgPrint("APPEX: VMCS_SETUP_CONTROLS Status=0x%08lX, InstrErr=%u\n",
             Controls->Status, Controls->VmInstructionError);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexGetVmcsControls — Read all VMCS control fields and
// return their current values.
// ============================================================
static NTSTATUS AppexGetVmcsControls(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_VMCS_CONTROLS Controls)
{
    UNREFERENCED_PARAMETER(DevExt);

    RtlZeroMemory(Controls, sizeof(APPEX_VMCS_CONTROLS));
    Controls->Status = STATUS_SUCCESS;

#define VMCS_GET(FIELD_ENC, DST_FIELD) \
    do { \
        UINT64 _val = 0; \
        unsigned char _st = __vmx_vmread(FIELD_ENC, &_val); \
        if (_st != 0) { \
            UINT64 _err = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
            Controls->VmInstructionError = (UINT32)_err; \
            Controls->Status = STATUS_UNSUCCESSFUL; \
        } \
        Controls->DST_FIELD = _val; \
    } while(0)

    VMCS_GET(VMCS_PIN_BASED_CTLS, PinBasedCtls);
    VMCS_GET(VMCS_CPU_BASED_CTLS, CpuBasedCtls);
    VMCS_GET(VMCS_CPU_BASED_CTLS2, CpuBasedCtls2);
    VMCS_GET(VMCS_EXIT_CTLS, ExitCtls);
    VMCS_GET(VMCS_ENTRY_CTLS, EntryCtls);
    VMCS_GET(VMCS_GUEST_VMCS_LINK_PTR, LinkPointer);

#undef VMCS_GET

    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsStateTest — Fase 4.4A: validate VMCS Host/Guest state
// fields using only VMWRITE + VMREAD (no VMLAUNCH).
//
// For each slot: VMWRITE(FieldEncoding, WriteValue),
// VMREAD(FieldEncoding) → ReadbackValue, compare.
// If mismatch, Status=UNSUCCESSFUL.
//
// Safe because VMCS is loaded but no VM entry is attempted.
// ============================================================
static NTSTATUS AppexVmcsStateTest(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_STATE_TEST Test)
{
    ULONG procNum = KeGetCurrentProcessorNumber();
    NTSTATUS status = STATUS_SUCCESS;

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Test->DriverStatus = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }
    if (!DevExt->VmxState[procNum].VmxOn) {
        Test->DriverStatus = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    if (!DevExt->VmxState[procNum].VmcsLoaded) {
        Test->DriverStatus = STATUS_NOT_FOUND;
        return STATUS_SUCCESS;
    }

    Test->DriverStatus = STATUS_SUCCESS;
    Test->VmInstructionError = 0;

    for (ULONG i = 0; i < Test->SlotCount && i < APPEX_VMCS_STATE_TEST_MAX_SLOTS; i++) {
        PAPPEX_VMCS_STATE_SLOT slot = &Test->Slots[i];
        UINT32 fieldEnc = slot->FieldEncoding;
        UINT64 writeVal = slot->WriteValue;
        UINT64 readVal = 0;
        unsigned char st;

        slot->ReadbackValue = 0;
        slot->Status = STATUS_SUCCESS;
        slot->VmInstructionError = 0;

        // VMWRITE
        st = __vmx_vmwrite(fieldEnc, writeVal);
        if (st != 0) {
            UINT64 err = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
            slot->VmInstructionError = (UINT32)err;
            slot->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCS_STATE_TEST[%u] VMWRITE field=0x%04X val=0x%llX failed, err=%llu\n",
                     i, fieldEnc, writeVal, err);
            Test->VmInstructionError = slot->VmInstructionError;
            continue;
        }

        // VMREAD verify
        st = __vmx_vmread(fieldEnc, &readVal);
        if (st != 0) {
            UINT64 err = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
            slot->VmInstructionError = (UINT32)err;
            slot->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCS_STATE_TEST[%u] VMREAD field=0x%04X failed, err=%llu\n",
                     i, fieldEnc, err);
            Test->VmInstructionError = slot->VmInstructionError;
            continue;
        }

        slot->ReadbackValue = readVal;

        if (readVal != writeVal) {
            slot->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCS_STATE_TEST[%u] mismatch: field=0x%04X wrote 0x%llX read 0x%llX\n",
                     i, fieldEnc, writeVal, readVal);
        }
    }

    return status;
}

// ============================================================
// AppexGetCpuTableState — Fase 4.5A: read GDTR, IDTR, TR via
// ASM helpers (sgdt / sidt / str). No VMX required.
// ============================================================
static NTSTATUS AppexGetCpuTableState(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_CPU_TABLE_STATE Output)
{
    UNREFERENCED_PARAMETER(DevExt);

    RtlZeroMemory(Output, sizeof(*Output));

    __try {
        AppexAsmReadGdtr(&Output->Gdtr);
        AppexAsmReadIdtr(&Output->Idtr);
        AppexAsmReadTr(&Output->TrSelector);
        Output->DriverStatus = STATUS_SUCCESS;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Output->DriverStatus = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: GET_CPU_TABLE_STATE exception 0x%X\n",
                 GetExceptionCode());
    }

    return STATUS_SUCCESS;
}

// ============================================================
// AppexAllocHostStack — Fase 4.5B: allocate 2 pages non-paged
// for host stack. StackTop = StackBase + size, 16-byte aligned.
// Stored per-processor in VmxState for cleanup.
// ============================================================
#define APPEX_HOST_STACK_PAGE_COUNT 2
#define APPEX_HOST_STACK_SIZE (PAGE_SIZE * APPEX_HOST_STACK_PAGE_COUNT)

static NTSTATUS AppexAllocHostStack(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_HOST_STACK_STATE Output)
{
    ULONG procNum = KeGetCurrentProcessorNumber();
    PVOID alloc;

    RtlZeroMemory(Output, sizeof(*Output));

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Output->Status = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    // Free existing allocation first (safe if NULL)
    if (DevExt->VmxState[procNum].HostStackAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].HostStackAllocation, 'KCAH');
        DevExt->VmxState[procNum].HostStackAllocation = NULL;
    }

    alloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_HOST_STACK_SIZE, 'KCAH');
    if (!alloc) {
        Output->Status = STATUS_INSUFFICIENT_RESOURCES;
        return STATUS_SUCCESS;
    }

    DevExt->VmxState[procNum].HostStackAllocation = alloc;

    Output->StackBase = (UINT64)alloc;
    Output->StackSize = APPEX_HOST_STACK_SIZE;
    Output->StackTop = ((UINT64)alloc + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xF;
    Output->Status = STATUS_SUCCESS;

    DbgPrint("APPEX: ALLOC_HOST_STACK Proc %lu, base=%p top=0x%llX size=%u\n",
             procNum, alloc, Output->StackTop, Output->StackSize);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexFreeHostStack — Free per-processor host stack if allocated.
// Safe to call multiple times or with NULL.
// ============================================================
static NTSTATUS AppexFreeHostStack(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG procNum = KeGetCurrentProcessorNumber();

    if (procNum >= APPEX_MAX_PROCESSORS) {
        return STATUS_SUCCESS;
    }

    if (DevExt->VmxState[procNum].HostStackAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].HostStackAllocation, 'KCAH');
        DevExt->VmxState[procNum].HostStackAllocation = NULL;
        DbgPrint("APPEX: FREE_HOST_STACK Proc %lu\n", procNum);
    }

    return STATUS_SUCCESS;
}

// ============================================================
// AppexGetHostStackState — Return current host stack state
// without modifying anything.
// ============================================================
static NTSTATUS AppexGetHostStackState(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_HOST_STACK_STATE Output)
{
    ULONG procNum = KeGetCurrentProcessorNumber();

    RtlZeroMemory(Output, sizeof(*Output));

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Output->Status = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    if (DevExt->VmxState[procNum].HostStackAllocation) {
        PVOID alloc = DevExt->VmxState[procNum].HostStackAllocation;
        Output->StackBase = (UINT64)alloc;
        Output->StackSize = APPEX_HOST_STACK_SIZE;
        Output->StackTop = ((UINT64)alloc + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xF;
        Output->Status = STATUS_SUCCESS;
    } else {
        Output->StackBase = 0;
        Output->StackTop = 0;
        Output->StackSize = 0;
        Output->Status = STATUS_SUCCESS;
    }

    return STATUS_SUCCESS;
}

// Global pointers for VMLAUNCH (non-static for ASM access)
PAPPEX_VMLAUNCH_RESULT g_VmlaunchResultPtr = NULL;
UINT64 g_VmlaunchOrigRsp = 0;
UINT64 g_VmlaunchContRip = 0;

// ============================================================
// AppexVmExitHandler — Called by AppexVmexitStubAsm after VMEXIT.
// Reads exit info from VMCS, stores to result buffer, does VMXOFF.
// Runs on the dedicated host stack (non-paged pool).
// ============================================================
__declspec(noinline) VOID AppexVmExitHandler(
    PAPPEX_VMLAUNCH_RESULT Result)
{
    if (Result) {
        __vmx_vmread(VMCS_VM_EXIT_REASON, &Result->VmExitReason);
        __vmx_vmread(VMCS_EXIT_QUALIFICATION, &Result->ExitQualification);
        __vmx_vmread(VMCS_VM_EXIT_INSTRUCTION_LEN, &Result->VmExitInstructionLen);
        __vmx_vmread(VMCS_GUEST_RIP, &Result->GuestRipAfter);
        __vmx_vmread(VMCS_GUEST_RSP, &Result->GuestRspAfter);
    }

    // VMXOFF — exit VMX root operation
    __vmx_off();
    __writecr4(__readcr4() & ~CR4_VMXE);
}

// ============================================================
// AppexVmlaunchContinuation — Jump target after VMEXIT + VMXOFF.
// Runs on the ORIGINAL stack (restored by AppexVmexitStubAsm).
// Simply returns to the IOCTL handler caller.
// ============================================================
__declspec(noinline) static VOID AppexVmlaunchContinuation(VOID)
{
    // All work done by AppexVmExitHandler — just return
}

// ============================================================
// AppexVmLaunchHelper — Called by AppexVmLaunchTest to execute
// the actual __vmx_vmlaunch(). Sets HOST_RSP = _AddressOfReturnAddress()
// so that after VMEXIT, AppexVmExitStub can RET directly to the
// caller of this function (AppexVmLaunchTest).
// ============================================================
__declspec(noinline) static VOID AppexVmLaunchHelper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMLAUNCH_RESULT Result,
    ULONG targetProc)
{
    PVOID hostStack = DevExt->VmxState[targetProc].HostStackAllocation;
    UINT64 hostStackEnd = (UINT64)hostStack + APPEX_HOST_STACK_SIZE;

    // Set globals for AppexVmexitStubAsm
    g_VmlaunchResultPtr = Result;
    g_VmlaunchOrigRsp = (UINT64)_AddressOfReturnAddress();
    g_VmlaunchContRip = (UINT64)AppexVmlaunchContinuation;

    // Read guest RIP/RSP before VMLAUNCH
    __vmx_vmread(VMCS_GUEST_RIP, &Result->GuestRipBefore);
    __vmx_vmread(VMCS_GUEST_RSP, &Result->GuestRspBefore);

    // Set HOST_RSP = dedicated host stack (non-paged pool)
    __vmx_vmwrite(VMCS_HOST_RSP, hostStackEnd);

    // HOST_RIP was set by SETUP_REAL_STATE to AppexVmexitStubAsm
    // Override it here to ensure correctness
    __vmx_vmwrite(VMCS_HOST_RIP, (UINT64)AppexVmexitStubAsm);

    // Execute VMLAUNCH
    unsigned char st = __vmx_vmlaunch();

    // If VMLAUNCH fails, we get here with non-zero status
    // (If VMLAUNCH succeeds, execution continues at AppexVmexitStubAsm)
    Result->VmlaunchStatus = st;
    if (st != 0) {
        UINT64 err = 0;
        __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
        Result->VmInstructionError = (UINT32)err;
    }
}

// ============================================================
// AppexVmLaunchTest — Fase 4.5E: IOCTL handler for first VMLAUNCH.
// Validates preconditions, calls helper, reads results.
// ============================================================
static NTSTATUS AppexVmLaunchTest(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_VMLAUNCH_RESULT Result)
{
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;

    RtlZeroMemory(Result, sizeof(*Result));

    // Scan for VMXON + VMCS loaded processor
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: VMLAUNCH_TEST — no VMX processor found\n");
        return STATUS_SUCCESS;
    }

    // Verify guest regions allocated
    if (!DevExt->VmxState[targetProc].GuestCodeAllocation ||
        !DevExt->VmxState[targetProc].GuestStackAllocation) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: VMLAUNCH_TEST — guest regions not allocated\n");
        return STATUS_SUCCESS;
    }

    // Verify host stack allocated
    if (!DevExt->VmxState[targetProc].HostStackAllocation) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: VMLAUNCH_TEST — host stack not allocated\n");
        return STATUS_SUCCESS;
    }

    // Pin to target processor
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    // Call helper (does actual VMLAUNCH with host stack + ASM stub)
    AppexVmLaunchHelper(DevExt, Result, targetProc);

    // If we get here (either VMLAUNCH failed or AppexVmExitStub returned):
    // Exit info already in Result buffer (written by AppexVmLaunchHelper
    // on failure, or by AppexVmExitStub on success+VMEXIT)

    // Cleanup global pointer
    g_VmlaunchResultPtr = NULL;
    Result->DriverStatus = STATUS_SUCCESS;

    DbgPrint("APPEX: VMLAUNCH_TEST status=0x%llX exitReason=%llu\n",
             Result->VmlaunchStatus, Result->VmExitReason);

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsSetupRealState — Fase 4.5C: write all host/guest
// state fields using real CPU values. No VMLAUNCH.
//
// Reads GDTR/IDTR/TR via ASM helpers, MSRs for CRs/EFER/PAT,
// and current segment selectors from known Windows x64 values.
// Writes to VMCS, validates by reading back.
// ============================================================
static NTSTATUS AppexVmcsSetupRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                         PAPPEX_REAL_STATE_INFO Info)
{
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    NTSTATUS status = STATUS_SUCCESS;
    UINT64 cr0, cr3, cr4;
    UINT64 fsBase, gsBase, trBase;
    UINT64 gdtrBase, idtrBase;
    UINT32 gdtrLimit, idtrLimit;
    USHORT trSelector;
    UINT64 sysenterCs, sysenterEsp, sysenterEip;
    UINT64 hostRsp;
    UINT64 hostRip;
    APPEX_DTR gdtr, idtr;

    RtlZeroMemory(Info, sizeof(*Info));

    // Scan ALL processors for VmxOn + VmcsLoaded
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Info->DriverStatus = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    // Pin to target processor while still under lock
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    __try {

        // ---- Read real CPU state ----
        cr0 = __readcr0();
        cr3 = __readcr3();
        cr4 = __readcr4();
        fsBase = __readmsr(MSR_FS_BASE);
        gsBase = __readmsr(MSR_GS_BASE);
        sysenterCs = __readmsr(IA32_SYSENTER_CS);
        sysenterEsp = __readmsr(IA32_SYSENTER_ESP);
        sysenterEip = __readmsr(IA32_SYSENTER_EIP);

        // GDTR / IDTR via ASM
        AppexAsmReadGdtr(&gdtr);
        AppexAsmReadIdtr(&idtr);
        gdtrBase = gdtr.Base;
        gdtrLimit = gdtr.Limit;
        idtrBase = idtr.Base;
        idtrLimit = idtr.Limit;

        // TR selector via ASM
        trSelector = 0;
        AppexAsmReadTr(&trSelector);

        // TR base: read from GDT entry (x64 TSS descriptor = 16 bytes)
        {
            UINT64 trIndex = trSelector >> 3;
            UINT64 descOffset = trIndex * 16;
            PUCHAR gdtEntry = NULL;
            trBase = 0;
            if (descOffset + 16 <= gdtrLimit + 1) {
                gdtEntry = (PUCHAR)(gdtrBase + descOffset);
                trBase = *(UINT32*)&gdtEntry[2];        // Base 23:0
                trBase |= (UINT64)gdtEntry[6] << 24;     // Base 31:24
                trBase |= (UINT64)*(UINT32*)&gdtEntry[7] << 32;  // Base 63:32
            }
            DbgPrint("APPEX: REAL_STATE TR selector=0x%X base=0x%llX\n",
                     trSelector, trBase);
        }

        // Host stack — scan all processors for allocation
        hostRsp = 0;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].HostStackAllocation) {
                PVOID hostStack = DevExt->VmxState[i].HostStackAllocation;
                hostRsp = ((UINT64)hostStack + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xF;
                break;
            }
        }
        if (hostRsp == 0) {
            Info->DriverStatus = STATUS_DEVICE_NOT_READY;
            DbgPrint("APPEX: REAL_STATE — HostStackAllocation not found on any CPU\n");
            __leave;
        }

        // Host RIP = address of real stub function
        hostRip = (UINT64)AppexVmexitStubAsm;

        // ============================================================
        // Write HOST STATE to VMCS (with VMWRITE error checking)
        // ============================================================
#define VMWRITE_NR(field, value) \
    do { \
        if (__vmx_vmwrite((field), (value)) != 0) { \
            UINT64 _e = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_e); \
            Info->VmInstructionError = (UINT32)_e; \
            Info->DriverStatus = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: REAL_STATE VMWRITE 0x%04X failed, err=%llu\n", (field), _e); \
            __leave; \
        } \
    } while(0)

        VMWRITE_NR(VMCS_HOST_CR0, cr0);
        VMWRITE_NR(VMCS_HOST_CR3, cr3);
        VMWRITE_NR(VMCS_HOST_CR4, cr4);

        VMWRITE_NR(VMCS_HOST_CS_SELECTOR, 0x10);
        VMWRITE_NR(VMCS_HOST_SS_SELECTOR, 0x08);
        VMWRITE_NR(VMCS_HOST_DS_SELECTOR, 0x08);
        VMWRITE_NR(VMCS_HOST_ES_SELECTOR, 0);
        VMWRITE_NR(VMCS_HOST_FS_SELECTOR, 0);
        VMWRITE_NR(VMCS_HOST_GS_SELECTOR, 0);
        VMWRITE_NR(VMCS_HOST_TR_SELECTOR, trSelector);

        VMWRITE_NR(VMCS_HOST_FS_BASE, fsBase);
        VMWRITE_NR(VMCS_HOST_GS_BASE, gsBase);
        VMWRITE_NR(VMCS_HOST_TR_BASE, trBase);

        VMWRITE_NR(VMCS_HOST_GDTR_BASE, gdtrBase);
        VMWRITE_NR(VMCS_HOST_IDTR_BASE, idtrBase);

        VMWRITE_NR(VMCS_HOST_SYSENTER_CS, (UINT32)sysenterCs);
        VMWRITE_NR(VMCS_HOST_SYSENTER_ESP, sysenterEsp);
        VMWRITE_NR(VMCS_HOST_SYSENTER_EIP, sysenterEip);

        VMWRITE_NR(VMCS_HOST_RSP, hostRsp);
        VMWRITE_NR(VMCS_HOST_RIP, hostRip);

        // ============================================================
        // Write GUEST STATE to VMCS (64-bit long mode)
        // ============================================================
        VMWRITE_NR(VMCS_GUEST_CR0, cr0);
        VMWRITE_NR(VMCS_GUEST_CR3, cr3);
        VMWRITE_NR(VMCS_GUEST_CR4, cr4);

        VMWRITE_NR(VMCS_GUEST_CS_SELECTOR, 0x10);
        VMWRITE_NR(VMCS_GUEST_CS_BASE, 0);
        VMWRITE_NR(VMCS_GUEST_CS_LIMIT, 0xFFFFFFFF);
        VMWRITE_NR(VMCS_GUEST_CS_ACCESS_RIGHTS, 0x209B);

        VMWRITE_NR(VMCS_GUEST_SS_SELECTOR, 0x08);
        VMWRITE_NR(VMCS_GUEST_SS_BASE, 0);
        VMWRITE_NR(VMCS_GUEST_SS_LIMIT, 0xFFFFFFFF);
        VMWRITE_NR(VMCS_GUEST_SS_ACCESS_RIGHTS, 0x2093);

        VMWRITE_NR(VMCS_GUEST_DS_SELECTOR, 0x08);
        VMWRITE_NR(VMCS_GUEST_DS_BASE, 0);
        VMWRITE_NR(VMCS_GUEST_DS_LIMIT, 0xFFFFFFFF);
        VMWRITE_NR(VMCS_GUEST_DS_ACCESS_RIGHTS, 0x2093);

        VMWRITE_NR(VMCS_GUEST_ES_SELECTOR, 0);
        VMWRITE_NR(VMCS_GUEST_ES_BASE, 0);
        VMWRITE_NR(VMCS_GUEST_ES_LIMIT, 0xFFFFFFFF);
        VMWRITE_NR(VMCS_GUEST_ES_ACCESS_RIGHTS, 0x10093);

        VMWRITE_NR(VMCS_GUEST_FS_SELECTOR, 0);
        VMWRITE_NR(VMCS_GUEST_FS_BASE, fsBase);
        VMWRITE_NR(VMCS_GUEST_FS_LIMIT, 0xFFFFFFFF);
        VMWRITE_NR(VMCS_GUEST_FS_ACCESS_RIGHTS, 0x10093);

        VMWRITE_NR(VMCS_GUEST_GS_SELECTOR, 0);
        VMWRITE_NR(VMCS_GUEST_GS_BASE, gsBase);
        VMWRITE_NR(VMCS_GUEST_GS_LIMIT, 0xFFFFFFFF);
        VMWRITE_NR(VMCS_GUEST_GS_ACCESS_RIGHTS, 0x10093);

        VMWRITE_NR(VMCS_GUEST_GDTR_BASE, gdtrBase);
        VMWRITE_NR(VMCS_GUEST_GDTR_LIMIT, gdtrLimit);
        VMWRITE_NR(VMCS_GUEST_IDTR_BASE, idtrBase);
        VMWRITE_NR(VMCS_GUEST_IDTR_LIMIT, idtrLimit);

        // Guest RIP/RSP — scan all processors for allocations
        {
            UINT64 guestRip = 0, guestRsp = 0;
            for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
                if (DevExt->VmxState[i].GuestCodeAllocation && guestRip == 0) {
                    guestRip = (UINT64)DevExt->VmxState[i].GuestCodeAllocation;
                }
                if (DevExt->VmxState[i].GuestStackAllocation && guestRsp == 0) {
                    PVOID stack = DevExt->VmxState[i].GuestStackAllocation;
                    guestRsp = ((UINT64)stack + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xF;
                }
            }
            if (guestRip == 0) {
                Info->DriverStatus = STATUS_DEVICE_NOT_READY;
                DbgPrint("APPEX: REAL_STATE — GuestCodeAllocation not found on any CPU\n");
                __leave;
            }
            if (guestRsp == 0) {
                Info->DriverStatus = STATUS_DEVICE_NOT_READY;
                DbgPrint("APPEX: REAL_STATE — GuestStackAllocation not found on any CPU\n");
                __leave;
            }
            VMWRITE_NR(VMCS_GUEST_RIP, guestRip);
            VMWRITE_NR(VMCS_GUEST_RSP, guestRsp);
            Info->GuestRip = guestRip;
            Info->GuestRsp = guestRsp;
        }
        VMWRITE_NR(VMCS_GUEST_RFLAGS, 0x2);

        VMWRITE_NR(VMCS_GUEST_INTERRUPTIBILITY, 0);
        VMWRITE_NR(VMCS_GUEST_ACTIVITY, 0);
        VMWRITE_NR(VMCS_GUEST_SYSENTER_CS, (UINT32)sysenterCs);
        VMWRITE_NR(VMCS_GUEST_SYSENTER_ESP, sysenterEsp);
        VMWRITE_NR(VMCS_GUEST_SYSENTER_EIP, sysenterEip);
        VMWRITE_NR(VMCS_GUEST_PENDING_DBG, 0);

#undef VMWRITE_NR

        // ============================================================
        // Populate output Info struct (host state)
        // ============================================================
        Info->HostCr0 = cr0;
        Info->HostCr3 = cr3;
        Info->HostCr4 = cr4;
        Info->HostCsSelector = 0x10;
        Info->HostSsSelector = 0x08;
        Info->HostDsSelector = 0x08;
        Info->HostEsSelector = 0;
        Info->HostFsSelector = 0;
        Info->HostGsSelector = 0;
        Info->HostTrSelector = trSelector;
        Info->HostFsBase = fsBase;
        Info->HostGsBase = gsBase;
        Info->HostTrBase = trBase;
        Info->HostGdtrBase = gdtrBase;
        Info->HostGdtrLimit = gdtrLimit;
        Info->HostIdtrBase = idtrBase;
        Info->HostIdtrLimit = idtrLimit;
        Info->HostSysenterCs = sysenterCs;
        Info->HostSysenterEsp = sysenterEsp;
        Info->HostSysenterEip = sysenterEip;
        Info->HostRsp = hostRsp;
        Info->HostRip = hostRip;

        // Populate output Info struct (guest state)
        Info->GuestCr0 = cr0;
        Info->GuestCr3 = cr3;
        Info->GuestCr4 = cr4;
        // GuestRip/GuestRsp set above from allocated regions
        Info->GuestRflags = 0x2;

        Info->DriverStatus = STATUS_SUCCESS;
        Info->VmInstructionError = 0;

        DbgPrint("APPEX: SETUP_REAL_STATE success on Proc %lu\n", targetProc);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Info->DriverStatus = STATUS_UNSUCCESSFUL;
        status = STATUS_SUCCESS;
        DbgPrint("APPEX: SETUP_REAL_STATE exception 0x%X\n",
                 GetExceptionCode());
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return status;
}

// ============================================================
// AppexGetRealState — Return last real state written to VMCS
// by reading back key fields from the VMCS.
// ============================================================
static NTSTATUS AppexGetRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_REAL_STATE_INFO Info)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;

    RtlZeroMemory(Info, sizeof(*Info));

    // Scan for VMXON + VMCS loaded processor
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Info->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: GET_REAL_STATE — no VMX processor found\n");
        return STATUS_SUCCESS;
    }
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    __try {
#define VMREAD_NR(field, dst) \
    do { \
        if (__vmx_vmread((field), &(dst)) != 0) { \
            UINT64 _e = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_e); \
            Info->VmInstructionError = (UINT32)_e; \
            Info->DriverStatus = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: GET_REAL_STATE VMREAD 0x%04X failed, err=%llu\n", (field), _e); \
            __leave; \
        } \
    } while(0)

        VMREAD_NR(VMCS_HOST_CR0, Info->HostCr0);
        VMREAD_NR(VMCS_HOST_CR3, Info->HostCr3);
        VMREAD_NR(VMCS_HOST_CR4, Info->HostCr4);
        VMREAD_NR(VMCS_HOST_RSP, Info->HostRsp);
        VMREAD_NR(VMCS_HOST_RIP, Info->HostRip);
        VMREAD_NR(VMCS_HOST_GDTR_BASE, Info->HostGdtrBase);
        VMREAD_NR(VMCS_HOST_IDTR_BASE, Info->HostIdtrBase);

        // 16-bit host selectors
        {
            UINT64 val = 0;
            VMREAD_NR(VMCS_HOST_TR_SELECTOR, val);
            Info->HostTrSelector = (USHORT)(val & 0xFFFF);
        }

        VMREAD_NR(VMCS_GUEST_CR0, Info->GuestCr0);
        VMREAD_NR(VMCS_GUEST_CR3, Info->GuestCr3);
        VMREAD_NR(VMCS_GUEST_CR4, Info->GuestCr4);
        VMREAD_NR(VMCS_GUEST_RIP, Info->GuestRip);
        VMREAD_NR(VMCS_GUEST_RSP, Info->GuestRsp);
        VMREAD_NR(VMCS_GUEST_RFLAGS, Info->GuestRflags);

#undef VMREAD_NR

        Info->DriverStatus = STATUS_SUCCESS;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Info->DriverStatus = STATUS_UNSUCCESSFUL;
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexAllocGuestRegions — Fase 4.5D: allocate guest HLT code
// (1 page) and guest stack (2 pages) in non-paged pool.
// Writes HLT (0xF4) as guest code.
// ============================================================

static NTSTATUS AppexAllocGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_GUEST_REGION_STATE Output)
{
    ULONG procNum = KeGetCurrentProcessorNumber();
    PVOID codeAlloc = NULL, stackAlloc = NULL;

    RtlZeroMemory(Output, sizeof(*Output));

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Output->Status = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    // Free existing allocations first
    if (DevExt->VmxState[procNum].GuestCodeAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].GuestCodeAllocation, 'DCOG');
        DevExt->VmxState[procNum].GuestCodeAllocation = NULL;
    }
    if (DevExt->VmxState[procNum].GuestStackAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].GuestStackAllocation, 'KTSG');
        DevExt->VmxState[procNum].GuestStackAllocation = NULL;
    }

    // Allocate guest code page
    codeAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_GUEST_CODE_SIZE, 'DCOG');
    if (!codeAlloc) {
        Output->Status = STATUS_INSUFFICIENT_RESOURCES;
        return STATUS_SUCCESS;
    }
    *(volatile UCHAR*)codeAlloc = 0xF4;  // HLT
    DevExt->VmxState[procNum].GuestCodeAllocation = codeAlloc;

    // Allocate guest stack
    stackAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_GUEST_STACK_SIZE, 'KTSG');
    if (!stackAlloc) {
        ExFreePoolWithTag(codeAlloc, 'DCOG');
        DevExt->VmxState[procNum].GuestCodeAllocation = NULL;
        Output->Status = STATUS_INSUFFICIENT_RESOURCES;
        return STATUS_SUCCESS;
    }
    DevExt->VmxState[procNum].GuestStackAllocation = stackAlloc;

    Output->GuestCodeBase = (UINT64)codeAlloc;
    Output->GuestCodeRip = (UINT64)codeAlloc;
    Output->GuestStackBase = (UINT64)stackAlloc;
    Output->GuestStackTop = ((UINT64)stackAlloc + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xF;
    Output->CodeSize = APPEX_GUEST_CODE_SIZE;
    Output->StackSize = APPEX_GUEST_STACK_SIZE;
    Output->Status = STATUS_SUCCESS;

    DbgPrint("APPEX: ALLOC_GUEST_REGIONS Proc %lu, code=%p stack=%p\n",
             procNum, codeAlloc, stackAlloc);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexFreeGuestRegions — Free guest regions per processor.
// Safe to call multiple times.
// ============================================================
static NTSTATUS AppexFreeGuestRegions(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG procNum = KeGetCurrentProcessorNumber();

    if (procNum >= APPEX_MAX_PROCESSORS) {
        return STATUS_SUCCESS;
    }

    if (DevExt->VmxState[procNum].GuestCodeAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].GuestCodeAllocation, 'DCOG');
        DevExt->VmxState[procNum].GuestCodeAllocation = NULL;
    }
    if (DevExt->VmxState[procNum].GuestStackAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].GuestStackAllocation, 'KTSG');
        DevExt->VmxState[procNum].GuestStackAllocation = NULL;
    }

    DbgPrint("APPEX: FREE_GUEST_REGIONS Proc %lu\n", procNum);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexGetGuestRegions — Return current guest region state.
// ============================================================
static NTSTATUS AppexGetGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_GUEST_REGION_STATE Output)
{
    ULONG procNum = KeGetCurrentProcessorNumber();

    RtlZeroMemory(Output, sizeof(*Output));

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Output->Status = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    if (DevExt->VmxState[procNum].GuestCodeAllocation &&
        DevExt->VmxState[procNum].GuestStackAllocation) {
        PVOID codeAlloc = DevExt->VmxState[procNum].GuestCodeAllocation;
        PVOID stackAlloc = DevExt->VmxState[procNum].GuestStackAllocation;
        Output->GuestCodeBase = (UINT64)codeAlloc;
        Output->GuestCodeRip = (UINT64)codeAlloc;
        Output->GuestStackBase = (UINT64)stackAlloc;
        Output->GuestStackTop = ((UINT64)stackAlloc + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xF;
        Output->CodeSize = APPEX_GUEST_CODE_SIZE;
        Output->StackSize = APPEX_GUEST_STACK_SIZE;
        Output->Status = STATUS_SUCCESS;
    } else {
        Output->Status = STATUS_SUCCESS;
    }

    return STATUS_SUCCESS;
}

// ============================================================
// AppexAllocateVmcsRegion — Allocate and prepare a VMCS region
// ============================================================
static NTSTATUS AppexAllocateVmcsRegion(APPEX_DEVICE_EXTENSION* DevExt,
                                         ULONG ProcNum,
                                         PVOID* OutAllocation,
                                         PVOID* OutRegion,
                                         UINT64* OutPa)
{
    UNREFERENCED_PARAMETER(DevExt);
    ULONG64 vmxBasic;
    UINT32 revisionId;
    PVOID allocation, region;
    PHYSICAL_ADDRESS pa;

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    revisionId = (UINT32)vmxBasic & 0x7FFFFFFF;

    allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'SMCV');
    if (!allocation) {
        DbgPrint("APPEX: VMCS allocation failed on Proc %lu\n", ProcNum);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    region = (PVOID)(((ULONG_PTR)allocation + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    RtlZeroMemory(region, PAGE_SIZE);
    *(volatile UINT32*)region = revisionId;

    pa = MmGetPhysicalAddress(region);
    *OutAllocation = allocation;
    *OutRegion = region;
    *OutPa = pa.QuadPart;

    DbgPrint("APPEX: VMCS region allocated on Proc %lu, VA=%p PA=%llx\n",
             ProcNum, region, pa.QuadPart);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsLoad — VMCLEAR + VMPTRLD on the processor where
// VMXON is active. Scans all processors for VmxOn == TRUE,
// binds affinity to that target, then executes VMCLEAR/VMPTRLD.
// ============================================================
static NTSTATUS AppexVmcsLoad(APPEX_DEVICE_EXTENSION* DevExt)
{
    KIRQL oldIrql;
    NTSTATUS status;
    PVOID allocation = NULL, region = NULL;
    UINT64 pa = 0;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;

    // Allocate VMCS region first (outside lock, at PASSIVE_LEVEL)
    status = AppexAllocateVmcsRegion(DevExt, 0, &allocation, &region, &pa);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    // Phase 1 — Under lock: find a processor with VmxOn == TRUE,
    // verify no VMCS loaded anywhere, then pin to target.
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn) {
            targetProc = i;
            break;
        }
    }

    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        ExFreePoolWithTag(allocation, 'SMCV');
        DbgPrint("APPEX: VMCS_LOAD failed — VMXON not active on any processor (scanned %lu CPUs)\n",
                 APPEX_MAX_PROCESSORS);
        return STATUS_DEVICE_NOT_READY;
    }

    DbgPrint("APPEX: VMCS_LOAD VmxOn found on Proc %lu\n", targetProc);

    // Check ALL processors — VMCS_LOAD is per-system, not per-CPU
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmcsLoaded) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            ExFreePoolWithTag(allocation, 'SMCV');
            DbgPrint("APPEX: VMCS_LOAD failed — VMCS already loaded on Proc %lu\n", i);
            return STATUS_ALREADY_COMMITTED;
        }
    }

    // Pin thread to the target processor where VMXON is active
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_LOAD on Proc %lu (VMXON CPU)\n", targetProc);

    // Phase 2 — Execute VMCLEAR then VMPTRLD (pinned to targetProc)
    unsigned char vmStatus;
    UINT64 physAddr = pa;
    BOOLEAN vmclearOk = FALSE, vmptrldOk = FALSE;

    __try {
        vmStatus = __vmx_vmclear(&physAddr);
        if (vmStatus == 0) {
            vmclearOk = TRUE;
        } else {
            DbgPrint("APPEX: VMCLEAR failed on Proc %lu (status=%u)\n",
                     targetProc, vmStatus);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: VMCLEAR exception on Proc %lu\n", targetProc);
    }

    if (!vmclearOk) {
        KeRevertToUserAffinityThreadEx(prevAff);
        ExFreePoolWithTag(allocation, 'SMCV');
        return STATUS_UNSUCCESSFUL;
    }

    __try {
        vmStatus = __vmx_vmptrld(&physAddr);
        if (vmStatus == 0) {
            vmptrldOk = TRUE;
        } else {
            DbgPrint("APPEX: VMPTRLD failed on Proc %lu (status=%u)\n",
                     targetProc, vmStatus);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: VMPTRLD exception on Proc %lu\n", targetProc);
    }

    if (!vmptrldOk) {
        // Try to VMCLEAR to clean up
        __try { __vmx_vmclear(&physAddr); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        KeRevertToUserAffinityThreadEx(prevAff);
        ExFreePoolWithTag(allocation, 'SMCV');
        return STATUS_UNSUCCESSFUL;
    }

    // Phase 3 — Store state under lock, then restore affinity
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    DevExt->VmxState[targetProc].VmcsLoaded = TRUE;
    DevExt->VmxState[targetProc].VmcsAllocation = allocation;
    DevExt->VmxState[targetProc].VmcsRegion = region;
    DevExt->VmxState[targetProc].VmcsRegionPa = pa;
    DevExt->VmxState[targetProc].LastError = STATUS_SUCCESS;
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    KeRevertToUserAffinityThreadEx(prevAff);

    DbgPrint("APPEX: VMCS_LOAD success on Proc %lu\n", targetProc);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsUnload — VMCLEAR and free VMCS region
// Finds the processor where VmcsLoaded == TRUE, binds affinity,
// executes VMCLEAR on that logical processor, and only clears
// state + frees memory on success. Preserves state on failure.
// ============================================================
static NTSTATUS AppexVmcsUnload(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    KIRQL oldIrql;
    PVOID allocation = NULL;
    UINT64 pa = 0;
    ULONG_PTR prevAff = 0;
    BOOLEAN vmclearOk = FALSE;

    // Phase 1 — Under lock: find processor with VmcsLoaded, cache
    // allocation + PA, and pin to that processor with affinity.
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            allocation = DevExt->VmxState[i].VmcsAllocation;
            pa = DevExt->VmxState[i].VmcsRegionPa;
            break;
        }
    }

    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        DbgPrint("APPEX: VMCS_UNLOAD failed — no VMCS loaded on any processor\n");
        return STATUS_NOT_FOUND;
    }

    // Pin thread to target processor while still under lock.
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_UNLOAD on Proc %lu\n", targetProc);

    // Phase 2 — Execute VMCLEAR on the pinned processor
    __try {
        UINT64 physAddr = pa;
        unsigned char st = __vmx_vmclear(&physAddr);
        if (st == 0) {
            vmclearOk = TRUE;
        } else {
            DbgPrint("APPEX: VMCLEAR failed on Proc %lu (status=%u)\n",
                     targetProc, st);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: VMCLEAR exception on Proc %lu\n", targetProc);
    }

    // Phase 3 — Under lock: update state based on VMCLEAR result
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    if (vmclearOk) {
        // VMCLEAR succeeded — clear VMCS state; VMXON state is PRESERVED
        BOOLEAN vmxStillOn = DevExt->VmxState[targetProc].VmxOn;
        DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        DevExt->VmxState[targetProc].VmcsAllocation = NULL;
        DevExt->VmxState[targetProc].VmcsRegion = NULL;
        DevExt->VmxState[targetProc].VmcsRegionPa = 0;
        DevExt->VmxState[targetProc].LastError = STATUS_SUCCESS;

        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        // Restore original affinity
        KeRevertToUserAffinityThreadEx(prevAff);

        if (allocation) {
            ExFreePoolWithTag(allocation, 'SMCV');
        }

        DbgPrint("APPEX: VMCS_UNLOAD success on Proc %lu (VmxOn=%s preserved)\n",
                 targetProc, vmxStillOn ? "YES" : "NO");
        return STATUS_SUCCESS;
    }

    // VMCLEAR FAILED — preserve state, do NOT free memory, keep
    // LastError for GET_VMCS_STATE to report.
    DevExt->VmxState[targetProc].LastError = STATUS_UNSUCCESSFUL;

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    // Restore original affinity even on failure
    KeRevertToUserAffinityThreadEx(prevAff);

    DbgPrint("APPEX: CRITICAL — VMCLEAR failed on Proc %lu, "
             "state preserved, memory NOT freed\n", targetProc);
    return STATUS_UNSUCCESSFUL;
}

// ============================================================
// AppexGetVmcsState — Return VMCS status (scans all processors)
// Uses spin lock to read state atomically.
// ============================================================
static NTSTATUS AppexGetVmcsState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_VMCS_STATUS Output)
{
    KIRQL oldIrql;

    RtlZeroMemory(Output, sizeof(APPEX_VMCS_STATUS));
    Output->LastError = STATUS_SUCCESS;

    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    // Scan all processors for VMCS state
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmcsLoaded) {
            Output->VmcsLoaded = TRUE;
            Output->ProcessorNumber = i;
            Output->VmcsRegionPa = DevExt->VmxState[i].VmcsRegionPa;
            Output->LastError = DevExt->VmxState[i].LastError;
            break;
        }
    }

    if (!Output->VmcsLoaded) {
        ULONG procNum = KeGetCurrentProcessorNumber();
        if (procNum < APPEX_MAX_PROCESSORS) {
            Output->LastError = DevExt->VmxState[procNum].LastError;
        }
        Output->ProcessorNumber = procNum;
    }

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsWriteField — Safe single-field VMWRITE + VMREAD verify
// Scans all processors for VmxOn+VmcsLoaded, binds affinity,
// executes VMWRITE + VMREAD, restores affinity.
// ============================================================
static NTSTATUS AppexVmcsWriteField(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_VMCS_FIELD_RW Access)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;
    unsigned char st;

    Access->Readback = 0;
    Access->VmInstructionError = 0;

    // Scan under lock for processor with VMXON + VMCS loaded
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Access->Status = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    // Pin while still under lock
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_WRITE_FIELD on Proc %lu, Field=0x%llX, Value=0x%llX\n",
             targetProc, Access->Field, Access->Value);

    __try {
        st = __vmx_vmwrite(Access->Field, Access->Value);
        if (st != 0) {
            UINT64 errVal = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errVal);
            Access->VmInstructionError = (UINT32)errVal;
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMWRITE failed, instr_err=%u\n", (UINT32)errVal);
            __leave;
        }

        st = __vmx_vmread(Access->Field, &Access->Readback);
        if (st != 0) {
            UINT64 errVal = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errVal);
            Access->VmInstructionError = (UINT32)errVal;
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMREAD verify failed, instr_err=%u\n", (UINT32)errVal);
            __leave;
        }

        if (Access->Readback != Access->Value) {
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMWRITE verify mismatch: wrote 0x%llX, read 0x%llX\n",
                     Access->Value, Access->Readback);
            __leave;
        }

        Access->Status = STATUS_SUCCESS;
        DbgPrint("APPEX: VMCS_WRITE_FIELD success on Proc %lu\n", targetProc);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Access->Status = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: VMCS_WRITE_FIELD exception on Proc %lu\n", targetProc);
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsReadField — Safe single-field VMREAD
// Scans for VMXON+VmcsLoaded, binds affinity, reads, restores.
// Stores result in Readback (not Value).
// ============================================================
static NTSTATUS AppexVmcsReadField(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_FIELD_RW Access)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;
    unsigned char st;

    Access->Readback = 0;
    Access->VmInstructionError = 0;

    // Scan under lock for processor with VMXON + VMCS loaded
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Access->Value = 0;
        Access->Status = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    // Pin while still under lock
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_READ_FIELD on Proc %lu, Field=0x%llX\n",
             targetProc, Access->Field);

    __try {
        st = __vmx_vmread(Access->Field, &Access->Readback);
        if (st != 0) {
            UINT64 errVal = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errVal);
            Access->VmInstructionError = (UINT32)errVal;
            Access->Value = 0;
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMREAD failed, instr_err=%u\n", (UINT32)errVal);
            __leave;
        }

        Access->Value = Access->Readback;
        Access->Status = STATUS_SUCCESS;
        DbgPrint("APPEX: VMCS_READ_FIELD success on Proc %lu\n", targetProc);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Access->Value = 0;
        Access->Status = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: VMCS_READ_FIELD exception on Proc %lu\n", targetProc);
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexCleanupAllVmx — Safe cleanup during driver unload
// For each active processor: VMCLEAR → free VMCS → VMXOFF → free VMXON
// ============================================================
static VOID AppexCleanupAllVmx(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG i;
    ULONG cleanedCount = 0;
    ULONG failedCount = 0;
    KIRQL oldIrql;

    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        PVOID vmxonAlloc = NULL;
        PVOID vmcsAlloc = NULL;
        UINT64 vmcsPa = 0;
        BOOLEAN haveVmcs = FALSE, haveVmxon = FALSE;

        // Cache both allocations under lock
        KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
        if (DevExt->VmxState[i].VmxOn) {
            haveVmxon = TRUE;
            vmxonAlloc = DevExt->VmxState[i].Allocation;
        }
        if (DevExt->VmxState[i].VmcsLoaded) {
            haveVmcs = TRUE;
            vmcsAlloc = DevExt->VmxState[i].VmcsAllocation;
            vmcsPa = DevExt->VmxState[i].VmcsRegionPa;
        }
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        if (!haveVmxon && !haveVmcs) {
            continue;
        }

        // Bind to this processor
        ULONG_PTR prevAff = KeSetSystemAffinityThreadEx(
            (KAFFINITY)(1ULL << i));

        // Step 1: VMCLEAR VMCS region if loaded
        BOOLEAN vmclearOk = FALSE;
        if (haveVmcs && vmcsPa != 0) {
            __try {
                UINT64 pa = vmcsPa;
                unsigned char st = __vmx_vmclear(&pa);
                if (st == 0) {
                    vmclearOk = TRUE;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }

        // Step 2: Free VMCS memory (only if VMCLEAR succeeded or no VMCS loaded)
        if (haveVmcs && vmclearOk && vmcsAlloc) {
            ExFreePoolWithTag(vmcsAlloc, 'SMCV');
        }

        // Step 3: VMXOFF
        BOOLEAN vmxoffOk = FALSE;
        if (haveVmxon) {
            __try {
                __vmx_off();
                __writecr4(__readcr4() & ~CR4_VMXE);
                vmxoffOk = TRUE;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                __writecr4(__readcr4() & ~CR4_VMXE);
            }
        }

        // Step 4: Free host stack + guest regions (always, independent of VMX)
        {
            PVOID hsAlloc = NULL, gcAlloc = NULL, gsAlloc = NULL;
            KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
            hsAlloc = DevExt->VmxState[i].HostStackAllocation;
            DevExt->VmxState[i].HostStackAllocation = NULL;
            gcAlloc = DevExt->VmxState[i].GuestCodeAllocation;
            DevExt->VmxState[i].GuestCodeAllocation = NULL;
            gsAlloc = DevExt->VmxState[i].GuestStackAllocation;
            DevExt->VmxState[i].GuestStackAllocation = NULL;
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            if (hsAlloc) ExFreePoolWithTag(hsAlloc, 'KCAH');
            if (gcAlloc) ExFreePoolWithTag(gcAlloc, 'DCOG');
            if (gsAlloc) ExFreePoolWithTag(gsAlloc, 'KTSG');
        }

        KeRevertToUserAffinityThreadEx(prevAff);

        // Step 5: Free VMXON memory (only if VMXOFF succeeded)
        if (haveVmxon && vmxoffOk && vmxonAlloc) {
            ExFreePoolWithTag(vmxonAlloc, 'XMVX');
        }

        // Update state under lock
        KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

        if (haveVmcs && vmclearOk) {
            DevExt->VmxState[i].VmcsLoaded = FALSE;
            DevExt->VmxState[i].VmcsAllocation = NULL;
            DevExt->VmxState[i].VmcsRegion = NULL;
            DevExt->VmxState[i].VmcsRegionPa = 0;
        } else if (haveVmcs && !vmclearOk) {
            DevExt->VmxState[i].LastError = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCLEAR failed during unload on Proc %lu, "
                     "state preserved\n", i);
        }

        if (haveVmxon) {
            if (vmxoffOk) {
                DevExt->VmxState[i].VmxOn = FALSE;
                DevExt->VmxState[i].Allocation = NULL;
                DevExt->VmxState[i].VmxonRegion = NULL;
                DevExt->VmxState[i].VmxonRegionPa = 0;
            } else {
                DevExt->VmxState[i].LastError = STATUS_UNSUCCESSFUL;
                DevExt->VmxState[i].CleanupFailed++;
            }
        }

        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        if (vmxoffOk) { cleanedCount++; }
        else { failedCount++; }
    }

    if (cleanedCount > 0) {
        DbgPrint("APPEX: VMX cleanup complete — %lu processor(s) cleaned\n",
                 cleanedCount);
    }
    if (failedCount > 0) {
        DbgPrint("APPEX: CRITICAL — %lu processor(s) still in VMX root "
                 "operation after unload!\n", failedCount);
    }
}

NTSTATUS AppexCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PIO_STACK_LOCATION irpSp;
    NTSTATUS status = STATUS_SUCCESS;

    devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    irpSp = IoGetCurrentIrpStackLocation(Irp);

    if (irpSp->MajorFunction == IRP_MJ_CREATE) {
        InterlockedIncrement(&devExt->OpenCount);
        DbgPrint("APPEX: Device opened (count=%ld)\n", devExt->OpenCount);
    } else {
        InterlockedDecrement(&devExt->OpenCount);
        DbgPrint("APPEX: Device closed (count=%ld)\n", devExt->OpenCount);
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

NTSTATUS AppexDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PIO_STACK_LOCATION irpSp;
    NTSTATUS status = STATUS_SUCCESS;
    ULONG bytesReturned = 0;

    devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    irpSp = IoGetCurrentIrpStackLocation(Irp);

    ULONG ioctlCode = irpSp->Parameters.DeviceIoControl.IoControlCode;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG inputLength = irpSp->Parameters.DeviceIoControl.InputBufferLength;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG outputLength = irpSp->Parameters.DeviceIoControl.OutputBufferLength;

    switch (ioctlCode) {

        case IOCTL_APPEX_PING:
        {
            if (inputLength < sizeof(APPEX_PING_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            PAPPEX_PING_INPUT pingInput = (PAPPEX_PING_INPUT)inputBuffer;
            if (pingInput->Magic != 0x41505045) {
                status = STATUS_INVALID_PARAMETER;
                break;
            }

            if (outputLength >= sizeof(APPEX_PING_OUTPUT)) {
                PAPPEX_PING_OUTPUT pingOutput = (PAPPEX_PING_OUTPUT)outputBuffer;
                pingOutput->Magic = 0x41505045;
                pingOutput->DriverStatus = STATUS_SUCCESS;
                KeQuerySystemTime(&pingOutput->Timestamp);
                pingOutput->ProcessId = PsGetCurrentProcessId();
                pingOutput->ThreadId = PsGetCurrentThreadId();
                bytesReturned = sizeof(APPEX_PING_OUTPUT);

                DbgPrint("APPEX: PING from PID=%p, TID=%p\n",
                         pingOutput->ProcessId, pingOutput->ThreadId);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
        }

        case IOCTL_APPEX_GET_VERSION:
        {
            if (outputLength >= sizeof(APPEX_DRIVER_VERSION)) {
                RtlCopyMemory(outputBuffer, &devExt->DriverVersion,
                              sizeof(APPEX_DRIVER_VERSION));
                bytesReturned = sizeof(APPEX_DRIVER_VERSION);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
        }

        case IOCTL_APPEX_GET_CAPABILITIES:
        {
            if (outputLength >= sizeof(APPEX_CPU_CAPABILITIES)) {
                RtlCopyMemory(outputBuffer, &devExt->CpuCaps,
                              sizeof(APPEX_CPU_CAPABILITIES));
                bytesReturned = sizeof(APPEX_CPU_CAPABILITIES);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
        }

        case IOCTL_APPEX_VMXON:
        {
            NTSTATUS vmxStatus;
            if (outputLength < sizeof(NTSTATUS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            vmxStatus = AppexVmxOn(devExt);
            *(NTSTATUS*)outputBuffer = vmxStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_VMXOFF:
        {
            NTSTATUS vmxStatus;
            if (outputLength < sizeof(NTSTATUS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            vmxStatus = AppexVmxOff(devExt);
            *(NTSTATUS*)outputBuffer = vmxStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_GET_VMX_STATE:
        {
            if (outputLength < sizeof(APPEX_VMX_STATUS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMX_STATUS));
            status = AppexGetVmxState(devExt, (PAPPEX_VMX_STATUS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMX_STATUS);
            break;
        }

        case IOCTL_APPEX_VMCS_LOAD:
        {
            NTSTATUS vmcsStatus;
            if (outputLength < sizeof(NTSTATUS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            vmcsStatus = AppexVmcsLoad(devExt);
            *(NTSTATUS*)outputBuffer = vmcsStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_VMCS_UNLOAD:
        {
            NTSTATUS vmcsStatus;
            if (outputLength < sizeof(NTSTATUS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            vmcsStatus = AppexVmcsUnload(devExt);
            *(NTSTATUS*)outputBuffer = vmcsStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_GET_VMCS_STATE:
        {
            if (outputLength < sizeof(APPEX_VMCS_STATUS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_STATUS));
            status = AppexGetVmcsState(devExt, (PAPPEX_VMCS_STATUS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_STATUS);
            break;
        }

        case IOCTL_APPEX_VMCS_WRITE_FIELD:
        {
            if (inputLength < sizeof(APPEX_VMCS_FIELD_RW)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_VMCS_FIELD_RW)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
            status = AppexVmcsWriteField(devExt,
                (PAPPEX_VMCS_FIELD_RW)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_FIELD_RW);
            break;
        }

        case IOCTL_APPEX_VMCS_READ_FIELD:
        {
            if (inputLength < sizeof(APPEX_VMCS_FIELD_RW)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_VMCS_FIELD_RW)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
            status = AppexVmcsReadField(devExt,
                (PAPPEX_VMCS_FIELD_RW)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_FIELD_RW);
            break;
        }

        case IOCTL_APPEX_VMCS_SETUP_CONTROLS:
        {
            if (inputLength < sizeof(APPEX_VMCS_CONTROLS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_VMCS_CONTROLS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_CONTROLS));
            status = AppexVmcsSetupControls(devExt,
                (PAPPEX_VMCS_CONTROLS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_CONTROLS);
            break;
        }

        case IOCTL_APPEX_GET_VMCS_CONTROLS:
        {
            if (outputLength < sizeof(APPEX_VMCS_CONTROLS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_CONTROLS));
            status = AppexGetVmcsControls(devExt,
                (PAPPEX_VMCS_CONTROLS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_CONTROLS);
            break;
        }

        case IOCTL_APPEX_VMCS_STATE_TEST:
        {
            if (inputLength < sizeof(APPEX_VMCS_STATE_TEST)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_VMCS_STATE_TEST)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_STATE_TEST));
            status = AppexVmcsStateTest(devExt,
                (PAPPEX_VMCS_STATE_TEST)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_STATE_TEST);
            break;
        }

        case IOCTL_APPEX_GET_CPU_TABLE_STATE:
        {
            if (outputLength < sizeof(APPEX_CPU_TABLE_STATE)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_CPU_TABLE_STATE));
            status = AppexGetCpuTableState(devExt,
                (PAPPEX_CPU_TABLE_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_CPU_TABLE_STATE);
            break;
        }

        case IOCTL_APPEX_ALLOC_HOST_STACK:
        {
            if (outputLength < sizeof(APPEX_HOST_STACK_STATE)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STACK_STATE));
            status = AppexAllocHostStack(devExt,
                (PAPPEX_HOST_STACK_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_HOST_STACK_STATE);
            break;
        }

        case IOCTL_APPEX_FREE_HOST_STACK:
        {
            status = AppexFreeHostStack(devExt);
            bytesReturned = 0;
            break;
        }

        case IOCTL_APPEX_GET_HOST_STACK_STATE:
        {
            if (outputLength < sizeof(APPEX_HOST_STACK_STATE)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STACK_STATE));
            status = AppexGetHostStackState(devExt,
                (PAPPEX_HOST_STACK_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_HOST_STACK_STATE);
            break;
        }

        case IOCTL_APPEX_SETUP_REAL_STATE:
        {
            if (outputLength < sizeof(APPEX_REAL_STATE_INFO)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_REAL_STATE_INFO));
            status = AppexVmcsSetupRealState(devExt,
                (PAPPEX_REAL_STATE_INFO)outputBuffer);
            bytesReturned = sizeof(APPEX_REAL_STATE_INFO);
            break;
        }

        case IOCTL_APPEX_GET_REAL_STATE:
        {
            if (outputLength < sizeof(APPEX_REAL_STATE_INFO)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_REAL_STATE_INFO));
            status = AppexGetRealState(devExt,
                (PAPPEX_REAL_STATE_INFO)outputBuffer);
            bytesReturned = sizeof(APPEX_REAL_STATE_INFO);
            break;
        }

        case IOCTL_APPEX_ALLOC_GUEST_REGIONS:
        {
            if (outputLength < sizeof(APPEX_GUEST_REGION_STATE)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_REGION_STATE));
            status = AppexAllocGuestRegions(devExt,
                (PAPPEX_GUEST_REGION_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_GUEST_REGION_STATE);
            break;
        }

        case IOCTL_APPEX_FREE_GUEST_REGIONS:
        {
            status = AppexFreeGuestRegions(devExt);
            bytesReturned = 0;
            break;
        }

        case IOCTL_APPEX_GET_GUEST_REGIONS:
        {
            if (outputLength < sizeof(APPEX_GUEST_REGION_STATE)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_REGION_STATE));
            status = AppexGetGuestRegions(devExt,
                (PAPPEX_GUEST_REGION_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_GUEST_REGION_STATE);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST:
        {
            if (outputLength < sizeof(APPEX_VMLAUNCH_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            status = AppexVmLaunchTest(devExt,
                (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        default:
            status = STATUS_INVALID_DEVICE_REQUEST;
            break;
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = bytesReturned;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}
