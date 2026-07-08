#include "../../inc/appex_hyperplatform_subset.h"

static int g_HpSubsetInitialized = 0;

static APPEX_HYPERPLATFORM_SUBSET_STATUS g_HpSubsetStatus = {0};

static void
AppexHyperPlatformSubsetPopulateStatus(void)
{
    g_HpSubsetStatus.Version = 1;
    g_HpSubsetStatus.Size = sizeof(APPEX_HYPERPLATFORM_SUBSET_STATUS);

    g_HpSubsetStatus.SubsetCompiled = 1;
    g_HpSubsetStatus.Ia32TypesAvailable = 1;
    g_HpSubsetStatus.CommonDefinitionsAvailable = 1;
    g_HpSubsetStatus.VmxConstantsAvailable = 1;
    g_HpSubsetStatus.MsrConstantsAvailable = 1;

    g_HpSubsetStatus.UpstreamUnmodified = 1;
    g_HpSubsetStatus.LicenseNoticePreserved = 1;

    g_HpSubsetStatus.IncludesAsmHeader = 0;
    g_HpSubsetStatus.IncludesRuntimeSource = 0;
    g_HpSubsetStatus.IncludesDriverEntry = 0;
    g_HpSubsetStatus.IncludesVmxInstructions = 0;

    g_HpSubsetStatus.RuntimeLinked = 0;
    g_HpSubsetStatus.RuntimeEnabled = 0;

    g_HpSubsetStatus.MetadataHelpersCompiled = 1;
    g_HpSubsetStatus.MetadataVmcsFieldTableAvailable = 1;
    g_HpSubsetStatus.MetadataMsrTableAvailable = 1;
    g_HpSubsetStatus.MetadataExitReasonTableAvailable = 1;

    g_HpSubsetStatus.Reserved0 = 0;
    g_HpSubsetStatus.Reserved1 = 0;
    g_HpSubsetStatus.Reserved2 = 0;
    g_HpSubsetStatus.Reserved3 = 0;
}

void
AppexHyperPlatformSubsetInitializeOffline(void)
{
    if (!g_HpSubsetInitialized) {
        AppexHyperPlatformSubsetPopulateStatus();
        g_HpSubsetInitialized = 1;
    }
}

int
AppexHyperPlatformSubsetGetStatus(
    APPEX_HYPERPLATFORM_SUBSET_STATUS* Status)
{
    if (!Status) {
        return -1;
    }

    if (!g_HpSubsetInitialized) {
        AppexHyperPlatformSubsetInitializeOffline();
    }

    *Status = g_HpSubsetStatus;
    return 0;
}

int
AppexHyperPlatformSubsetIsDefinitionsOnly(void)
{
    if (!g_HpSubsetInitialized) {
        AppexHyperPlatformSubsetInitializeOffline();
    }

    if (g_HpSubsetStatus.IncludesAsmHeader != 0) return 0;
    if (g_HpSubsetStatus.IncludesRuntimeSource != 0) return 0;
    if (g_HpSubsetStatus.IncludesDriverEntry != 0) return 0;
    if (g_HpSubsetStatus.IncludesVmxInstructions != 0) return 0;
    if (g_HpSubsetStatus.RuntimeLinked != 0) return 0;
    if (g_HpSubsetStatus.RuntimeEnabled != 0) return 0;

    return 1;
}

int
AppexHyperPlatformSubsetRuntimeLinked(void)
{
    if (!g_HpSubsetInitialized) {
        AppexHyperPlatformSubsetInitializeOffline();
    }
    return (int)g_HpSubsetStatus.RuntimeLinked;
}
