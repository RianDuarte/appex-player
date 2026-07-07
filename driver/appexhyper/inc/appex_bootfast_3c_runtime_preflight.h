#pragma once

#include "appex_bootfast_3c_minimal_vmcs.h"
#include "appex_bootfast_3c_runtime_preflight_result.h"

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
#include <ntddk.h>
#else
#include <stdint.h>
#ifndef _In_
#define _In_
#endif
#ifndef _In_opt_
#define _In_opt_
#endif
#ifndef _Out_
#define _Out_
#endif
typedef int32_t NTSTATUS;
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_VERSION 1U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT_MAGIC 0x4150505842463343ULL
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_ACK_MAGIC 0x3343505245464C54ULL

#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_NONE 0U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_BLOCKED 1U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_INVALID_INPUT 2U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_NOT_PASSIVE 3U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_AFFINITY 4U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_MSR 5U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_FIXED_BITS 6U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_PLAN 7U
#define APPEX_BOOTFAST_3C_PREFLIGHT_ABORT_CONTROLS 8U

typedef struct _APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT {
    APPEX_U32 Version;
    APPEX_U32 Size;
    APPEX_U64 Magic;
    APPEX_U64 AckMagic;
    APPEX_U32 EnableOnce;
    APPEX_U32 AcknowledgeRisk;
    APPEX_U32 RequireNoVmlaunch;
    APPEX_U32 RequireNoVmresume;
    APPEX_U32 RequireNoVmread;
    APPEX_U32 RequireNoVmxon;
} APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT;

typedef APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT *PAPPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT;
typedef APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT *PAPPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT;

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
extern volatile LONG g_Bootfast3cAllowRuntimePreflight;
extern volatile LONG g_Bootfast3cHardBlockRuntimePreflight;

NTSTATUS
AppexBootfast3cRuntimePreflightHandleIoctl(
    _In_opt_ const APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT* Input,
    _In_ APPEX_U32 InputLength,
    _Out_ APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* Result
);
#endif

#ifdef __cplusplus
}
#endif
