// test_appex_core_dispatch_split_offline.cpp
// BOOTFAST-CORE-BUILD-DISPATCH-FIX1: Offline validation of dispatch split integration.
// No driver load, no IOCTL call, no runtime execution.
//
// Compile: cl /EHsc /Fe:test_appex_core_dispatch_split_offline.exe test_appex_core_dispatch_split_offline.cpp

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <windows.h>

static int g_total = 0, g_passed = 0, g_failed = 0;
#define TEST(name, expr) do { g_total++; printf("  TEST %s ... ", name); \
    if (expr) { printf("PASS\n"); g_passed++; } else { printf("FAIL\n"); g_failed++; } } while(0)

char* ReadFileIntoBuf(const char* path, size_t* outSize)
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
    if (outSize) *outSize = read;
    return buf;
}

void TestDispatchSplitArchitecture()
{
    printf("\n=== Dispatch Split Architecture ===\n");

    TEST("appex_ioctl_dispatch.c exists on disk",
         GetFileAttributesA("..\\..\\driver\\appexhyper\\appex_ioctl_dispatch.c") != INVALID_FILE_ATTRIBUTES);

    size_t sz = 0;
    char* driverBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\driver.c", &sz);
    TEST("driver.c readable", driverBuf != NULL);
    if (!driverBuf) return;

    TEST("driver.c #include 'appex_ioctl_dispatch.c' at end of file",
         strstr(driverBuf, "#include \"appex_ioctl_dispatch.c\"") != NULL);

    TEST("driver.c has forward declaration for AppexDispatchIoctl",
         strstr(driverBuf, "NTSTATUS AppexDispatchIoctl(") != NULL);

    // AppexDeviceControl thinness check
    const char* devCtrl = strstr(driverBuf, "NTSTATUS AppexDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp)");
    int thin = 0;
    if (devCtrl) {
        const char* brace = strchr(devCtrl, '{');
        if (brace) {
            const char* closeBrace = strchr(brace, '}');
            thin = (closeBrace && (size_t)(closeBrace - brace) < 1000) ? 1 : 0;
        }
    }
    TEST("AppexDeviceControl is thin wrapper (<1000 chars body)", thin == 1);
    free(driverBuf);

    size_t dispSz = 0;
    char* dispBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\appex_ioctl_dispatch.c", &dispSz);
    TEST("appex_ioctl_dispatch.c readable", dispBuf != NULL);
    if (!dispBuf) return;

    TEST("AppexDispatchIoctl defined in appex_ioctl_dispatch.c",
         strstr(dispBuf, "NTSTATUS AppexDispatchIoctl(") != NULL);
    free(dispBuf);

    size_t batSz = 0;
    char* batBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\build_driver.bat", &batSz);
    TEST("build_driver.bat readable", batBuf != NULL);
    if (!batBuf) return;

    // Check no separate compilation of appex_ioctl_dispatch.c
    const char* clLine = strstr(batBuf, "cl.exe");
    int hasSeparate = 0;
    while (clLine) {
        const char* nl = strchr(clLine, '\n');
        if (!nl) nl = clLine + strlen(clLine);
        char line[512];
        size_t len = (size_t)(nl - clLine);
        if (len > sizeof(line) - 1) len = sizeof(line) - 1;
        strncpy_s(line, sizeof(line), clLine, len);
        line[len] = 0;
        if (strstr(line, "appex_ioctl_dispatch.c")) { hasSeparate = 1; break; }
        clLine = strstr(nl, "cl.exe");
    }
    TEST("build_driver.bat does NOT compile appex_ioctl_dispatch.c separately", hasSeparate == 0);

    // Check cleanup step
    TEST("build_driver.bat has stale object cleanup step",
         strstr(batBuf, "Cleaning stale objects") != NULL);

    // Check link has no duplicate
    const char* linkStart = strstr(batBuf, "link.exe");
    TEST("link.exe command exists in build_driver.bat", linkStart != NULL);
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
        while ((q = strstr(q, "appex_bootfast_3c_minimal_vmcs.obj")) != NULL) { vmcsCount++; q++; }
        TEST("appex_bootfast_3c_minimal_vmcs.obj appears exactly once in link", vmcsCount == 1);
    }
    free(batBuf);
}

int main()
{
    printf("============================================================\n");
    printf("test_appex_core_dispatch_split_offline\n");
    printf("BOOTFAST-CORE-BUILD-DISPATCH-FIX1\n");
    printf("============================================================\n");
    TestDispatchSplitArchitecture();
    printf("\n============================================================\n");
    printf("Results: %d total, %d passed, %d failed\n", g_total, g_passed, g_failed);
    printf("============================================================\n");
    return g_failed > 0 ? 1 : 0;
}
