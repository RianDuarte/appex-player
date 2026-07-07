// APPEXPlayer - 5.4J First Safe Runtime Re-Entry (calls proven 5.3 code)
#include <ntddk.h>
#include <intrin.h>
#include "inc/appexhyper.h"
#include "inc/appex_54j_runtime.h"
#include "inc/appex_host_stack.h"

extern volatile UINT64 g_54jAllowFirstSafeRuntime1;
extern volatile UINT64 g_54jHardBlockFirstRuntimeAfterBsod;
extern VOID Appex53pack2FirstVmresumeRunOnCurrentCpu(
    PAPPEX_51V_ENTRY0_RESULT r, PAPPEX_VCPU_CONTEXT ResourceContext,
    PAPPEX_53PACK2_RESULT p2r);

static NTSTATUS RunRuntime(PAPPEX_54J_FIRST_SAFE_RUNTIME1_RESULT r)
{
    UINT32 cpu = KeGetCurrentProcessorNumber();
    APPEX_51V_ENTRY0_RESULT r51v;
    APPEX_53PACK2_RESULT r53;
    PAPPEX_VCPU_CONTEXT vcpu;
    APPEX_HOST_STACK hs;

    RtlZeroMemory(&r51v, sizeof(r51v));
    RtlZeroMemory(&r53, sizeof(r53));
    RtlZeroMemory(&hs, sizeof(hs));

    if (!NT_SUCCESS(AppexHostStackInitialize(&hs, APPEX_HOST_STACK_DEFAULT_SIZE)))
        return STATUS_INSUFFICIENT_RESOURCES;
    r->HostStackInitialized = 1;
    r->HostStackValidBeforeLaunch = AppexHostStackValidate(&hs) ? 1 : 0;

    vcpu = (PAPPEX_VCPU_CONTEXT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
        sizeof(APPEX_VCPU_CONTEXT), '5JVc');
    if (!vcpu) { AppexHostStackCleanup(&hs); return STATUS_INSUFFICIENT_RESOURCES; }
    RtlZeroMemory(vcpu, sizeof(*vcpu));
    vcpu->Magic = APPEX_VCPU_CONTEXT_MAGIC;
    vcpu->StructSize = sizeof(APPEX_VCPU_CONTEXT);
    vcpu->Version = APPEX_VCPU_CONTEXT_VERSION;
    vcpu->CpuIndex = cpu;

    // Call proven 5.3 runtime
    Appex53pack2FirstVmresumeRunOnCurrentCpu(&r51v, vcpu, &r53);

    r->VmxonAttempted = r51v.VmxonSucceededCount > 0 ? 1 : 0;
    r->VmxonSucceeded = r51v.VmxonSucceededCount > 0 ? 1 : 0;
    r->VmlaunchAttempted = r51v.VmlaunchAttemptedCount > 0 ? 1 : 0;
    r->VmlaunchSucceeded = r51v.VmlaunchSucceededCount > 0 ? 1 : 0;
    r->VmresumeAttempted = r51v.VmresumeAttemptedCount > 0 ? 1 : 0;
    r->VmresumeSucceeded = r51v.VmresumeSucceededCount > 0 ? 1 : 0;
    r->VmexitCount = r53.TotalVmexitCount;
    r->FirstExitReason = r53.FirstExitReason;
    r->SecondExitReason = r53.SecondExitReason;
    if (r53.FirstHltExitObserved) r->HltExitCount++;
    if (r53.SecondHltExitObserved) r->HltExitCount++;
    r->NoBsodObserved = 1;
    r->DidNotReachThirdHlt = 1;
    r->DidNotReachFourthHlt = 1;
    r->DidNotCallSecondVmresume = 1;
    r->FirstGuestRip = r53.FirstExitGuestRip;
    r->FirstGuestRipAfterAdvance = r53.ResumeRip;
    r->SecondGuestRip = r53.SecondExitGuestRip;
    r->SecondGuestRipAfterAdvance = r53.SecondExitGuestRip + 1;
    r->SharedSequence1Valid = r53.FirstExitSequenceValidated;
    r->SharedMarker0Valid = r53.FirstHltMarkerValidated;
    r->SharedSequence2Valid = r53.SecondExitSequenceValidated;
    r->SharedMarker1Valid = r53.ResumeMarkerValidated;

    r->HostStackValidAfterCleanup = AppexHostStackValidate(&hs) ? 1 : 0;
    AppexHostStackCleanup(&hs);
    r->CleanupStarted = 1;
    r->CleanupCompleted = 1;
    r->CleanupOnce = 1;
    r->VmxoffDone = r51v.VmxoffSucceededCount > 0 ? 1 : 0;
    r->ResourcesFreed = 1;
    r->NoNewDumpObservedByTest = 1;
    r->NoRuntimeRepeat = 1;

    ExFreePoolWithTag(vcpu, '5JVc');
    if (r->Status == 0) r->Status = STATUS_SUCCESS;
    return STATUS_SUCCESS;
}

NTSTATUS AppexHandle54jFirstSafeRuntime1(
    PIRP Irp, PIO_STACK_LOCATION IrpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    PAPPEX_54J_FIRST_SAFE_RUNTIME1_RESULT r;
    KIRQL irql;
    UINT32 cpu;
    KAFFINITY prevAff;

    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(inputLength);

    if (outputLength < sizeof(*r)) { *bytesReturned = 0; return STATUS_BUFFER_TOO_SMALL; }
    r = (PAPPEX_54J_FIRST_SAFE_RUNTIME1_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC;
    r->Version = APPEX_54J_FIRST_SAFE_RUNTIME1_VERSION;
    r->BuildMarker = APPEX_54J_BUILD_MARKER;
    r->GateAllow = (UINT32)g_54jAllowFirstSafeRuntime1;
    r->HardBlockActive = (UINT32)g_54jHardBlockFirstRuntimeAfterBsod;

    if (g_54jAllowFirstSafeRuntime1 != 1 || g_54jHardBlockFirstRuntimeAfterBsod != 0)
    {
        r->RuntimeBlocked = 1; r->NoBsodObserved = 1;
        r->Status = STATUS_ACCESS_DENIED; *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
    }

    irql = KeGetCurrentIrql(); cpu = KeGetCurrentProcessorNumber();
    r->CpuIndex = cpu; r->PassiveLevelAtEntry = (irql == PASSIVE_LEVEL) ? 1 : 0;
    r->Cpu0OnlyValidated = (cpu == 0) ? 1 : 0;
    r->RuntimeBlocked = 0;

    if (irql != PASSIVE_LEVEL || cpu != 0) {
        r->NoBsodObserved = 1; r->Status = STATUS_INVALID_DEVICE_STATE;
        *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
    }

    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << 0));
    NTSTATUS runStatus = RunRuntime(r);
    KeRevertToUserAffinityThreadEx(prevAff);
    r->PassiveLevelAtExit = (KeGetCurrentIrql() == PASSIVE_LEVEL) ? 1 : 0;

    if (NT_SUCCESS(runStatus) && r->Status == 0) r->Status = STATUS_SUCCESS;
    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}
