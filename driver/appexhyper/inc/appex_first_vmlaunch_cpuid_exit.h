#pragma once
#include "appex_device.h"
#include "appexhyper.h"

NTSTATUS AppexFirstVmlaunchCpuidExit(PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT Result);
NTSTATUS AppexQuery48aGuestStatePrelaunchAuditNoLaunch(PAPPEX_48A_GUEST_STATE_AUDIT Result);
