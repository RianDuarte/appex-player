#pragma once
#include "appex_device.h"
#include "appexhyper.h"

NTSTATUS Appex48cOpenSourceGuidedVmcsAuditNoLaunch(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);

NTSTATUS Appex48cOpenSourceGuidedFirstVmlaunch(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);

NTSTATUS Appex48dFirstVmresumeCpuidHlt(
    PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result);

NTSTATUS Appex48eLimitedVmexitLoopCpuidCpuidHlt(
    PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT Result);

NTSTATUS Appex48fCpuidEmulationBasic(
    PAPPEX_48F_CPUID_EMULATION_RESULT Result);

NTSTATUS Appex48fVmexitStubContextAuditNoRuntime(
    PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT Audit);

NTSTATUS Appex48gCpuidMultiLeafEmulation(
    PAPPEX_48G_CPUID_MULTI_LEAF_RESULT Result);

NTSTATUS Appex48hBasicRdmsrEmulation(
    PAPPEX_48H_BASIC_RDMSR_RESULT Result);

NTSTATUS Appex48iBasicWrmsrEmulation(
    PAPPEX_48I_BASIC_WRMSR_RESULT Result);

NTSTATUS Appex48jBasicCr3AccessEmulation(
    PAPPEX_48J_BASIC_CR3_ACCESS_RESULT Result);

NTSTATUS Appex48kBasicCr0Cr4AccessEmulation(
    PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT Result);

NTSTATUS Appex48lBasicEptViolationHandler(
    PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT Result);

NTSTATUS Appex48mBasicEptMapOnDemandResume(
    PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT Result);

NTSTATUS Appex48mEptMapOnDemandAuditNoRuntime(
    PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT Audit);

NTSTATUS Appex48nBasicIoPortSerialCom1(
    PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT Result);

NTSTATUS Appex48nIoExitCapsAuditNoRuntime(
    PAPPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT Audit);

NTSTATUS Appex48oBasicCom1UartInOut(
    PAPPEX_48O_BASIC_COM1_UART_RESULT Result);

NTSTATUS Appex48oUartInOutStubAuditNoRuntime(
    PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT Audit);

NTSTATUS Appex48pBasicExceptionPfDecode(
    PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT Result);

NTSTATUS Appex48qBasicPfInjection(
    PAPPEX_48Q_BASIC_PF_INJECTION_RESULT Result);

NTSTATUS Appex48rMinimalGuestKernelHarness(
    PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT Result);

VOID AppexRuntimeFlightRecorderBegin(
    UINT64 Ioctl,
    const CHAR* Phase,
    const CHAR* RuntimeName);

VOID AppexRuntimeFlightRecorderStep(
    UINT64 Step);

VOID AppexRuntimeFlightRecorderFinish(
    UINT64 ExitCount,
    UINT64 ExitReason,
    UINT64 GuestRip,
    UINT64 VmresumeCount,
    UINT64 FailureMask,
    UINT64 VmInstructionError,
    UINT64 VmxoffSucceeded);

NTSTATUS AppexRuntimeFlightRecorderQuery(
    PAPPEX_RUNTIME_FLIGHT_RECORDER Result);

NTSTATUS Appex48rAutoforensicsAuditNoRuntime(
    PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT Audit);

NTSTATUS Appex48rPart1SerialCpuid(
    PAPPEX_48R_PART1_SERIAL_CPUID_RESULT Result);

NTSTATUS Appex48rPart2SerialMsr(
    PAPPEX_48R_PART2_SERIAL_MSR_RESULT Result);

NTSTATUS Appex48rPart3SerialPfInjection(
    PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT Result);

NTSTATUS Appex48rSplitAuditNoRuntime(
    PAPPEX_48R_SPLIT_AUDIT_RESULT Audit);

NTSTATUS Appex48rFullRebuildAuditNoRuntime(
    PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT Audit);

NTSTATUS Appex48sExternalFlatGuestPayload(
    PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result);

NTSTATUS Appex48sPayloadLoaderAuditNoRuntime(
    PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT Audit);

NTSTATUS Appex48tGuestPayloadHeaderLoader(
    PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PUCHAR PayloadBytes,
    PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result);

NTSTATUS Appex48tPayloadHeaderAuditNoRuntime(
    PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT Audit);

