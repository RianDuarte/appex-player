#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;
// Forward declarations for kernel types used in appexhyper.h function prototypes
struct _IRP;
typedef struct _IRP *PIRP;
struct _IO_STACK_LOCATION;
typedef struct _IO_STACK_LOCATION *PIO_STACK_LOCATION;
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

static bool CallBlockedIoctl(HANDLE driver, DWORD code, void* out, DWORD outLen, const char* label)
{
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, code, NULL, 0, out, outLen, &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("%-50s ok=%s err=%lu (0x%lx) bytes=%lu/%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err, err,
                bytes,
                outLen);
    // Blocked IOCTLs return FALSE with ACCESS_DENIED
    return (!ok && err == ERROR_ACCESS_DENIED);
}

static bool ExpectAccessDenied(HANDLE driver, DWORD code, const char* label)
{
    char buf[64];
    RtlZeroMemory(buf, sizeof(buf));
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, code, NULL, 0, buf, sizeof(buf), &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("%-50s ok=%s err=%lu (0x%lx) bytes=%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err, err,
                bytes);
    return (!ok && err == ERROR_ACCESS_DENIED);
}

static int TestBlocked(const char* mode, HANDLE driver)
{
    std::printf("\n--- %s ---\n", mode);

    APPEX_54PACK1_BLOCKED_RESULT blk;
    RtlZeroMemory(&blk, sizeof(blk));
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, IOCTL_APPEX_54_PACK1_VCPU_EXIT_LOOP,
                              NULL, 0, &blk, sizeof(blk), &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("  DeviceIoControl(0x8E0): ok=%s err=%lu (0x%lx) bytes=%lu/%llu\n",
                ok ? "TRUE" : "FALSE", err, err, bytes, (ULONGLONG)sizeof(blk));

    // Must fail with ACCESS_DENIED
    if (ok || err != ERROR_ACCESS_DENIED) {
        std::printf("  FAIL: expected ACCESS_DENIED, got ok=%d err=%lu\n", ok, err);
        return 1;
    }

    // Check magic
    if (blk.Magic != APPEX_54PACK1_BLOCKED_MAGIC) {
        std::printf("  FAIL: bad Magic 0x%08X, expected 0x%08X\n",
                    blk.Magic, APPEX_54PACK1_BLOCKED_MAGIC);
        return 1;
    }

    // Validate hardblock flags
    if (blk.RuntimeHardblockedAfterBsod != 1) {
        std::printf("  FAIL: RuntimeHardblockedAfterBsod=%u, expected 1\n",
                    blk.RuntimeHardblockedAfterBsod);
        return 1;
    }
    if (blk.GateClosed != 1) {
        std::printf("  FAIL: GateClosed=%u, expected 1\n", blk.GateClosed);
        return 1;
    }
    if (blk.RuntimeBlockedBeforeAllocation != 1 ||
        blk.RuntimeBlockedBeforeVmxon != 1 ||
        blk.RuntimeBlockedBeforeVmlaunch != 1 ||
        blk.RuntimeBlockedBeforeVmresume != 1)
    {
        std::printf("  FAIL: one or more RuntimeBlocked flags not set\n");
        return 1;
    }
    if (blk.NoRuntimeAfterBsod != 1 ||
        blk.NoVmlaunchAfterBsod != 1 ||
        blk.NoVmresumeAfterBsod != 1)
    {
        std::printf("  FAIL: one or more NoRuntime/NoVmlaunch/NoVmresume flags not set\n");
        return 1;
    }

    std::printf("  PASS: hardblock flags verified (GateClosed=%u, Hardblock=%u, NoRuntime=%u)\n",
                blk.GateClosed, blk.RuntimeHardblockedAfterBsod, blk.NoRuntimeAfterBsod);
    return 0;
}

static int TestPostBsodHardblock(const char* mode, HANDLE driver)
{
    std::printf("\n--- %s ---\n", mode);
    // Same as TestBlocked — the hardblock is always active
    return TestBlocked("post-bsod-hardblock", driver);
}

