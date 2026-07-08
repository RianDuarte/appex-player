// test_appex_5e_runtime_hardstop_offline.cpp
// BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Offline tests for runtime hardstop guard.
// No driver, no IOCTL, no runtime. Tests the guard logic that prevents
// IOCTL calls when binary hash/path mismatch.
// Compile with: cl /EHsc /Fe:test_appex_5e_runtime_hardstop_offline.exe test_appex_5e_runtime_hardstop_offline.cpp

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <windows.h>
#include <wincrypt.h>

// ============================================================
// Guard logic extracted for offline testing
// ============================================================

#define APPEX_MANIFEST_PATH "C:\\APPEXTest\\appex_runtime_manifest.json"
#define APPEX_SYS_PATH "C:\\APPEXTest\\appexhyper.sys"
#define APPEX_SERVICE_NAME L"APPEXHyper"

static int g_totalTests = 0;
static int g_passedTests = 0;
static int g_failedTests = 0;

#define TEST(name, expr) do { \
    g_totalTests++; \
    printf("  TEST %s ... ", name); \
    if (expr) { printf("PASS\n"); g_passedTests++; } \
    else { printf("FAIL\n"); g_failedTests++; } \
} while(0)

static bool ComputeFileSha256(const char* path, char* hashOut, size_t hashOutSize)
{
    HANDLE hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    bool ok = false;
    BYTE buf[4096];
    DWORD read = 0;
    BYTE digest[32];
    DWORD digestLen = 32;

    if (CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT) &&
        CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
        while (ReadFile(hFile, buf, sizeof(buf), &read, NULL) && read > 0) {
            CryptHashData(hHash, buf, read, 0);
        }
        if (CryptGetHashParam(hHash, HP_HASHVAL, digest, &digestLen, 0)) {
            for (DWORD i = 0; i < digestLen && i * 2 + 2 < hashOutSize; i++) {
                sprintf(hashOut + i * 2, "%02X", digest[i]);
            }
            ok = true;
        }
    }

    if (hHash) CryptDestroyHash(hHash);
    if (hProv) CryptReleaseContext(hProv, 0);
    CloseHandle(hFile);
    return ok;
}

// ============================================================
// Simulated guard function (mirrors VerifyBinaryHardstop logic)
// ============================================================
enum GuardResult {
    GUARD_PASS = 0,
    GUARD_FAIL_NO_MANIFEST = -1,
    GUARD_FAIL_MANIFEST_PARSE = -2,
    GUARD_FAIL_NO_SYS = -3,
    GUARD_FAIL_SHA256 = -4,
    GUARD_FAIL_SIZE = -5,
    GUARD_FAIL_BINARY_PATH = -6,
    GUARD_FAIL_MATCH = -7
};

static GuardResult SimulateGuard(const char* manifestContent, const char* mockSysHash,
                                  long long mockSysSize, int manifestMatch,
                                  const wchar_t* serviceBinaryPath)
{
    // Simulate VerifyBinaryHardstop logic
    if (!manifestContent || !manifestContent[0]) return GUARD_FAIL_NO_MANIFEST;

    // Parse manifest (simplified)
    if (!strstr(manifestContent, "\"CopiedSha256\"")) return GUARD_FAIL_MANIFEST_PARSE;

    // Check MATCH
    if (manifestMatch != 1) return GUARD_FAIL_MATCH;

    // Check SHA256
    if (!mockSysHash || !mockSysHash[0]) return GUARD_FAIL_NO_SYS;

    // Extract expected sha from manifest
    const char* shaKey = strstr(manifestContent, "\"CopiedSha256\"");
    if (!shaKey) return GUARD_FAIL_MANIFEST_PARSE;

    // Extract SHA256 value after "CopiedSha256": "XXX"
    const char* colon = strchr(shaKey, ':');
    if (!colon) return GUARD_FAIL_MANIFEST_PARSE;
    const char* quote1 = strchr(colon, '"');
    if (!quote1) return GUARD_FAIL_MANIFEST_PARSE;
    const char* quote2 = strchr(quote1 + 1, '"');
    if (!quote2) return GUARD_FAIL_MANIFEST_PARSE;
    size_t shaLen = quote2 - quote1 - 1;
    char manifestSha[256];
    if (shaLen >= sizeof(manifestSha)) return GUARD_FAIL_MANIFEST_PARSE;
    strncpy(manifestSha, quote1 + 1, shaLen);
    manifestSha[shaLen] = 0;

    // Compare SHA256
    if (strcmp(manifestSha, mockSysHash) != 0) return GUARD_FAIL_SHA256;

    // Size check
    if (mockSysSize <= 0) return GUARD_FAIL_SIZE;

    // Extract expected size from manifest and compare
    const char* sizeKey = strstr(manifestContent, "\"CopiedSize\"");
    if (sizeKey) {
        const char* sizeColon = strchr(sizeKey, ':');
        if (sizeColon) {
            long long expectedSize = _atoi64(sizeColon + 1);
            if (expectedSize != mockSysSize) return GUARD_FAIL_SIZE;
        }
    }

    // Binary path check (simplified)
    if (serviceBinaryPath && wcsstr(serviceBinaryPath, L"appexhyper.sys") == NULL) {
        return GUARD_FAIL_BINARY_PATH;
    }

    return GUARD_PASS;
}

