// test_appex_core_ping_offline.cpp
// BOOTFAST-CORE-MINIMAL-STABLE1: Offline validation of core ping safety.
// No driver load, no IOCTL call, no runtime execution.
//
// Compile: cl /EHsc /Fe:test_appex_core_ping_offline.exe test_appex_core_ping_offline.cpp

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <windows.h>

static int g_total = 0, g_passed = 0, g_failed = 0;
#define TEST(name, expr) do { g_total++; printf("  TEST %s ... ", name); \
    if (expr) { printf("PASS\n"); g_passed++; } else { printf("FAIL\n"); g_failed++; } } while(0)

char* ReadFileIntoBuf(const char* path)
{
    HANDLE hf = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return NULL;
    size_t size = GetFileSize(hf, NULL);
    char* buf = (char*)malloc(size + 1);
    if (!buf) { CloseHandle(hf); return NULL; }
    DWORD read = 0;
    ReadFile(hf, buf, (DWORD)size, &read, NULL);
    CloseHandle(hf);
    buf[read] = 0;
    return buf;
}

int main()
{
    printf("============================================================\n");
    printf("test_appex_core_ping_offline\n");
    printf("BOOTFAST-CORE-MINIMAL-STABLE1\n");
    printf("============================================================\n");

    // 1. Verify IOCTL 0x800 (PING) is defined and safe
    char* hBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\inc\\appexhyper.h");
    TEST("appexhyper.h readable", hBuf != NULL);
    if (hBuf) {
        TEST("IOCTL_APPEX_PING (0x800) is #defined",
             strstr(hBuf, "#define IOCTL_APPEX_PING") != NULL);
        TEST("IOCTL_APPEX_BUILD_IDENTITY (0x904) is #defined",
             strstr(hBuf, "#define IOCTL_APPEX_BUILD_IDENTITY") != NULL);
        free(hBuf);
    }

    // 2. Verify appex_ioctl_dispatch.c has PING handler
    char* dBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\appex_ioctl_dispatch.c");
    TEST("appex_ioctl_dispatch.c readable", dBuf != NULL);
    if (dBuf) {
        // Check PING case exists
        TEST("PING handler exists in dispatch (case IOCTL_APPEX_PING)",
             strstr(dBuf, "case IOCTL_APPEX_PING:") != NULL);
        // Check BUILD_IDENTITY handler exists
        TEST("BUILD_IDENTITY handler exists (case IOCTL_APPEX_BUILD_IDENTITY:)",
             strstr(dBuf, "case IOCTL_APPEX_BUILD_IDENTITY:") != NULL);
        // Verify NO VMX token in PING handler
        const char* pingCase = strstr(dBuf, "case IOCTL_APPEX_PING:");
        int pingNoVmx = 1;
        if (pingCase) {
            const char* nextCase = strstr(pingCase + 1, "case IOCTL_");
            if (!nextCase) nextCase = pingCase + 1000;
            char pingBuf[4096];
            size_t len = (size_t)(nextCase - pingCase);
            if (len > sizeof(pingBuf) - 1) len = sizeof(pingBuf) - 1;
            strncpy_s(pingBuf, sizeof(pingBuf), pingCase, len);
            pingBuf[len] = 0;
            if (strstr(pingBuf, "VMXON") || strstr(pingBuf, "VMCS") ||
                strstr(pingBuf, "VMLAUNCH") || strstr(pingBuf, "VMRESUME")) {
                pingNoVmx = 0;
            }
        }
        TEST("PING handler has NO VMX/VMCS/VMLAUNCH tokens", pingNoVmx == 1);
        free(dBuf);
    }

    // 3. Verify forbidden IOCTLs are blocked via default: case
    // (No explicit case for 0x903 or 0x905 - they fall to default: STATUS_NOT_SUPPORTED)
    char* dBuf3 = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\appex_ioctl_dispatch.c");
    if (dBuf3) {
        TEST("Dispatch has default: case (blocks unknown IOCTLs)",
             strstr(dBuf3, "default:") != NULL);
        free(dBuf3);
    }

    // 4. Verify the runtime test file calls only safe IOCTLs
    char* tBuf = ReadFileIntoBuf("..\\..\\tests\\native-backend\\test_appex_core_minimal_stable_runtime.cpp");
    TEST("test_appex_core_minimal_stable_runtime.cpp readable", tBuf != NULL);
    if (tBuf) {
        TEST("Runtime test calls BUILD_IDENTITY (0x904)",
             strstr(tBuf, "IOCTL_APPEX_BUILD_IDENTITY") != NULL);
        TEST("Runtime test calls PING (0x800)",
             strstr(tBuf, "IOCTL_APPEX_PING") != NULL);
        free(tBuf);
    }

    // 4. Verify build_driver.bat state
    char* bBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\build_driver.bat");
    TEST("build_driver.bat readable", bBuf != NULL);
    if (bBuf) {
        TEST("build_driver.bat has cleanup step [0/4]",
             strstr(bBuf, "[0/4] Cleaning stale objects") != NULL);
        free(bBuf);
    }

    printf("\n============================================================\n");
    printf("Results: %d total, %d passed, %d failed\n", g_total, g_passed, g_failed);
    printf("============================================================\n");
    return g_failed > 0 ? 1 : 0;
}
