#pragma once

#include <ntddk.h>
#include "appexhyper.h"
#include "appex_vmx_transition.h"

__declspec(code_seg("PAGE"))
NTSTATUS
AppexHostStackInitMetadataOnly(
    PAPPEX_HOST_STACK Stack,
    UINT32 CpuIndex,
    UINT32 VcpuId
);

__declspec(code_seg("PAGE"))
BOOLEAN
AppexHostStackValidateMetadataOnly(
    const APPEX_HOST_STACK* Stack
);

__declspec(code_seg("PAGE"))
VOID
AppexHostStackPoisonMetadataOnly(
    PAPPEX_HOST_STACK Stack
);

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVmxTransitionContextInitMetadataOnly(
    PAPPEX_VMX_TRANSITION_CONTEXT Context,
    PAPPEX_HOST_STACK Stack,
    UINT32 CpuIndex,
    UINT32 VcpuId
);

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVmxTransitionContextValidateMetadataOnly(
    const APPEX_VMX_TRANSITION_CONTEXT* Context
);

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVcpuRunContextInitMetadataOnly(
    PAPPEX_VCPU_RUN_CONTEXT Context,
    UINT32 CpuIndex,
    UINT32 VcpuId,
    UINT32 MaxExits,
    UINT32 MaxResumes,
    UINT32 RequestedMode
);

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVcpuRunContextValidateMetadataOnly(
    const APPEX_VCPU_RUN_CONTEXT* Context
);

__declspec(code_seg("PAGE"))
NTSTATUS
AppexHostStackAllocateDedicated(
    PAPPEX_HOST_STACK Stack,
    UINT32 CpuIndex,
    UINT32 VcpuId,
    SIZE_T RequestedSize
);

__declspec(code_seg("PAGE"))
BOOLEAN
AppexHostStackValidateDedicated(
    const APPEX_HOST_STACK* Stack
);

__declspec(code_seg("PAGE"))
VOID
AppexHostStackFreeDedicated(
    PAPPEX_HOST_STACK Stack
);

__declspec(code_seg("PAGE"))
UINT64
AppexHostStackGetVmcsHostRspCandidate(
    const APPEX_HOST_STACK* Stack
);

__declspec(code_seg("PAGE"))
BOOLEAN
AppexHostStackValidateRspCandidate(
    const APPEX_HOST_STACK* Stack,
    UINT64 CandidateRsp
);

__declspec(code_seg("PAGE"))
NTSTATUS
AppexPrepareVmcsHostRspMetadataOnly(
    PAPPEX_VMX_TRANSITION_CONTEXT Context,
    PAPPEX_HOST_STACK Stack
);

__declspec(code_seg("PAGE"))
NTSTATUS
AppexWriteVmcsHostRspPreparedValueIsolated(
    PAPPEX_VMX_TRANSITION_CONTEXT Context
);
