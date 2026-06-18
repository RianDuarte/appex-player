// APPEXPlayer - WHPX Dynamic Load Test
// Compiles with MinGW g++ (no whpx.lib needed)
// Uses LoadLibrary/GetProcAddress to load WHPX at runtime
//
// Build:
//   g++ -o whpx_test_dynamic.exe whpx_test_dynamic.cpp -std=c++20
//
// Run:
//   whpx_test_dynamic.exe (Administrator recommended)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>

// WHPX function typedefs
typedef HRESULT (WINAPI* PFN_WHPXInitialize)(void);
typedef HRESULT (WINAPI* PFN_WHPXShutdown)(void);

// CPUID wrapper (portable, no intrinsics needed)
static void cpuid(int info[4], int leaf) {
#if defined(_MSC_VER)
    __cpuid(info, leaf);
#elif defined(__GNUC__) || defined(__clang__)
    __asm__ __volatile__(
        "cpuid"
        : "=a" (info[0]), "=b" (info[1]), "=c" (info[2]), "=d" (info[3])
        : "a" (leaf), "c" (0)
    );
#else
    info[0] = info[1] = info[2] = info[3] = 0;
#endif
}

// Diagnostic output
void PrintSystemInfo() {
    printf("=== System Information ===\n");

    // Check processor virtualization support
    int cpuInfo[4] = {0};
    cpuid(cpuInfo, 1);
    bool virtSupported = (cpuInfo[2] & (1 << 5)) != 0;  // Bit 5 of ECX = VMX
    printf("  CPU VMX: %s\n", virtSupported ? "SUPPORTED" : "NOT SUPPORTED");

    // Check if running in VM
    bool hypervisor = (cpuInfo[2] & (1 << 31)) != 0;  // Bit 31 of ECX = hypervisor
    printf("  Hypervisor: %s\n", hypervisor ? "DETECTED" : "NOT DETECTED");

    // Get Windows version via RtlGetVersion
    typedef long (WINAPI* PFN_RtlGetVersion)(PRTL_OSVERSIONINFOW);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (ntdll) {
        PFN_RtlGetVersion pfnRtl = (PFN_RtlGetVersion)
            GetProcAddress(ntdll, "RtlGetVersion");
        if (pfnRtl) {
            RTL_OSVERSIONINFOW ver = { sizeof(ver) };
            if (pfnRtl(&ver) == 0) {
                printf("  Windows: %lu.%lu (build %lu)\n",
                       (unsigned long)ver.dwMajorVersion,
                       (unsigned long)ver.dwMinorVersion,
                       (unsigned long)ver.dwBuildNumber);
            }
        }
    }

    printf("\n");
}

void PrintWhpxStatus() {
    printf("=== WHPX Status ===\n");

    // Check if whpx.dll exists
    HMODULE whpxMod = LoadLibraryW(L"whpx.dll");
    if (whpxMod) {
        printf("  whpx.dll: AVAILABLE\n");

        PFN_WHPXInitialize pfnInit = (PFN_WHPXInitialize)
            GetProcAddress(whpxMod, "WHPXInitialize");
        PFN_WHPXShutdown pfnShutdown = (PFN_WHPXShutdown)
            GetProcAddress(whpxMod, "WHPXShutdown");

        printf("  WHPXInitialize: %s\n", pfnInit ? "EXPORTED" : "MISSING");
        printf("  WHPXShutdown: %s\n", pfnShutdown ? "EXPORTED" : "MISSING");

        // Try to initialize WHPX
        if (pfnInit) {
            printf("\n  Attempting WHPXInitialize()...\n");
            HRESULT hr = pfnInit();
            if (SUCCEEDED(hr)) {
                printf("  RESULT: SUCCESS (WHPX is operational)\n");

                if (pfnShutdown) {
                    pfnShutdown();
                    printf("  WHPXShutdown() called\n");
                }
            } else {
                printf("  RESULT: FAILED (0x%08lX)\n", (unsigned long)hr);
                if (hr == 0x8007007E) {
                    printf("  Reason: WHPX not supported (module not found)\n");
                } else if (hr == 0x80070005) {
                    printf("  Reason: Access denied (not running as Admin?)\n");
                } else if (hr == 0x8007023E) {
                    printf("  Reason: WHPX not available (Hyper-V disabled?)\n");
                } else {
                    printf("  Reason: Unknown error code\n");
                }
            }
        }

        FreeLibrary(whpxMod);
    } else {
        DWORD err = GetLastError();
        printf("  whpx.dll: NOT FOUND (error %lu)\n", (unsigned long)err);
        printf("  WHPX is not available on this system.\n");
        printf("  To enable:\n");
        printf("    1. Enable Hyper-V in Windows Features\n");
        printf("    2. Or run: bcdedit /set hypervisorlaunchtype auto\n");
        printf("    3. Restart your computer\n");
    }

    printf("\n");
}