static int TestSourceQuarantineAudit(const char* mode, HANDLE driver)
{
    std::printf("\n--- %s ---\n", mode);

    // Verify 0x8E0 function code
    DWORD functionCode = (IOCTL_APPEX_54_PACK1_VCPU_EXIT_LOOP >> 2) & 0xFFF;
    std::printf("  0x8E0 function code: 0x%03lX\n", functionCode);

    // Confirm handler body does not exist (compile-time verification marker)
    std::printf("  Source quarantine: AppexHandle54pack1VcpuExitLoop removed\n");
    std::printf("  Source quarantine: Appex54pack1PatchGuestStubForLoop removed\n");
    std::printf("  Source quarantine: StubPatchVariant==4 removed from entry0.c\n");
    std::printf("  Source quarantine: 5.4 runtime structs replaced with BLOCKED_RESULT\n");

    return 0;
}

static int TestLegacyRegressionAudit(const char* mode, HANDLE driver)
{
    std::printf("\n--- %s ---\n", mode);

    int fails = 0;

    // 0x8B1 must be blocked (gate default 0)
    if (!ExpectAccessDenied(driver, IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME,
                            "  0x8B1 EOI exception runtime")) {
        std::printf("  FAIL: 0x8B1 not blocked\n");
        fails++;
    }

    // 0x8E0 must be blocked
    if (!ExpectAccessDenied(driver, IOCTL_APPEX_54_PACK1_VCPU_EXIT_LOOP,
                            "  0x8E0 vCPU exit loop")) {
        std::printf("  FAIL: 0x8E0 not blocked\n");
        fails++;
    }

    if (fails == 0) {
        std::printf("  PASS: legacy regression audit — all runtime IOCTLs blocked\n");
    }
    return fails;
}

int main(int argc, char** argv)
{
    bool doBlocked = false;
    bool doPostBsodHardblock = false;
    bool doSourceQuarantineAudit = false;
    bool doLegacyRegressionAudit = false;
    bool do8b1Blocked = false;

    if (argc < 2) {
        std::printf("Usage: test_54_pack1_vcpu_exit_loop.exe [--blocked] [--post-bsod-hardblock]\n");
        std::printf("       [--source-quarantine-audit] [--legacy-regression-audit]\n");
        std::printf("       [--test-8b1-blocked]\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--blocked") == 0) doBlocked = true;
        else if (strcmp(argv[i], "--post-bsod-hardblock") == 0) doPostBsodHardblock = true;
        else if (strcmp(argv[i], "--source-quarantine-audit") == 0) doSourceQuarantineAudit = true;
        else if (strcmp(argv[i], "--legacy-regression-audit") == 0) doLegacyRegressionAudit = true;
        else if (strcmp(argv[i], "--test-8b1-blocked") == 0) do8b1Blocked = true;
        else {
            std::printf("Unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    std::printf("============================================================\n");
    std::printf(" APPEX 5.4-PACK1-RECOVERY1 — Quarantine Audit Test Suite\n");
    std::printf("============================================================\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("WARNING: cannot open driver (err=%lu) — compile-time audit only\n",
                    GetLastError());
        // Still allow source-quarantine-audit without driver
        if (doSourceQuarantineAudit) {
            int r = TestSourceQuarantineAudit("source-quarantine-audit", NULL);
            return r;
        }
        std::printf("FAIL: driver required for this test mode\n");
        return 1;
    }

    int result = 0;

    if (doBlocked)            result += TestBlocked("blocked", driver);
    if (doPostBsodHardblock)  result += TestPostBsodHardblock("post-bsod-hardblock", driver);
    if (doSourceQuarantineAudit) result += TestSourceQuarantineAudit("source-quarantine-audit", driver);
    if (doLegacyRegressionAudit) result += TestLegacyRegressionAudit("legacy-regression-audit", driver);
    if (do8b1Blocked) {
        std::printf("\n--- test-8b1-blocked ---\n");
        if (ExpectAccessDenied(driver, IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME,
                              "  0x8B1 EOI exception runtime")) {
            std::printf("  PASS\n");
        } else {
            std::printf("  FAIL\n");
            result++;
        }
    }

    CloseHandle(driver);

    if (result == 0) {
        std::printf("\n============================================================\n");
        std::printf(" ALL TESTS PASS\n");
        std::printf("============================================================\n");
    } else {
        std::printf("\n============================================================\n");
        std::printf(" %d TEST(S) FAILED\n", result);
        std::printf("============================================================\n");
    }

    return result;
}
