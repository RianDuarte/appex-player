#pragma once

#include "appex_vmx_frame.h"

#ifdef __cplusplus
extern "C" {
#endif

VOID
AppexVmxSaveGprsToFrameAsm(
    PAPPEX_VMX_GPR_FRAME Frame
);

VOID
AppexVmxRestoreGprsFromFrameAsm(
    PAPPEX_VMX_GPR_FRAME Frame
);

VOID
AppexVmxExitFrameStubDraftAsm(
    VOID
);

VOID
AppexVmxEntryFrameStubDraftAsm(
    VOID
);

#ifdef __cplusplus
}
#endif