void PrintHyperVStatus() {
    printf("=== Hyper-V Detection ===\n");

    // Check via Windows Optional Feature
    // Use SC manager to check Hyper-V services
    SC_HANDLE scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (scm) {
        SC_HANDLE hvService = OpenServiceW(scm, L"hypervisor", SERVICE_QUERY_STATUS);
        if (hvService) {
            SERVICE_STATUS status;
            if (QueryServiceStatus(hvService, &status)) {
                const char* state = "Unknown";
                switch (status.dwCurrentState) {
                    case SERVICE_RUNNING: state = "RUNNING"; break;
                    case SERVICE_STOPPED: state = "STOPPED"; break;
                    case SERVICE_START_PENDING: state = "START_PENDING"; break;
                }
                printf("  Hyper-V Service: %s\n", state);
            }
            CloseServiceHandle(hvService);
        } else {
            DWORD err = GetLastError();
            if (err == ERROR_SERVICE_DOES_NOT_EXIST) {
                printf("  Hyper-V Service: NOT INSTALLED\n");
            } else {
                printf("  Hyper-V Service: CANNOT QUERY (error %lu)\n", (unsigned long)err);
            }
        }
        CloseServiceHandle(scm);
    } else {
        printf("  Cannot open Service Manager (error %lu)\n", (unsigned long)GetLastError());
    }

    // Check virtualization-based security
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SYSTEM\\CurrentControlSet\\Control\\DeviceGuard",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD value = 0, size = sizeof(value), type = 0;
        if (RegQueryValueExW(hKey, L"HypervisorEnforcedCodeIntegrity", NULL,
                &type, (LPBYTE)&value, &size) == ERROR_SUCCESS) {
            printf("  Hypervisor Enforced Code Integrity: %s\n",
                   value ? "ENABLED" : "DISABLED");
        }
        RegCloseKey(hKey);
    }

    printf("\n");
}

int main() {
    printf("========================================\n");
    printf(" APPEXPlayer - WHPX Real Test\n");
    printf(" Dynamic Load - Real Execution\n");
    printf("========================================\n\n");

    PrintSystemInfo();
    PrintHyperVStatus();
    PrintWhpxStatus();

    printf("========================================\n");
    printf(" TEST COMPLETE\n");
    printf("========================================\n\n");

    printf("Prerequisites for WHPX:\n");
    printf("  1. Windows 10 build 19041+ (20H1 or newer)\n");
    printf("  2. CPU with virtualization support (VMX/SVM)\n");
    printf("  3. Hyper-V enabled in Windows Features\n");
    printf("  4. Windows Hypervisor Platform (WHPX) enabled\n");
    printf("  5. Administrator privileges\n");
    printf("\n");

    printf("To enable WHPX:\n");
    printf("  PowerShell (Admin):\n");
    printf("    Enable-WindowsOptionalFeature -Online -FeatureName Microsoft-Hyper-V -All\n");
    printf("    Enable-WindowsOptionalFeature -Online -FeatureName HypervisorPlatform\n");
    printf("    Restart-Computer\n");
    printf("\n");

    printf("  OR via command line (Admin):\n");
    printf("    bcdedit /set hypervisorlaunchtype auto\n");
    printf("    dism /online /enable-feature /featurename:Microsoft-Hyper-V /all\n");
    printf("    dism /online /enable-feature /featurename:HypervisorPlatform\n");
    printf("    shutdown /r /t 0\n");

    // Return 1 if WHPX not available
    HMODULE whpxCheck = LoadLibraryW(L"whpx.dll");
    bool whpxAvailable = (whpxCheck != NULL);
    if (whpxCheck) FreeLibrary(whpxCheck);

    return whpxAvailable ? 0 : 1;
}
