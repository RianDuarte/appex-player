#include <ntddk.h>
#include "inc/appex_build_identity.h"

NTSTATUS AppexHandleBuildIdentity(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(irpSp);

    if (!outputBuffer || !bytesReturned) {
        return STATUS_INVALID_PARAMETER;
    }

    if (outputLength < sizeof(APPEX_BUILD_IDENTITY)) {
        *bytesReturned = 0;
        return STATUS_BUFFER_TOO_SMALL;
    }

    APPEX_BUILD_IDENTITY* id = (APPEX_BUILD_IDENTITY*)*outputBuffer;
    RtlZeroMemory(id, sizeof(APPEX_BUILD_IDENTITY));

    id->Version = 1;
    id->Size = sizeof(APPEX_BUILD_IDENTITY);
    id->BuildIdMajor = APPEX_BUILD_ID_MAJOR;
    id->BuildIdMinor = APPEX_BUILD_ID_MINOR;
    id->BuildIdPatch = APPEX_BUILD_ID_PATCH;
    id->RuntimeAllowed = 0;
    id->FinalHardBlock = 1;

    strcpy_s(id->PhaseName, sizeof(id->PhaseName), APPEX_BUILD_PHASE);
    strcpy_s(id->BuildDate, sizeof(id->BuildDate), __DATE__);
    strcpy_s(id->BuildTime, sizeof(id->BuildTime), __TIME__);
    strcpy_s(id->GitHeadShort, sizeof(id->GitHeadShort), APPEX_GIT_HEAD);

    *bytesReturned = sizeof(APPEX_BUILD_IDENTITY);
    return STATUS_SUCCESS;
}
