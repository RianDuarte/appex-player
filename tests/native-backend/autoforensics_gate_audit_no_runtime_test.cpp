#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver()
{
    return CreateFileA("\\\\.\\AppexHyper",
                       GENERIC_READ | GENERIC_WRITE,
                       0,
                       NULL,
                       OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL,
                       NULL);
}

static bool CallIoctl(HANDLE driver, DWORD code, void* out, DWORD outLen, const char* label)
{
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, code, NULL, 0, out, outLen, &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("%-44s ok=%s err=%lu bytes=%lu/%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err,
                bytes,
                outLen);
    return ok && bytes == outLen;
}

int main()
{
    DWORD auditFunction = (IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME >> 2) & 0xFFF;
    DWORD recorderFunction = (IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY >> 2) & 0xFFF;
    bool pass = true;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8R-BSOD1 Autoforensics Audit No-Runtime Test\n");
    std::printf(" Audit IOCTL: 0x%03lX Recorder IOCTL: 0x%03lX\n",
                auditFunction,
                recorderFunction);
    std::printf(" Runtime IOCTL 0x857 is not executed by this test.\n");
    std::printf("============================================================\n\n");

    if (auditFunction != 0x858 || recorderFunction != 0x859) {
        std::printf("FAIL: unexpected IOCTL encoding audit=0x%lX recorder=0x%lX\n",
                    auditFunction,
                    recorderFunction);
        return 2;
    }

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    APPEX_48R_AUTOFORENSICS_AUDIT_RESULT audit = {};
    pass = CallIoctl(driver,
                     IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME,
                     &audit,
                     sizeof(audit),
                     "48R_AUTOFORENSICS_AUDIT_NO_RUNTIME") && pass;

    std::printf("\n--- Audit ---\n");
    std::printf("  Runtime=%llu Vmxon=%llu Vmlaunch=%llu Vmresume=%llu\n",
                audit.Runtime,
                audit.Vmxon,
                audit.Vmlaunch,
                audit.Vmresume);
    std::printf("  TargetIoctl=0x%llX RuntimeGateBlocked=%llu ControlledBlockBeforeVmx=%llu\n",
                audit.TargetIoctl,
                audit.RuntimeGateBlocked,
                audit.ControlledBlockBeforeVmx);
    std::printf("  FlightRecorderPresent=%llu FlightRecorderSizeOk=%llu\n",
                audit.FlightRecorderPresent,
                audit.FlightRecorderSizeOk);
    std::printf("  LastIoctl=0x%llX LastStep=%llu LastFailureMask=0x%llX LastVmInstructionError=%llu\n",
                audit.LastIoctl,
                audit.LastStep,
                audit.LastFailureMask,
                audit.LastVmInstructionError);
    std::printf("  AutopilotScriptExpected=%llu LastRuntimeJsonExpected=%llu RequiredAuditBeforeUnblock=%llu\n",
                audit.AutopilotScriptExpected,
                audit.LastRuntimeJsonExpected,
                audit.RequiredAuditBeforeUnblock);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", audit.FailureMask, audit.Flags);

    pass = (audit.Runtime == 0) && pass;
    pass = (audit.Vmxon == 0 && audit.Vmlaunch == 0 && audit.Vmresume == 0) && pass;
    pass = (audit.TargetIoctl == 0x857ULL) && pass;
    pass = (audit.RuntimeGateBlocked == 1 && audit.ControlledBlockBeforeVmx == 1) && pass;
    pass = (audit.FlightRecorderPresent == 1 && audit.FlightRecorderSizeOk == 1) && pass;
    pass = (audit.AutopilotScriptExpected == 1 &&
            audit.LastRuntimeJsonExpected == 1 &&
            audit.RequiredAuditBeforeUnblock == 1) && pass;
    pass = (audit.FailureMask == 0 &&
            (audit.Flags & APPEX_48R_AUTOFORENSICS_FLAG_FINAL_PASS) != 0) && pass;

    APPEX_RUNTIME_FLIGHT_RECORDER recorder = {};
    pass = CallIoctl(driver,
                     IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY,
                     &recorder,
                     sizeof(recorder),
                     "RUNTIME_FLIGHT_RECORDER_QUERY") && pass;

    std::printf("\n--- Flight Recorder ---\n");
    std::printf("  Size=%u Version=%u LastIoctl=0x%llX LastPhase=%s LastRuntimeName=%s\n",
                recorder.Size,
                recorder.Version,
                recorder.LastIoctl,
                recorder.LastPhase,
                recorder.LastRuntimeName);
    std::printf("  LastStep=%llu LastExitCount=%llu LastExitReason=0x%llX LastGuestRip=0x%llX\n",
                recorder.LastStep,
                recorder.LastExitCount,
                recorder.LastExitReason,
                recorder.LastGuestRip);
    std::printf("  LastVmresumeCount=%llu Attempted=%llu Succeeded=%llu\n",
                recorder.LastVmresumeCount,
                recorder.LastVmresumeAttempted,
                recorder.LastVmresumeSucceeded);
    std::printf("  LastFailurePoint=%llu LastFailureMask=0x%llX LastVmInstructionError=%llu\n",
                recorder.LastFailurePoint,
                recorder.LastFailureMask,
                recorder.LastVmInstructionError);

    pass = (recorder.Size == sizeof(APPEX_RUNTIME_FLIGHT_RECORDER)) && pass;
    pass = (recorder.Version == 1) && pass;

    CloseHandle(driver);

    std::printf("\n=== 4.8R-BSOD1 AUTOFORENSICS AUDIT %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