// ============================================================
// Tests
// ============================================================
void TestGuardWithValidManifest()
{
    printf("\n=== Guard: Valid Manifest Tests ===\n");

    const char* validManifest =
        "{ \"CopiedSha256\": \"ABC123\", \"CopiedSize\": 456192, \"MATCH\": 1 }";

    GuardResult r = SimulateGuard(validManifest, "ABC123", 456192, 1, L"\\??\\C:\\APPEXTest\\appexhyper.sys");
    TEST("Valid manifest, matching hash -> PASS", r == GUARD_PASS);

    // SHA256 mismatch
    r = SimulateGuard(validManifest, "DEF456", 456192, 1, L"\\??\\C:\\APPEXTest\\appexhyper.sys");
    TEST("SHA256 mismatch -> FAIL_SHA256", r == GUARD_FAIL_SHA256);
}

void TestGuardWithMissingManifest()
{
    printf("\n=== Guard: Missing Manifest Tests ===\n");

    GuardResult r = SimulateGuard("", NULL, 0, 0, NULL);
    TEST("Empty manifest -> NO_MANIFEST", r == GUARD_FAIL_NO_MANIFEST);

    r = SimulateGuard("{}", "ABC", 100, 0, NULL);
    TEST("Manifest without CopiedSha256 -> PARSE_FAIL", r == GUARD_FAIL_MANIFEST_PARSE);

    const char* manifestWithMatch0 =
        "{ \"CopiedSha256\": \"ABC\", \"CopiedSize\": 100, \"MATCH\": 0 }";
    r = SimulateGuard(manifestWithMatch0, "ABC", 100, 0, NULL);
    TEST("MATCH=0 -> FAIL_MATCH", r == GUARD_FAIL_MATCH);
}

void TestGuardWithServicePath()
{
    printf("\n=== Guard: Service Binary Path Tests ===\n");

    const char* validManifest =
        "{ \"CopiedSha256\": \"ABC\", \"CopiedSize\": 456192, \"MATCH\": 1 }";

    GuardResult r = SimulateGuard(validManifest, "ABC", 456192, 1,
                                   L"\\??\\C:\\APPEXTest\\appexhyper.sys");
    TEST("Service path correct -> PASS", r == GUARD_PASS);

    r = SimulateGuard(validManifest, "ABC", 456192, 1,
                       L"\\??\\C:\\OtherDir\\wrong_name.sys");
    TEST("Service path wrong -> FAIL_BINARY_PATH", r == GUARD_FAIL_BINARY_PATH);
}

void TestGuardSizeMismatch()
{
    printf("\n=== Guard: Size Mismatch Tests ===\n");

    const char* validManifest =
        "{ \"CopiedSha256\": \"ABC\", \"CopiedSize\": 456192, \"MATCH\": 1 }";

    GuardResult r = SimulateGuard(validManifest, "ABC", 0, 1, NULL);
    TEST("Size = 0 -> FAIL_SIZE", r == GUARD_FAIL_SIZE);

    r = SimulateGuard(validManifest, "ABC", -1, 1, NULL);
    TEST("Size = -1 (missing) -> FAIL_SIZE", r == GUARD_FAIL_SIZE);
}

void TestHardstopPreventsIoctl()
{
    printf("\n=== Hardstop Prevents IOCTL Tests ===\n");

    // Simulate the critical path: if guard fails, NO IOCTL should be called
    GuardResult r = SimulateGuard("", NULL, 0, 0, NULL);
    TEST("No manifest -> guard blocks IOCTL", r != GUARD_PASS);

    const char* mismatchManifest =
        "{ \"CopiedSha256\": \"ABC\", \"CopiedSize\": 456192, \"MATCH\": 1 }";
    r = SimulateGuard(mismatchManifest, "DEF", 456192, 1, NULL);
    TEST("Hash mismatch -> guard blocks IOCTL", r != GUARD_PASS);

    const char* match0Manifest =
        "{ \"CopiedSha256\": \"ABC\", \"CopiedSize\": 456192, \"MATCH\": 0 }";
    r = SimulateGuard(match0Manifest, "ABC", 456192, 0, NULL);
    TEST("MATCH=0 -> guard blocks IOCTL (even if hash is correct)", r != GUARD_PASS);
}

// ============================================================
// Main
// ============================================================
int main()
{
    printf("========================================\n");
    printf("APPEX 5E Runtime Hardstop Offline Test\n");
    printf("No IOCTL, No Driver, No Runtime\n");
    printf("========================================\n");

    TestGuardWithValidManifest();
    TestGuardWithMissingManifest();
    TestGuardWithServicePath();
    TestGuardSizeMismatch();
    TestHardstopPreventsIoctl();

    printf("\n========================================\n");
    printf("RESULTS: %d total, %d passed, %d failed\n",
           g_totalTests, g_passedTests, g_failedTests);
    printf("========================================\n");

    return (g_failedTests == 0) ? 0 : 1;
}
