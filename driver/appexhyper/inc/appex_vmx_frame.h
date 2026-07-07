#pragma once

#include <ntddk.h>
#include "appexhyper.h"
#include "appex_vmx_transition.h"

#define APPEX_VMX_FRAME_MAGIC                    0x4D4152464D565058ULL
#define APPEX_VMX_FRAME_VERSION                  0x0005000400020001ULL
#define APPEX_VMX_FRAME_CANARY_LOW               0x4652414D594E4143ULL
#define APPEX_VMX_FRAME_CANARY_HIGH              0x4652414D594E4144ULL
#define APPEX_VMX_FRAME_ALIGNMENT                16
#define APPEX_VMX_FRAME_MAX_SIZE                 4096

typedef struct _APPEX_VMX_GPR_FRAME {
    UINT64 Rax;
    UINT64 Rbx;
    UINT64 Rcx;
    UINT64 Rdx;
    UINT64 Rsi;
    UINT64 Rdi;
    UINT64 Rbp;
    UINT64 Rsp;
    UINT64 R8;
    UINT64 R9;
    UINT64 R10;
    UINT64 R11;
    UINT64 R12;
    UINT64 R13;
    UINT64 R14;
    UINT64 R15;
    UINT64 Rflags;
} APPEX_VMX_GPR_FRAME;

typedef APPEX_VMX_GPR_FRAME *PAPPEX_VMX_GPR_FRAME;

typedef struct _APPEX_VMX_EXIT_FRAME {
    UINT64 Magic;
    UINT64 Version;
    UINT64 CanaryLow;
    UINT64 CanaryHigh;
    UINT32 CpuIndex;
    UINT32 VcpuId;
    UINT64 ExitSequence;
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestRflags;
    UINT64 GuestCr3;
    UINT64 HostRspAtExit;
    UINT64 HostRipAtExit;
    UINT64 VmInstructionError;
    APPEX_VMX_GPR_FRAME Gprs;
    UINT32 FrameOnDedicatedStack;
    UINT32 CallerStackRejected;
    UINT64 DedicatedStackBase;
    UINT64 DedicatedStackTop;
    UINT64 FrameRsp;
    UINT64 FrameSize;
    UINT64 Reserved[4];
} APPEX_VMX_EXIT_FRAME;

typedef APPEX_VMX_EXIT_FRAME *PAPPEX_VMX_EXIT_FRAME;

typedef struct _APPEX_VMX_ENTRY_FRAME {
    UINT64 Magic;
    UINT64 Version;
    UINT32 CpuIndex;
    UINT32 VcpuId;
    UINT64 EntrySequence;
    UINT64 PreparedHostRsp;
    UINT64 PreparedHostRip;
    UINT32 HostRspSource;
    UINT32 HostRspFromDedicatedStack;
    UINT32 CallerRspRejected;
    UINT32 VmcsHostRspWriteObserved;
    UINT32 VmcsHostRipWriteObserved;
    UINT32 EntryAttempted;
    UINT32 EntrySucceeded;
    UINT32 EntryFailed;
    UINT32 Reserved1;
    UINT64 Reserved[8];
} APPEX_VMX_ENTRY_FRAME;

typedef APPEX_VMX_ENTRY_FRAME *PAPPEX_VMX_ENTRY_FRAME;

typedef struct _APPEX_VMX_TRANSITION_FRAME_LAYOUT {
    UINT64 Magic;
    UINT64 Version;
    UINT64 HostStackVa;
    UINT64 HostStackTop;
    UINT64 HostStackBottom;
    UINT64 EntryFrameOffset;
    UINT64 ExitFrameOffset;
    UINT64 GprFrameOffset;
    UINT64 FrameTotalSize;
    UINT64 Alignment;
    UINT32 LayoutValid;
    UINT32 Reserved1;
    UINT64 Reserved[8];
} APPEX_VMX_TRANSITION_FRAME_LAYOUT;

typedef APPEX_VMX_TRANSITION_FRAME_LAYOUT *PAPPEX_VMX_TRANSITION_FRAME_LAYOUT;

C_ASSERT(sizeof(APPEX_VMX_GPR_FRAME) <= 256);
C_ASSERT(sizeof(APPEX_VMX_EXIT_FRAME) <= 1024);
C_ASSERT(sizeof(APPEX_VMX_ENTRY_FRAME) <= 512);
C_ASSERT(sizeof(APPEX_VMX_TRANSITION_FRAME_LAYOUT) <= 512);
