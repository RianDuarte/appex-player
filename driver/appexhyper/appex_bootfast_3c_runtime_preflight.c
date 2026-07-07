#include "inc/appex_bootfast_3c_runtime_preflight.h"

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
#include <intrin.h>

#define APPEX_3C_MSR_IA32_PAT 0x00000277U
#define APPEX_3C_MSR_IA32_EFER 0xC0000080U
#define APPEX_3C_MSR_VMX_BASIC 0x00000480U
#define APPEX_3C_MSR_VMX_PINBASED_CTLS 0x00000481U
#define APPEX_3C_MSR_VMX_PROCBASED_CTLS 0x00000482U
#define APPEX_3C_MSR_VMX_EXIT_CTLS 0x00000483U
#define APPEX_3C_MSR_VMX_ENTRY_CTLS 0x00000484U
#define APPEX_3C_MSR_VMX_CR0_FIXED0 0x00000486U
#define APPEX_3C_MSR_VMX_CR0_FIXED1 0x00000487U
#define APPEX_3C_MSR_VMX_CR4_FIXED0 0x00000488U
#define APPEX_3C_MSR_VMX_CR4_FIXED1 0x00000489U
#define APPEX_3C_MSR_VMX_PROCBASED_CTLS2 0x0000048BU
#define APPEX_3C_MSR_VMX_TRUE_PINBASED_CTLS 0x0000048DU
#define APPEX_3C_MSR_VMX_TRUE_PROCBASED_CTLS 0x0000048EU
#define APPEX_3C_MSR_VMX_TRUE_EXIT_CTLS 0x0000048FU
#define APPEX_3C_MSR_VMX_TRUE_ENTRY_CTLS 0x00000490U

#define APPEX_3C_CR0_PE 0x00000001ULL
#define APPEX_3C_CR0_NE 0x00000020ULL
#define APPEX_3C_CR0_PG 0x80000000ULL
#define APPEX_3C_CR4_PAE 0x00000020ULL
#define APPEX_3C_PROCBASED_ACTIVATE_SECONDARY 0x80000000U
#define APPEX_3C_SECONDARY_UNRESTRICTED_GUEST 0x00000080U
#define APPEX_3C_STANDARD_PAT 0x0007040600070406ULL

volatile LONG g_Bootfast3cAllowRuntimePreflight = 0;
volatile LONG g_Bootfast3cHardBlockRuntimePreflight = 1;

C_ASSERT(sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_SIZE);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GateInitial) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_INITIAL);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, HostCr0) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_HOST_CR0);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GuestCr0Desired) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GUEST_CR0_DESIRED);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, Plan3cBuilt) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_PLAN3C_BUILT);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, VmlaunchAttempted) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_VMLAUNCH_ATTEMPTED);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, CleanupCompleted) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_CLEANUP_COMPLETED);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GateFinal) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_FINAL);
C_ASSERT(FIELD_OFFSET(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, Status) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_STATUS);

static APPEX_U64
AppexBootfast3cAdjustFixedBits(
    _In_ APPEX_U64 Desired,
    _In_ APPEX_U64 Fixed0,
    _In_ APPEX_U64 Fixed1
)
{
    return (Desired | Fixed0) & Fixed1;
}

static APPEX_U32
AppexBootfast3cFixedBitsOk(
    _In_ APPEX_U64 Value,
    _In_ APPEX_U64 Fixed0,
    _In_ APPEX_U64 Fixed1
)
{
    return (((Value & Fixed0) == Fixed0) && ((Value & ~Fixed1) == 0)) ? 1U : 0U;
}

static APPEX_U32
AppexBootfast3cControlFeasible(
    _In_ APPEX_U32 Desired,
    _In_ APPEX_U64 ControlMsr
)
{
    APPEX_U32 allowed0 = (APPEX_U32)(ControlMsr & 0xFFFFFFFFULL);
    APPEX_U32 allowed1 = (APPEX_U32)((ControlMsr >> 32) & 0xFFFFFFFFULL);
    APPEX_U32 adjusted = (Desired & allowed1) | allowed0;

    return (((adjusted & allowed0) == allowed0) && ((adjusted & ~allowed1) == 0)) ? 1U : 0U;
}

