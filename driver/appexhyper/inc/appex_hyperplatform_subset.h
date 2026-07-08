#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _APPEX_HYPERPLATFORM_SUBSET_STATUS {
    unsigned int Version;
    unsigned int Size;

    unsigned int SubsetCompiled;
    unsigned int Ia32TypesAvailable;
    unsigned int CommonDefinitionsAvailable;
    unsigned int VmxConstantsAvailable;
    unsigned int MsrConstantsAvailable;

    unsigned int UpstreamUnmodified;
    unsigned int LicenseNoticePreserved;

    unsigned int IncludesAsmHeader;
    unsigned int IncludesRuntimeSource;
    unsigned int IncludesDriverEntry;
    unsigned int IncludesVmxInstructions;

    unsigned int RuntimeLinked;
    unsigned int RuntimeEnabled;

    unsigned int MetadataHelpersCompiled;
    unsigned int MetadataVmcsFieldTableAvailable;
    unsigned int MetadataMsrTableAvailable;
    unsigned int MetadataExitReasonTableAvailable;

    unsigned int Reserved0;
    unsigned int Reserved1;
    unsigned int Reserved2;
    unsigned int Reserved3;
} APPEX_HYPERPLATFORM_SUBSET_STATUS;

void
AppexHyperPlatformSubsetInitializeOffline(void);

int
AppexHyperPlatformSubsetGetStatus(
    APPEX_HYPERPLATFORM_SUBSET_STATUS* Status);

int
AppexHyperPlatformSubsetIsDefinitionsOnly(void);

int
AppexHyperPlatformSubsetRuntimeLinked(void);

#ifdef __cplusplus
}
#endif
