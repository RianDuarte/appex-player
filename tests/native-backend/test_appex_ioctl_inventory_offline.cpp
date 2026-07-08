// test_appex_ioctl_inventory_offline.cpp
// BOOTFAST-CORE-BUILD-DISPATCH-FIX1: Offline IOCTL inventory validation.
// No driver load, no IOCTL call, no runtime execution.
//
// Compile: cl /EHsc /Fe:test_appex_ioctl_inventory_offline.exe test_appex_ioctl_inventory_offline.cpp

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

void TestIoctlCodes()
{
    printf("\n=== IOCTL Code Validation ===\n");

    char* hBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\inc\\appexhyper.h", NULL);
    TEST("appexhyper.h readable", hBuf != NULL);
    if (!hBuf) return;

    // IOCTLs that MUST be defined
    TEST("IOCTL 0x903 (5E) is defined in header", strstr(hBuf, "0x903") != NULL);
    TEST("IOCTL 0x905 (5E2) is defined in header", strstr(hBuf, "0x905") != NULL);
    TEST("IOCTL 0x8F2 (3B2 VMLAUNCH) is defined in header", strstr(hBuf, "0x8F2") != NULL);
    TEST("IOCTL 0x8F4 (3C PREFLIGHT) is defined in header", strstr(hBuf, "0x8F4") != NULL);
    TEST("IOCTL 0x904 (BUILD_IDENTITY) is defined in header", strstr(hBuf, "0x904") != NULL);
    TEST("IOCTL 0x800 (PING) is defined in header", strstr(hBuf, "0x800") != NULL);

    // IOCTLs that must NOT be defined (removed/blocked)
    // 0x8F3 appears only in comments, not in #define
    int has8F3define = 0;
    const char* p8F3 = strstr(hBuf, "0x8F3");
    while (p8F3) {
        // Check if this line has #define
        const char* lineStart = p8F3;
        while (lineStart > hBuf && *lineStart != '\n') lineStart--;
        if (*lineStart == '\n') lineStart++;
        if (strncmp(lineStart, "#define", 7) == 0) { has8F3define = 1; break; }
        p8F3 = strstr(p8F3 + 1, "0x8F3");
    }
    TEST("IOCTL 0x8F3 has no #define in header", has8F3define == 0);

    // 0x8F5 appears only in comments
    int has8F5define = 0;
    const char* p8F5 = strstr(hBuf, "0x8F5");
    while (p8F5) {
        const char* lineStart = p8F5;
        while (lineStart > hBuf && *lineStart != '\n') lineStart--;
        if (*lineStart == '\n') lineStart++;
        if (strncmp(lineStart, "#define", 7) == 0) { has8F5define = 1; break; }
        p8F5 = strstr(p8F5 + 1, "0x8F5");
    }
    TEST("IOCTL 0x8F5 has no #define in header", has8F5define == 0);
    free(hBuf);
}

void TestDispatchSafety()
{
    printf("\n=== Dispatch Safety ===\n");

    char* dBuf = ReadFileIntoBuf("..\\..\\driver\\appexhyper\\appex_ioctl_dispatch.c", NULL);
    TEST("appex_ioctl_dispatch.c readable", dBuf != NULL);
    if (!dBuf) return;

    TEST("AppexDispatchIoctl uses switch(ioctlCode)", strstr(dBuf, "switch (ioctlCode)") != NULL);

    // Find default: case within the switch body
    const char* sw = strstr(dBuf, "switch (ioctlCode)");
    int hasDefault = 0;
    if (sw) {
        const char* switchEnd = strstr(sw, "}");
        if (switchEnd) {
            // Search for default: between switch and its closing brace
            const char* def = strstr(sw, "default:");
            hasDefault = (def != NULL && def < switchEnd) ? 1 : 0;
        }
    }
    TEST("AppexDispatchIoctl has default: case (safety fallback)", hasDefault == 1);

    // Verify 0x903 handler is NOT in the dispatch directly (blocked via default)
    // The string "IOCTL_APPEX_5E_VMCS_ALLOC" should NOT appear in the switch cases
    // (it falls through to default: STATUS_NOT_SUPPORTED)
    int has903case = 0;
    if (sw) {
        const char* case903 = strstr(sw, "IOCTL_APPEX_5E_VMCS_ALLOC");
        if (case903 && case903 > sw && case903 < sw + 30000) has903case = 1;
    }
    TEST("IOCTL 0x903 has NO explicit case in dispatch (falls to default)", has903case == 0);
    free(dBuf);
}

int main()
{
    printf("============================================================\n");
    printf("test_appex_ioctl_inventory_offline\n");
    printf("BOOTFAST-CORE-BUILD-DISPATCH-FIX1\n");
    printf("============================================================\n");
    TestIoctlCodes();
    TestDispatchSafety();
    printf("\n============================================================\n");
    printf("Results: %d total, %d passed, %d failed\n", g_total, g_passed, g_failed);
    printf("============================================================\n");
    return g_failed > 0 ? 1 : 0;
}