static NTSTATUS
AppexBootfast3cReadMsr(
    _In_ APPEX_U32 Msr,
    _Out_ APPEX_U64* Value
)
{
    if (Value == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    __try {
        *Value = __readmsr(Msr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *Value = 0;
        return GetExceptionCode();
    }

    return STATUS_SUCCESS;
}

static VOID
AppexBootfast3cInitializeResult(
    _Out_ APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* Result
)
{
    RtlZeroMemory(Result, sizeof(*Result));
    Result->Version = APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION;
    Result->Size = (APPEX_U32)sizeof(*Result);
    Result->GateInitial = (APPEX_U32)g_Bootfast3cAllowRuntimePreflight;
    Result->HardBlockInitial = (APPEX_U32)g_Bootfast3cHardBlockRuntimePreflight;
    Result->VmlaunchAttempted = 0;
    Result->VmresumeAttempted = 0;
    Result->VmreadAttempted = 0;
    Result->ExpectedStructSizeKernel = (APPEX_U32)sizeof(*Result);
    Result->AbiLayoutOk = (sizeof(*Result) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_SIZE) ? 1U : 0U;
}

static VOID
AppexBootfast3cFinalizeResult(
    _Inout_ APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* Result,
    _In_ NTSTATUS Status,
    _In_ APPEX_U32 AbortReason
)
{
    Result->CleanupStarted = 1;
    Result->CleanupCompleted = 1;
    Result->ResourcesFreed = 1;
    Result->GateFinal = 0;
    Result->HardBlockFinal = 1;
    Result->Status = (APPEX_NTSTATUS_COMPAT)Status;
    Result->AbortReason = AbortReason;

    InterlockedExchange((volatile LONG*)&g_Bootfast3cAllowRuntimePreflight, 0);
    InterlockedExchange((volatile LONG*)&g_Bootfast3cHardBlockRuntimePreflight, 1);
}

static NTSTATUS
AppexBootfast3cCollectRealPreflight(
    _Inout_ APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* Result
)
{
    NTSTATUS status;
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan;
    APPEX_U64 controlMsr;
    APPEX_U64 msrValue;

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        return STATUS_INVALID_DEVICE_STATE;
    }

    Result->PassiveLevelObserved = 1;

    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_BASIC, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->MsrVmxBasic = msrValue;
    Result->VmxBasicValid = ((Result->MsrVmxBasic & 0xFFFFFFFFULL) != 0) ? 1U : 0U;
    Result->TrueControlsAvailable = ((Result->MsrVmxBasic & (1ULL << 55)) != 0) ? 1U : 0U;

    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_PINBASED_CTLS, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->MsrVmxPinbasedCtls = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_PROCBASED_CTLS, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->MsrVmxProcbasedCtls = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_EXIT_CTLS, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->MsrVmxExitCtls = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_ENTRY_CTLS, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->MsrVmxEntryCtls = msrValue;

    if (Result->TrueControlsAvailable != 0) {
        status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_TRUE_PINBASED_CTLS, &msrValue);
        if (!NT_SUCCESS(status)) return status;
        Result->MsrVmxTruePinbasedCtls = msrValue;
        status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_TRUE_PROCBASED_CTLS, &msrValue);
        if (!NT_SUCCESS(status)) return status;
        Result->MsrVmxTrueProcbasedCtls = msrValue;
        status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_TRUE_EXIT_CTLS, &msrValue);
        if (!NT_SUCCESS(status)) return status;
        Result->MsrVmxTrueExitCtls = msrValue;
        status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_TRUE_ENTRY_CTLS, &msrValue);
        if (!NT_SUCCESS(status)) return status;
        Result->MsrVmxTrueEntryCtls = msrValue;
    }

    controlMsr = (Result->TrueControlsAvailable != 0) ?
        Result->MsrVmxTrueProcbasedCtls : Result->MsrVmxProcbasedCtls;
    Result->SecondaryControlsAvailable =
        (((APPEX_U32)(controlMsr >> 32) & APPEX_3C_PROCBASED_ACTIVATE_SECONDARY) != 0) ? 1U : 0U;
    if (Result->SecondaryControlsAvailable != 0) {
        status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_PROCBASED_CTLS2, &msrValue);
        if (!NT_SUCCESS(status)) return status;
        Result->MsrVmxProcbasedCtls2 = msrValue;
        Result->UnrestrictedGuestAvailable =
            (((APPEX_U32)(Result->MsrVmxProcbasedCtls2 >> 32) & APPEX_3C_SECONDARY_UNRESTRICTED_GUEST) != 0) ? 1U : 0U;
    }

    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_CR0_FIXED0, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->Cr0Fixed0 = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_CR0_FIXED1, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->Cr0Fixed1 = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_CR4_FIXED0, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->Cr4Fixed0 = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_VMX_CR4_FIXED1, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->Cr4Fixed1 = msrValue;

    Result->HostCr0 = __readcr0();
    Result->HostCr3 = __readcr3();
    Result->HostCr4 = __readcr4();
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_IA32_EFER, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->HostEfer = msrValue;
    status = AppexBootfast3cReadMsr(APPEX_3C_MSR_IA32_PAT, &msrValue);
    if (!NT_SUCCESS(status)) return status;
    Result->HostPat = msrValue;

    Result->GuestCr0Desired = APPEX_3C_CR0_PE | APPEX_3C_CR0_NE | APPEX_3C_CR0_PG;
    Result->GuestCr0Final = AppexBootfast3cAdjustFixedBits(Result->GuestCr0Desired, Result->Cr0Fixed0, Result->Cr0Fixed1);
    Result->GuestCr3Final = 0x00100000ULL;
    Result->GuestCr4Desired = APPEX_3C_CR4_PAE;
    Result->GuestCr4Final = AppexBootfast3cAdjustFixedBits(Result->GuestCr4Desired, Result->Cr4Fixed0, Result->Cr4Fixed1);
    Result->GuestEferFinal = 0;
    Result->GuestPatFinal = APPEX_3C_STANDARD_PAT;

    Result->GuestCr0FixedOk = AppexBootfast3cFixedBitsOk(Result->GuestCr0Final, Result->Cr0Fixed0, Result->Cr0Fixed1);
    Result->GuestCr4FixedOk = AppexBootfast3cFixedBitsOk(Result->GuestCr4Final, Result->Cr4Fixed0, Result->Cr4Fixed1);
    Result->GuestProtectedPagingOk =
        ((Result->GuestCr0Final & APPEX_3C_CR0_PE) != 0 &&
         (Result->GuestCr0Final & APPEX_3C_CR0_NE) != 0 &&
         (Result->GuestCr0Final & APPEX_3C_CR0_PG) != 0 &&
         (Result->GuestCr4Final & APPEX_3C_CR4_PAE) != 0 &&
         Result->GuestCr3Final != 0 &&
         Result->GuestEferFinal == 0) ? 1U : 0U;

    if (Result->GuestCr0FixedOk != 1 || Result->GuestCr4FixedOk != 1 ||
        Result->GuestProtectedPagingOk != 1) {
        return STATUS_INVALID_DEVICE_STATE;
    }

    if (AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan) != 0) {
        return STATUS_INVALID_DEVICE_STATE;
    }
    Result->Plan3cBuilt = 1;
    plan.GuestCr0 = Result->GuestCr0Final;
    plan.GuestCr3 = Result->GuestCr3Final;
    plan.GuestCr4 = Result->GuestCr4Final;
    plan.GuestEfer = Result->GuestEferFinal;
    plan.HostCr0 = Result->HostCr0;
    plan.HostCr3 = Result->HostCr3;
    plan.HostCr4 = Result->HostCr4;
    plan.HostEfer = Result->HostEfer;

    if (AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0 ||
        AppexBootfast3cAuditAgainstKnownGoodReferences(&plan) != 0) {
        return STATUS_INVALID_DEVICE_STATE;
    }

    Result->Plan3cValid = 1;
    Result->Plan3cFieldCount = plan.FieldCount;
    Result->Plan3cGuestFields = plan.GuestFieldCount;
    Result->Plan3cHostFields = plan.HostFieldCount;
    Result->Plan3cControlFields = plan.ControlFieldCount;
    Result->GuestSegmentsPlanOk = (plan.SegmentStateOk == 1 && plan.DescriptorTablesOk == 1) ? 1U : 0U;
    Result->GuestTssPlanOk = (plan.SegmentStateOk == 1) ? 1U : 0U;

    Result->GuestControlsPlanOk =
        AppexBootfast3cControlFeasible(0, Result->TrueControlsAvailable ? Result->MsrVmxTruePinbasedCtls : Result->MsrVmxPinbasedCtls) &&
        AppexBootfast3cControlFeasible(0x80U, controlMsr) &&
        AppexBootfast3cControlFeasible(0, Result->TrueControlsAvailable ? Result->MsrVmxTrueExitCtls : Result->MsrVmxExitCtls) &&
        AppexBootfast3cControlFeasible(0, Result->TrueControlsAvailable ? Result->MsrVmxTrueEntryCtls : Result->MsrVmxEntryCtls);

    return (Result->GuestControlsPlanOk == 1) ? STATUS_SUCCESS : STATUS_INVALID_DEVICE_STATE;
}

