// APPEXPlayer - VMX engine adapter scaffold
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "appex_hyperplatform_adapter.h"

typedef enum _APPEX_VMX_ENGINE_KIND {
    AppexVmxEngineNone = 0,
    AppexVmxEngineLegacy3B2 = 1,
    AppexVmxEngineLegacy3C = 2,
    AppexVmxEngineHyperPlatform = 3,
    AppexVmxEngineHvpp = 4
} APPEX_VMX_ENGINE_KIND;

typedef struct _APPEX_VMX_ENGINE_STATUS {
    unsigned int Version;
    unsigned int Size;
    unsigned int SelectedEngine;
    unsigned int LegacyEnginesBlocked;
    unsigned int OssEnginePresent;
    unsigned int OssEngineBuildIntegrated;
    unsigned int RuntimeEnabled;
    unsigned int Reserved;
} APPEX_VMX_ENGINE_STATUS;

typedef struct _APPEX_VMX_ENGINE_EXTENDED_STATUS {
    APPEX_VMX_ENGINE_STATUS Base;
    APPEX_HYPERPLATFORM_ADAPTER_STATUS HyperPlatform;
} APPEX_VMX_ENGINE_EXTENDED_STATUS;

void
AppexVmxEngineInitializeOffline(void);

APPEX_VMX_ENGINE_KIND
AppexVmxEngineGetSelected(void);

int
AppexVmxEngineGetStatus(
    APPEX_VMX_ENGINE_STATUS* Status);

int
AppexVmxEngineGetExtendedStatus(
    APPEX_VMX_ENGINE_EXTENDED_STATUS* Status);

int
AppexVmxEngineLegacyRuntimeBlocked(void);

int
AppexVmxEngineHyperPlatformAdapterStatus(
    APPEX_HYPERPLATFORM_ADAPTER_STATUS* HpStatus);

#ifdef __cplusplus
}
#endif