NTSTATUS Appex48uToolchainPayloadAuditNoRuntime(
    PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT Audit);

NTSTATUS Appex48vSectionedPayloadLoader(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);

NTSTATUS Appex48vSectionedPayloadAuditNoRuntime(
    PAPPEX_48V_SECTIONED_AUDIT_RESULT Audit);

NTSTATUS Appex48wSectionedDataPayloadLoader(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);

NTSTATUS Appex48wSectionedDataAuditNoRuntime(
    PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT Audit);

NTSTATUS Appex49aTimerInterruptInjection(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);

NTSTATUS Appex49aTimerInterruptAuditNoRuntime(
    PAPPEX_49A_TIMER_AUDIT_RESULT Audit);

NTSTATUS Appex49bTimerInterruptInjection(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);

NTSTATUS Appex49bTimerInterruptAuditNoRuntime(
    PAPPEX_49B_TIMER_AUDIT_RESULT Audit);

NTSTATUS Appex49cIntrInjectionDiagMatrix(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49C_INTR_DIAG_RESULT Result);

NTSTATUS Appex49cIntrInjectionDiagAudit(
    PAPPEX_49C_INTR_DIAG_AUDIT_RESULT Audit);

NTSTATUS Appex49cBsod1AuditNoRuntime(
    PAPPEX_49C_BSOD1_AUDIT_RESULT Audit);

NTSTATUS Appex49cFix1PreVmxoffDiagAuditNoRuntime(
    PAPPEX_49C_FIX1_AUDIT_RESULT Audit);

NTSTATUS Appex49cFix2BaselineAuditNoRuntime(
    PAPPEX_49C_FIX2_AUDIT_RESULT Audit);

NTSTATUS Appex49cFix3BaselineDiffAuditNoRuntime(
    PAPPEX_49C_FIX3_AUDIT_RESULT Audit);

NTSTATUS Appex49cFix4EarlyReturnAuditNoRuntime(
    PAPPEX_49C_FIX4_AUDIT_RESULT Audit);

NTSTATUS Appex49cFix5ResultAbiAuditNoRuntime(
    PAPPEX_49C_FIX5_AUDIT_RESULT Audit);

NTSTATUS Appex49dTimerSingleInject(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);

NTSTATUS Appex49dTimerSingleInjectAuditNoRuntime(
    PAPPEX_49D_AUDIT_RESULT Audit);

NTSTATUS Appex49eSelfInt20HandlerValidation(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49E_SELF_INT20_RESULT Result);

NTSTATUS Appex49eSelfInt20AuditNoRuntime(
    PAPPEX_49E_AUDIT_RESULT Audit);

NTSTATUS Appex49fSafeVmEntryInt20Inject(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49F_SAFE_INT20_RESULT Result);

NTSTATUS Appex49fSafeVmEntryInt20AuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49gStiSafeInt20Inject(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49F_SAFE_INT20_RESULT Result);

NTSTATUS Appex49gStiInt20AuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49hPeriodicInt20Ticks(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49H_PERIODIC_INT20_RESULT Result);

NTSTATUS Appex49hPeriodicInt20AuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49iTickLoopRuntime(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49I_TICK_LOOP_RESULT Result);

NTSTATUS Appex49iTickLoopAuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49jHltTickLoopRuntime(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49I_TICK_LOOP_RESULT Result);

NTSTATUS Appex49jHltTickLoopAuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49kProgrammableTimer(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49K_PROGRAMMABLE_TIMER_RESULT Result,
    UINT64 TargetTicks);

NTSTATUS Appex49kProgrammableTimerAuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49lVirqTimerRuntime(
    PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49L_VIRQ_RESULT Result, UINT64 TargetTicks);

NTSTATUS Appex49lVirqAuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49mVlapicTimerRuntime(
    PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49M_VLAPIC_RESULT Result, UINT64 TargetTicks);

NTSTATUS Appex49mVlapicTimerAuditNoRuntime(
    PAPPEX_49F_AUDIT_RESULT Audit);

NTSTATUS Appex49qPicIoRuntime(
    PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49Q_PIC_IO_RESULT Result);

NTSTATUS Appex49cCaptureDiagnosticsFromBuildBase(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Base,
    UINT64 IdtGpa,
    UINT64 GdtGpa,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
