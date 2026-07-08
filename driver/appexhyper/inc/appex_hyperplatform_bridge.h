#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_HP_BRIDGE_STRATEGY_A 1
#define APPEX_HP_BRIDGE_STRATEGY_B 2
#define APPEX_HP_BRIDGE_STRATEGY_C 3
#define APPEX_HP_BRIDGE_STRATEGY_D 4

int
AppexHyperPlatformBridgeIsCompiled(void);

int
AppexHyperPlatformBridgeRuntimeLinked(void);

int
AppexHyperPlatformBridgeCanCallVmxon(void);

int
AppexHyperPlatformBridgeCanCallVmlaunch(void);

int
AppexHyperPlatformBridgeGetPlannedStrategy(void);

int
AppexHyperPlatformBridgeSubsetCompiled(void);

#ifdef __cplusplus
}
#endif
