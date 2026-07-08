#include "../../inc/appex_hyperplatform_bridge.h"

int
AppexHyperPlatformBridgeIsCompiled(void)
{
    return 1;
}

int
AppexHyperPlatformBridgeRuntimeLinked(void)
{
    return 0;
}

int
AppexHyperPlatformBridgeCanCallVmxon(void)
{
    return 0;
}

int
AppexHyperPlatformBridgeCanCallVmlaunch(void)
{
    return 0;
}

int
AppexHyperPlatformBridgeGetPlannedStrategy(void)
{
    return APPEX_HP_BRIDGE_STRATEGY_C;
}

int
AppexHyperPlatformBridgeSubsetCompiled(void)
{
    return 1;
}
