#pragma once

#include "appex_device.h"

// Fase 4.6F: clean Stage0 dry-run — validates all pre-launch state
// without executing VMLAUNCH, VMRESUME, VMXON, or any runtime.
NTSTATUS AppexStage0CleanDryRunNoLaunch(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT Result
);
