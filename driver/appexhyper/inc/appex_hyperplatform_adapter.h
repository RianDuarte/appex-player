#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _APPEX_HYPERPLATFORM_ADAPTER_STATE {
    AppexHpAdapterStateNone = 0,
    AppexHpAdapterStateUpstreamPresent = 1,
    AppexHpAdapterStatePureBuildKnown = 2,
    AppexHpAdapterStateRuntimeLinked = 3,
    AppexHpAdapterStateRuntimeEnabled = 4
} APPEX_HYPERPLATFORM_ADAPTER_STATE;

typedef struct _APPEX_HYPERPLATFORM_ADAPTER_STATUS {
    unsigned int Version;
    unsigned int Size;

    unsigned int UpstreamPresent;
    unsigned int UpstreamPreserved;
    unsigned int UpstreamCommitKnown;
    unsigned int UpstreamLicenseKnown;

    unsigned int PureBuildKnown;
    unsigned int PureBuildSysKnown;
    unsigned int FlowMapped;

    unsigned int AdapterCompiled;
    unsigned int RuntimeLinked;
    unsigned int RuntimeEnabled;

    unsigned int LegacyVmxBlocked;
    unsigned int ReadbackBlocked;
    unsigned int Runtime1HltBlocked;

    unsigned int VmxonCallable;
    unsigned int VmlaunchCallable;
    unsigned int VmreadCallable;
    unsigned int VmresumeCallable;

    unsigned int SelectedEngine;
    unsigned int AdapterState;
} APPEX_HYPERPLATFORM_ADAPTER_STATUS;

void
AppexHyperPlatformAdapterInitializeOffline(void);

int
AppexHyperPlatformAdapterGetStatus(
    APPEX_HYPERPLATFORM_ADAPTER_STATUS* Status);

int
AppexHyperPlatformAdapterIsSafeOfflineOnly(void);

int
AppexHyperPlatformAdapterRuntimeLinked(void);

int
AppexHyperPlatformAdapterRuntimeEnabled(void);

#ifdef __cplusplus
}
#endif
