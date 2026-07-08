// test_appex_build_link_sanity_offline.cpp
// BOOTFAST-CORE-BUILD-DISPATCH-FIX1: Offline validation of build/link sanity.
// No driver load, no IOCTL call, no runtime execution.
//
// Compile: cl /EHsc /Fe:test_appex_build_link_sanity_offline.exe test_appex_build_link_sanity_offline.cpp

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <windows.h>

static int g_total = 0, g_passed = 0, g_failed = 0;
#define TEST(name, expr) do { g_total++; printf("  TEST %s ... ", name); \
    if (expr) { printf("PASS\n"); g_passed++; } else { printf("FAIL\n"); g_failed++; } } while(0)

void TestBuildScriptSanity()
{
    printf("\n=== Build Script Sanity ===\n");

    // Read build_driver.bat into buffer
    HANDLE hf = CreateFileA("..\\..\\driver\\appexhyper\\build_driver.bat",
        GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) { TEST("build_driver.bat open", false); return; }
    char buf[131072];
    DWORD read = 0;
    ReadFile(hf, buf, (DWORD)(sizeof(buf) - 1), &read, NULL);
    CloseHandle(hf);
    buf[read] = 0;

    // 1. Check that there is no stale appex_ioctl_dispatch.c compilation
    int hasDirectCompile = 0;
    const char* p = buf;
    while ((p = strstr(p, "cl.exe")) != NULL) {
        const char* nl = strchr(p, '\n');
        if (!nl) nl = p + strlen(p);
        char line[512];
        size_t len = (size_t)(nl - p);
        if (len > sizeof(line) - 1) len = sizeof(line) - 1;
        strncpy_s(line, sizeof(line), p, len);
        line[len] = 0;
        if (strstr(line, "appex_ioctl_dispatch.c") != NULL) {
            hasDirectCompile = 1;
        }
        p = nl;
    }
    TEST("No cl.exe line compiles appex_ioctl_dispatch.c directly", hasDirectCompile == 0);

    // 2. Check that appex_bootfast_3c_minimal_vmcs.obj appears exactly once in link
    const char* linkStart = strstr(buf, "link.exe");
    TEST("link.exe command exists", linkStart != NULL);
    if (linkStart) {
        const char* libpath = strstr(linkStart, "/LIBPATH:");
        const char* linkEnd = libpath ? libpath : linkStart + strlen(linkStart);
        char linkBuf[65536];
        size_t linkLen = (size_t)(linkEnd - linkStart);
        if (linkLen > sizeof(linkBuf) - 1) linkLen = sizeof(linkBuf) - 1;
        strncpy_s(linkBuf, sizeof(linkBuf), linkStart, linkLen);
        linkBuf[linkLen] = 0;

        int vmcsCount = 0;
        const char* q = linkBuf;
        while ((q = strstr(q, "appex_bootfast_3c_minimal_vmcs.obj")) != NULL) {
            vmcsCount++;
            q++;
        }
        TEST("appex_bootfast_3c_minimal_vmcs.obj not duplicated in link", vmcsCount <= 1);

        // 3. Check that driver.obj is not duplicated in link
        int driverCount = 0;
        q = linkBuf;
        while ((q = strstr(q, "driver.obj")) != NULL) {
            driverCount++;
            q++;
        }
        TEST("driver.obj not duplicated in link", driverCount <= 1);
    }

    // 4. Check that build output directory structure exists
    TEST("x64\\Release mkdir exists in script",
         strstr(buf, "if not exist \"%BLD%\" mkdir \"%BLD%\"") != NULL);
    TEST("build mkdir exists in script",
         strstr(buf, "if not exist build mkdir build") != NULL);

    // 5. Check cleanup step exists
    TEST("Cleanup step exists in script [0/4]",
         strstr(buf, "[0/4] Cleaning stale objects") != NULL);
}

void TestSysOutputExists()
{
    printf("\n=== sys Output Validation ===\n");

    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA("..\\..\\driver\\appexhyper\\build\\appexhyper.sys", &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        TEST("build\\appexhyper.sys exists", false);
        return;
    }
    FindClose(hFind);

    TEST("build\\appexhyper.sys exists", true);
    TEST("build\\appexhyper.sys is not zero bytes", findData.nFileSizeLow > 0 || findData.nFileSizeHigh > 0);
    printf("  Size: %u bytes\n", findData.nFileSizeLow);
}

int main()
{
    printf("============================================================\n");
    printf("test_appex_build_link_sanity_offline\n");
    printf("BOOTFAST-CORE-BUILD-DISPATCH-FIX1\n");
    printf("============================================================\n");

    TestBuildScriptSanity();
    TestSysOutputExists();

    printf("\n============================================================\n");
    printf("Results: %d total, %d passed, %d failed\n", g_total, g_passed, g_failed);
    printf("============================================================\n");
    return g_failed > 0 ? 1 : 0;
}
