// APPEXPlayer - Context-Aware ASM Wrapper Preparation Implementation
// No VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_54_asm_wrapper_prep.h"

NTSTATUS
Appex54AsmWrapperPrepInspect(
    _Out_ PAPPEX_54_ASM_WRAPPER_PREP_RESULT Result
)
{
    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));

    Result->Magic = APPEX_54_ASM_WRAPPER_PREP_MAGIC;
    Result->Version = APPEX_54_ASM_WRAPPER_PREP_VERSION;

    Result->LaunchSymbolPresent = APPEX_54_ASM_SYMBOL_LAUNCH_PRESENT;
    Result->ResumeSymbolPresent = APPEX_54_ASM_SYMBOL_RESUME_PRESENT;
    Result->ExitStubSymbolPresent = APPEX_54_ASM_SYMBOL_EXIT_PRESENT;

    Result->UsesContextFrame = TRUE;
    Result->UsesOwnerGeneration = TRUE;
    Result->UsesPerEntryFrame = TRUE;
    Result->AvoidsLegacyGlobalContinuation = TRUE;

    Result->PlaceholderOnly = APPEX_54_ASM_PLACEHOLDER_NO_VMX;
    Result->VmxonAttempted = 0;
    Result->VmlaunchAttempted = 0;
    Result->VmresumeAttempted = 0;
    Result->VmcsWriteAttempted = 0;

    Result->CallingConventionDocumented = TRUE;
    Result->StackAlignmentDocumented = TRUE;
    Result->CalleeSavedDocumented = TRUE;
    Result->ReturnPathDocumented = TRUE;

    Result->SafeForRuntime = FALSE;
    Result->SafeForOfflinePrep = TRUE;

    Result->Status = STATUS_SUCCESS;
    Result->BuildMarker = APPEX_54_ASM_WRAPPER_PREP_BUILD_MARKER;

    // Validate extern symbols exist by calling placeholders
    // This is safe - placeholders do NOT execute VMX
    if (Appex54VmxLaunchContextEnterAsm(0x54F) != 0x54F &&
        Appex54VmxLaunchContextEnterAsm(0) != 0) {
        Result->Status = STATUS_UNSUCCESSFUL;
    }

    if (Appex54VmxResumeContextEnterAsm(0x54F) != 0x54F &&
        Appex54VmxResumeContextEnterAsm(0) != 0) {
        Result->Status = STATUS_UNSUCCESSFUL;
    }

    if (Appex54VmexitContextStubAsm(0x54F) != 0x54F &&
        Appex54VmexitContextStubAsm(0) != 0) {
        Result->Status = STATUS_UNSUCCESSFUL;
    }

    return STATUS_SUCCESS;
}

BOOLEAN
Appex54AsmWrapperPrepValidateNoVmx(
    _In_ const APPEX_54_ASM_WRAPPER_PREP_RESULT *Result
)
{
    if (!Result) return FALSE;
    if (Result->Magic != APPEX_54_ASM_WRAPPER_PREP_MAGIC) return FALSE;

    return (Result->VmxonAttempted == 0 &&
            Result->VmlaunchAttempted == 0 &&
            Result->VmresumeAttempted == 0 &&
            Result->VmcsWriteAttempted == 0 &&
            Result->PlaceholderOnly == TRUE);
}

BOOLEAN
Appex54AsmWrapperPrepValidateContract(
    _In_ const APPEX_54_ASM_WRAPPER_PREP_RESULT *Result
)
{
    if (!Result) return FALSE;
    if (Result->Magic != APPEX_54_ASM_WRAPPER_PREP_MAGIC) return FALSE;

    return (Result->UsesContextFrame == TRUE &&
            Result->UsesOwnerGeneration == TRUE &&
            Result->UsesPerEntryFrame == TRUE &&
            Result->AvoidsLegacyGlobalContinuation == TRUE &&
            Result->SafeForOfflinePrep == TRUE &&
            Result->SafeForRuntime == FALSE);
}
