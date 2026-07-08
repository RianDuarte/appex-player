#include "../../inc/appex_hyperplatform_adapter.h"
#include "../../inc/appex_vmx_engine.h"

static int g_HpAdapterInitialized = 0;

static APPEX_HYPERPLATFORM_ADAPTER_STATUS g_HpAdapterStatus = {0};

static void
AppexHyperPlatformAdapterPopulateStatus(void)
{
    g_HpAdapterStatus.Version = 1;
    g_HpAdapterStatus.Size = sizeof(APPEX_HYPERPLATFORM_ADAPTER_STATUS);

    g_HpAdapterStatus.UpstreamPresent = 1;
    g_HpAdapterStatus.UpstreamPreserved = 1;
    g_HpAdapterStatus.UpstreamCommitKnown = 1;
    g_HpAdapterStatus.UpstreamLicenseKnown = 1;

    g_HpAdapterStatus.PureBuildKnown = 1;
    g_HpAdapterStatus.PureBuildSysKnown = 1;
    g_HpAdapterStatus.FlowMapped = 1;

    g_HpAdapterStatus.AdapterCompiled = 1;
    g_HpAdapterStatus.RuntimeLinked = 0;
    g_HpAdapterStatus.RuntimeEnabled = 0;

    g_HpAdapterStatus.LegacyVmxBlocked = 1;
    g_HpAdapterStatus.ReadbackBlocked = 1;
    g_HpAdapterStatus.Runtime1HltBlocked = 1;

    g_HpAdapterStatus.VmxonCallable = 0;
    g_HpAdapterStatus.VmlaunchCallable = 0;
    g_HpAdapterStatus.VmreadCallable = 0;
    g_HpAdapterStatus.VmresumeCallable = 0;

    g_HpAdapterStatus.SelectedEngine = (unsigned int)AppexVmxEngineHyperPlatform;
    g_HpAdapterStatus.AdapterState = (unsigned int)AppexHpAdapterStatePureBuildKnown;
}

void
AppexHyperPlatformAdapterInitializeOffline(void)
{
    if (!g_HpAdapterInitialized) {
        AppexHyperPlatformAdapterPopulateStatus();
        g_HpAdapterInitialized = 1;
    }
}

int
AppexHyperPlatformAdapterGetStatus(
    APPEX_HYPERPLATFORM_ADAPTER_STATUS* Status)
{
    if (!Status) {
        return -1;
    }

    if (!g_HpAdapterInitialized) {
        AppexHyperPlatformAdapterInitializeOffline();
    }

    *Status = g_HpAdapterStatus;
    return 0;
}

int
AppexHyperPlatformAdapterIsSafeOfflineOnly(void)
{
    if (!g_HpAdapterInitialized) {
        AppexHyperPlatformAdapterInitializeOffline();
    }

    if (g_HpAdapterStatus.VmxonCallable != 0) return 0;
    if (g_HpAdapterStatus.VmlaunchCallable != 0) return 0;
    if (g_HpAdapterStatus.VmreadCallable != 0) return 0;
    if (g_HpAdapterStatus.VmresumeCallable != 0) return 0;
    if (g_HpAdapterStatus.RuntimeEnabled != 0) return 0;
    if (g_HpAdapterStatus.RuntimeLinked != 0) return 0;

    return 1;
}

int
AppexHyperPlatformAdapterRuntimeLinked(void)
{
    if (!g_HpAdapterInitialized) {
        AppexHyperPlatformAdapterInitializeOffline();
    }
    return (int)g_HpAdapterStatus.RuntimeLinked;
}

int
AppexHyperPlatformAdapterRuntimeEnabled(void)
{
    if (!g_HpAdapterInitialized) {
        AppexHyperPlatformAdapterInitializeOffline();
    }
    return (int)g_HpAdapterStatus.RuntimeEnabled;
}