NTSTATUS
AppexBootfast3cRuntimePreflightHandleIoctl(
    _In_opt_ const APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT* Input,
    _In_ APPEX_U32 InputLength,
    _Out_ APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* Result
)
{
    NTSTATUS status;
    APPEX_U32 abortReason;
    ULONG_PTR previousAffinity;
    APPEX_U32 enabledOnce;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    AppexBootfast3cInitializeResult(Result);

    enabledOnce =
        (Input != NULL &&
         InputLength >= sizeof(*Input) &&
         Input->Version == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_VERSION &&
         Input->Size == sizeof(*Input) &&
         Input->Magic == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT_MAGIC &&
         Input->AckMagic == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_ACK_MAGIC &&
         Input->EnableOnce == 1 &&
         Input->AcknowledgeRisk == 1 &&
         Input->RequireNoVmlaunch == 1 &&
         Input->RequireNoVmresume == 1 &&
         Input->RequireNoVmread == 1) ? 1U : 0U;

    if (enabledOnce == 0) {
        AppexBootfast3cFinalizeResult(Result, STATUS_ACCESS_DENIED, APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_BLOCKED);
        return STATUS_SUCCESS;
    }

    InterlockedExchange((volatile LONG*)&g_Bootfast3cAllowRuntimePreflight, 1);
    InterlockedExchange((volatile LONG*)&g_Bootfast3cHardBlockRuntimePreflight, 0);

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        AppexBootfast3cFinalizeResult(Result, STATUS_INVALID_DEVICE_STATE, APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_NOT_PASSIVE);
        return STATUS_SUCCESS;
    }

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Result->CpuIndex = KeGetCurrentProcessorNumber();
    Result->AffinityPinned = (Result->CpuIndex == 0) ? 1U : 0U;
    if (Result->AffinityPinned != 1) {
        KeRevertToUserAffinityThreadEx(previousAffinity);
        AppexBootfast3cFinalizeResult(Result, STATUS_INVALID_DEVICE_STATE, APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_AFFINITY);
        return STATUS_SUCCESS;
    }

    status = AppexBootfast3cCollectRealPreflight(Result);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    if (!NT_SUCCESS(status)) {
        abortReason = (Result->Plan3cBuilt == 0) ? APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_PLAN :
            ((Result->GuestControlsPlanOk == 0) ? APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_CONTROLS :
             APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_FIXED_BITS);
        AppexBootfast3cFinalizeResult(Result, status, abortReason);
        return STATUS_SUCCESS;
    }

    AppexBootfast3cFinalizeResult(Result, STATUS_SUCCESS, APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_NONE);
    return STATUS_SUCCESS;
}
#endif
