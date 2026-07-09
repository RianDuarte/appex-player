#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winioctl.h>

// Undefine Windows macros that conflict with appex enum labels
#pragma push_macro("ERROR")
#pragma push_macro("DEBUG")
#undef ERROR
#undef DEBUG

#include "AppexHyperClient.hpp"

#include "../../shared/appexhyper/appexhyper_contract.h"

#pragma pop_macro("ERROR")
#pragma pop_macro("DEBUG")

#include <cstdio>
#include <cstring>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace appex {

class AppexHyperClient::Impl {
public:
    HANDLE hDevice = INVALID_HANDLE_VALUE;
    bool available = false;

    std::string GetCurrentTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);
        std::tm bt;
        localtime_s(&bt, &in_time_t);
        std::ostringstream ss;
        ss << std::put_time(&bt, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    DriverStatusSnapshot BuildErrorSnapshot(uint32_t errCode, const char* errMsg) {
        DriverStatusSnapshot snap;
        snap.DriverAvailable = false;
        snap.DeviceOpen = false;
        snap.AbiOk = false;
        snap.LastErrorCode = errCode;
        snap.LastErrorMessage = errMsg ? errMsg : "unknown";
        snap.Timestamp = GetCurrentTimestamp();
        return snap;
    }
};

AppexHyperClient::AppexHyperClient()
    : m_impl(std::make_unique<Impl>()) {}

AppexHyperClient::~AppexHyperClient() {
    Close();
}

bool AppexHyperClient::Open() {
    if (m_impl->hDevice != INVALID_HANDLE_VALUE) {
        return true;
    }

    m_impl->hDevice = CreateFileW(
        APPEXHYPER_USER_PATH_W,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (m_impl->hDevice == INVALID_HANDLE_VALUE) {
        m_impl->available = false;
        return false;
    }

    m_impl->available = true;
    return true;
}

void AppexHyperClient::Close() {
    if (m_impl->hDevice != INVALID_HANDLE_VALUE) {
        CloseHandle(m_impl->hDevice);
        m_impl->hDevice = INVALID_HANDLE_VALUE;
    }
    m_impl->available = false;
}

bool AppexHyperClient::IsAvailable() const {
    return m_impl->available && m_impl->hDevice != INVALID_HANDLE_VALUE;
}

DriverStatusSnapshot AppexHyperClient::GetFullStatusSnapshot() {
    if (!IsAvailable()) {
        if (!Open()) {
            DWORD err = GetLastError();
            const char* msg;
            switch (err) {
                case ERROR_FILE_NOT_FOUND:
                    msg = "Driver not installed (service not created)";
                    break;
                case ERROR_ACCESS_DENIED:
                    msg = "Access denied (run as Administrator)";
                    break;
                case ERROR_SERVICE_DOES_NOT_EXIST:
                    msg = "Driver service does not exist";
                    break;
                default:
                    msg = "Cannot open device";
                    break;
            }
            return m_impl->BuildErrorSnapshot(err, msg);
        }
    }

    DriverStatusSnapshot snap;
    snap.Timestamp = m_impl->GetCurrentTimestamp();

    // BUILD_IDENTITY (0x900)
    {
        APPEXHYPER_BUILD_IDENTITY bi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_BUILD_IDENTITY,
            NULL, 0, &bi, sizeof(bi), &returned, NULL
        );
        if (!ok) {
            return m_impl->BuildErrorSnapshot(GetLastError(), "BUILD_IDENTITY failed");
        }
        snap.DriverName = bi.DriverName;
        snap.PhaseName = bi.PhaseName;
        snap.BuildId = bi.BuildId;
        snap.RuntimeAllowed = (bi.RuntimeAllowed != 0);
        snap.FinalHardBlock = (bi.FinalHardBlock != 0);
    }

    // PING (0x901)
    {
        APPEXHYPER_PING_RESULT pr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_PING,
            NULL, 0, &pr, sizeof(pr), &returned, NULL
        );
        if (ok) {
            snap.PingOk = (pr.PingOk != 0);
            snap.PingCounter = pr.Counter;
        }
    }

    // GET_VERSION (0x902)
    {
        APPEXHYPER_VERSION_RESULT vr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_GET_VERSION,
            NULL, 0, &vr, sizeof(vr), &returned, NULL
        );
        if (ok) {
            snap.VersionMajor = vr.Major;
            snap.VersionMinor = vr.Minor;
            snap.VersionPatch = vr.Patch;
        }
    }

    // GET_STATUS (0x906)
    {
        APPEXHYPER_STATUS_RESULT sr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_GET_STATUS,
            NULL, 0, &sr, sizeof(sr), &returned, NULL
        );
        if (ok) {
            snap.VmxEnabled = (sr.VmxEnabled != 0);
            snap.VmcsAllocated = (sr.VmcsAllocated != 0);
            snap.HyperPlatformLinked = (sr.HyperPlatformLinked != 0);
        }
    }

    // GET_SAFETY_FLAGS (0x907)
    {
        APPEXHYPER_SAFETY_FLAGS_RESULT sf;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_GET_SAFETY_FLAGS,
            NULL, 0, &sf, sizeof(sf), &returned, NULL
        );
        if (ok) {
            snap.AndroidBootAllowed = (sf.AndroidBootAllowed != 0);
        }
    }

    // GET_VMX_CAPABILITY (0x90A)
    {
        APPEXHYPER_VMX_CAPABILITY_RESULT vc;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_GET_VMX_CAPABILITY,
            NULL, 0, &vc, sizeof(vc), &returned, NULL
        );
        if (ok) {
            snap.VmxCapabilityQueried = true;
            snap.CpuidVmxSupported = (vc.CpuidVmxSupported != 0);
            snap.CpuidHypervisorPresent = (vc.CpuidHypervisorPresent != 0);
            snap.FeatureControlLocked = (vc.FeatureControlLocked != 0);
            snap.FeatureControlVmxOutsideSmx = (vc.FeatureControlVmxOutsideSmx != 0);
            snap.VmxBasicReadable = (vc.VmxBasicMsrReadable != 0);
            snap.VmxBasicRaw = vc.VmxBasicRaw;
            snap.VmxRevisionId = vc.VmxRevisionId;
            snap.VmxRegionSize = vc.VmxRegionSize;
            snap.VmxMemoryType = vc.VmxMemoryType;
            snap.VmxTrueControlsSupported = (vc.VmxTrueControlsSupported != 0);
            snap.VmxAllowedForNextPhase = (vc.VmxAllowedForNextPhase != 0);
        }
    }

    // GET_ABI_SUMMARY (0x909)
    {
        APPEXHYPER_ABI_SUMMARY abi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            m_impl->hDevice, IOCTL_APPEXHYPER_GET_ABI_SUMMARY,
            NULL, 0, &abi, sizeof(abi), &returned, NULL
        );
        if (ok) {
            snap.AbiOk = (abi.Magic == APPEXHYPER_CONTRACT_MAGIC)
                      && (abi.AbiVersion == APPEXHYPER_CONTRACT_ABI_VERSION)
                      && (abi.RuntimeAllowed == 0)
                      && (abi.FinalHardBlock == 1);
        }
    }

    snap.DriverAvailable = true;
    snap.DeviceOpen = true;
    snap.LastErrorCode = 0;
    snap.LastErrorMessage = "OK";

    return snap;
}

} // namespace appex
