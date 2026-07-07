// APPEXPlayer - Context-Aware ASM Wrapper Preparation
// No VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>

#define APPEX_54_ASM_WRAPPER_PREP_MAGIC       0x4150504558545750ULL
#define APPEX_54_ASM_WRAPPER_PREP_VERSION     1
#define APPEX_54_ASM_SYMBOL_LAUNCH_PRESENT    1
#define APPEX_54_ASM_SYMBOL_RESUME_PRESENT    1
#define APPEX_54_ASM_SYMBOL_EXIT_PRESENT      1
#define APPEX_54_ASM_PLACEHOLDER_NO_VMX       1

typedef struct _APPEX_54_ASM_WRAPPER_PREP_RESULT {
    UINT64 Magic;
    UINT32 Version;
    UINT32 LaunchSymbolPresent;
    UINT32 ResumeSymbolPresent;
    UINT32 ExitStubSymbolPresent;
    UINT32 UsesContextFrame;
    UINT32 UsesOwnerGeneration;
    UINT32 UsesPerEntryFrame;
    UINT32 AvoidsLegacyGlobalContinuation;
    UINT32 PlaceholderOnly;
    UINT32 VmxonAttempted;
    UINT32 VmlaunchAttempted;
    UINT32 VmresumeAttempted;
    UINT32 VmcsWriteAttempted;
    UINT32 CallingConventionDocumented;
    UINT32 StackAlignmentDocumented;
    UINT32 CalleeSavedDocumented;
    UINT32 ReturnPathDocumented;
    UINT32 SafeForRuntime;
    UINT32 SafeForOfflinePrep;
    NTSTATUS Status;
    UINT64 BuildMarker;
} APPEX_54_ASM_WRAPPER_PREP_RESULT;

typedef APPEX_54_ASM_WRAPPER_PREP_RESULT *PAPPEX_54_ASM_WRAPPER_PREP_RESULT;

#define APPEX_54_ASM_WRAPPER_PREP_BUILD_MARKER 0x54F0000000000003ULL

// Future symbols (extern declarations for link validation)
extern UINT64 Appex54VmxLaunchContextEnterAsm(UINT64 StatusValue);
extern UINT64 Appex54VmxResumeContextEnterAsm(UINT64 StatusValue);
extern UINT64 Appex54VmexitContextStubAsm(UINT64 StatusValue);

NTSTATUS
Appex54AsmWrapperPrepInspect(
    _Out_ PAPPEX_54_ASM_WRAPPER_PREP_RESULT Result
);

BOOLEAN
Appex54AsmWrapperPrepValidateNoVmx(
    _In_ const APPEX_54_ASM_WRAPPER_PREP_RESULT *Result
);

BOOLEAN
Appex54AsmWrapperPrepValidateContract(
    _In_ const APPEX_54_ASM_WRAPPER_PREP_RESULT *Result
);

#ifdef __cplusplus
}
#endif
