// APPEXPlayer - VMX engine adapter scaffold

#include "inc/appex_vmx_engine.h"
#include "inc/appex_hyperplatform_adapter.h"

static APPEX_VMX_ENGINE_STATUS g_AppexVmxEngineStatus = {
    1,
    sizeof(APPEX_VMX_ENGINE_STATUS),
    AppexVmxEngineHyperPlatform,
    1,
    1,
    0,
    0,
    0
};

static int g_AppexVmxEngineInitialized = 0;

static void
AppexVmxEnginePopulateStatus(void)
{
    g_AppexVmxEngineStatus.Version = 1;
    g_AppexVmxEngineStatus.Size = sizeof(APPEX_VMX_ENGINE_STATUS);
    g_AppexVmxEngineStatus.SelectedEngine = (unsigned int)AppexVmxEngineHyperPlatform;
    g_AppexVmxEngineStatus.LegacyEnginesBlocked = 1;
    g_AppexVmxEngineStatus.OssEnginePresent = 1;
    g_AppexVmxEngineStatus.OssEngineBuildIntegrated = 1;
    g_AppexVmxEngineStatus.RuntimeEnabled = 0;
    g_AppexVmxEngineStatus.Reserved = 0;
}

void
AppexVmxEngineInitializeOffline(void)
{
    AppexVmxEnginePopulateStatus();
    AppexHyperPlatformAdapterInitializeOffline();
    g_AppexVmxEngineInitialized = 1;
}

APPEX_VMX_ENGINE_KIND
AppexVmxEngineGetSelected(void)
{
    if (!g_AppexVmxEngineInitialized) {
        AppexVmxEngineInitializeOffline();
    }

    return (APPEX_VMX_ENGINE_KIND)g_AppexVmxEngineStatus.SelectedEngine;
}

int
AppexVmxEngineGetStatus(
    APPEX_VMX_ENGINE_STATUS* Status)
{
    if (!Status) {
        return -1;
    }

    if (!g_AppexVmxEngineInitialized) {
        AppexVmxEngineInitializeOffline();
    }

    *Status = g_AppexVmxEngineStatus;
    return 0;
}

int
AppexVmxEngineGetExtendedStatus(
    APPEX_VMX_ENGINE_EXTENDED_STATUS* Status)
{
    if (!Status) {
        return -1;
    }

    if (!g_AppexVmxEngineInitialized) {
        AppexVmxEngineInitializeOffline();
    }

    Status->Base = g_AppexVmxEngineStatus;
    AppexHyperPlatformAdapterGetStatus(&Status->HyperPlatform);
    return 0;
}

int
AppexVmxEngineLegacyRuntimeBlocked(void)
{
    return 1;
}

int
AppexVmxEngineHyperPlatformAdapterStatus(
    APPEX_HYPERPLATFORM_ADAPTER_STATUS* HpStatus)
{
    return AppexHyperPlatformAdapterGetStatus(HpStatus);
}