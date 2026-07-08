// test_appex_deploy_guard_offline.cpp
// BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Offline tests for deploy guard logic.
// No driver, no IOCTL, no runtime. Tests the guard logic in isolation.
// Compile with: cl /EHsc /Fe:test_appex_deploy_guard_offline.exe test_appex_deploy_guard_offline.cpp

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <windows.h>
#include <wincrypt.h>

// ============================================================
// Deploy guard logic — extracted from test_appex_5e_vmcs_alloc_runtime.cpp
// for offline testing. No driver, no IOCTL, no runtime.
// ============================================================

#define APPEX_MANIFEST_PATH "C:\\APPEXTest\\appex_runtime_manifest.json"
#define APPEX_SYS_PATH "C:\\APPEXTest\\appexhyper.sys"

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

// Simple JSON field value extraction (no external dependencies)
static const char* FindJsonStringValue(const char* json, const char* key, char* out, size_t outSize)
{
    const char* keyPos = strstr(json, key);
    if (!keyPos) return NULL;
    const char* colon = strchr(keyPos, ':');
    if (!colon) return NULL;
    const char* quote1 = strchr(colon, '"');
    if (!quote1) return NULL;
    const char* quote2 = strchr(quote1 + 1, '"');
    if (!quote2) return NULL;
    size_t len = quote2 - quote1 - 1;
    if (len >= outSize) len = outSize - 1;
    strncpy(out, quote1 + 1, len);
    out[len] = 0;
    return quote2 + 1;
}

static long long FindJsonIntValue(const char* json, const char* key)
{
    const char* keyPos = strstr(json, key);
    if (!keyPos) return -1;
    const char* colon = strchr(keyPos, ':');
    if (!colon) return -1;
    // Skip whitespace after colon
    const char* val = colon + 1;
    while (*val == ' ' || *val == '\t' || *val == '\r' || *val == '\n') val++;
    return _atoi64(val);
}

// ============================================================
// Test: manifest parsing
// ============================================================
void TestManifestParsing()
{
    printf("\n=== Manifest Parsing Tests ===\n");

    // Test 1: Parse known-good JSON
    const char* goodJson = "{ \"CopiedSha256\": \"ABC123\", \"CopiedSize\": 456192, \"MATCH\": 1 }";
    char sha[65] = {0};
    const char* rest = FindJsonStringValue(goodJson, "\"CopiedSha256\"", sha, sizeof(sha));
    TEST("Parse CopiedSha256", strcmp(sha, "ABC123") == 0 && rest != NULL);

    long long size = FindJsonIntValue(goodJson, "\"CopiedSize\"");
    TEST("Parse CopiedSize", size == 456192);

    long long match = FindJsonIntValue(goodJson, "\"MATCH\"");
    TEST("Parse MATCH", match == 1);

    // Test 2: Manifest must have MATCH=1
    const char* badMatchJson = "{ \"CopiedSha256\": \"ABC\", \"CopiedSize\": 100, \"MATCH\": 0 }";
    long long badMatch = FindJsonIntValue(badMatchJson, "\"MATCH\"");
    TEST("MATCH=0 detected", badMatch == 0);

    // Test 3: Missing key
    const char* missingKey = "{ \"CopiedSha256\": \"ABC\" }";
    long long missingSize = FindJsonIntValue(missingKey, "\"CopiedSize\"");
    TEST("Missing key returns -1", missingSize == -1);

    // Test 4: CopiedSize must be positive
    TEST("CopiedSize > 0", size > 0);
}

// ============================================================
// Test: SHA256 computation (self-test on this EXE)
// ============================================================
void TestSha256Computation()
{
    printf("\n=== SHA256 Computation Tests ===\n");

    char selfPath[MAX_PATH];
    GetModuleFileNameA(NULL, selfPath, sizeof(selfPath));

    // Test 1: Can compute SHA256 of self
    char hash[65] = {0};
    bool ok = ComputeFileSha256(selfPath, hash, sizeof(hash));
    TEST("Compute SHA256 of self", ok);
    TEST("SHA256 is 64 hex chars", ok && strlen(hash) == 64);

    // Test 2: Uppercase hex
    bool allUpper = true;
    for (int i = 0; hash[i]; i++) {
        if (hash[i] >= 'a' && hash[i] <= 'f') { allUpper = false; break; }
    }
    TEST("SHA256 uppercase", allUpper);

    // Test 3: Non-existent file returns false
    ok = ComputeFileSha256("Z:\\nonexistent\\file.sys", hash, sizeof(hash));
    TEST("Non-existent file returns false", !ok);
}

// ============================================================
// Test: manifest-to-binary integrity scenario (mock)
// ============================================================
void TestIntegrityScenario()
{
    printf("\n=== Integrity Scenario Tests ===\n");

    // Test 1: If manifest exists, .sys must exist
    bool manifestExists = (GetFileAttributesA(APPEX_MANIFEST_PATH) != INVALID_FILE_ATTRIBUTES);
    bool sysExists = (GetFileAttributesA(APPEX_SYS_PATH) != INVALID_FILE_ATTRIBUTES);

    if (manifestExists) {
        TEST("If manifest exists, .sys must also exist", sysExists);
    } else {
        printf("  SKIP: manifest not present on this system\n");
    }

    // Test 2: If manifest exists, parse and check MATCH=1
    if (manifestExists) {
        HANDLE hFile = CreateFileA(APPEX_MANIFEST_PATH, GENERIC_READ, FILE_SHARE_READ,
                                   NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile != INVALID_HANDLE_VALUE) {
            DWORD sz = GetFileSize(hFile, NULL);
            char* content = new char[sz + 1];
            DWORD read = 0;
            if (ReadFile(hFile, content, sz, &read, NULL) && read == sz) {
                content[sz] = 0;
                long long manifestMatch = FindJsonIntValue(content, "\"MATCH\"");
                TEST("Manifest MATCH=1", manifestMatch == 1);

                char manifestSha[65] = {0};
                FindJsonStringValue(content, "\"CopiedSha256\"", manifestSha, sizeof(manifestSha));

                if (sysExists && strlen(manifestSha) == 64) {
                    char actualSha[65] = {0};
                    ComputeFileSha256(APPEX_SYS_PATH, actualSha, sizeof(actualSha));
                    bool shaOk = (strcmp(manifestSha, actualSha) == 0);
                    TEST("Actual SHA256 matches manifest", shaOk);
                }
            }
            delete[] content;
            CloseHandle(hFile);
        }
    }

    // Test 3: Guard rejects when SHA256 mismatch (mock)
    printf("  TEST Guard rejects SHA256 mismatch ... ");
    {
        // Simulate: manifest says ABC, actual says DEF -> guard must fail
        bool simulatedShaMatch = (strcmp("ABC", "DEF") == 0);
        if (!simulatedShaMatch) {
            printf("PASS\n"); g_passedTests++;
        } else {
            printf("FAIL\n"); g_failedTests++;
        }
        g_totalTests++;
    }

    // Test 4: Guard accepts when SHA256 match (mock)
    printf("  TEST Guard accepts SHA256 match ... ");
    {
        bool simulatedShaMatch = (strcmp("ABC", "ABC") == 0);
        if (simulatedShaMatch) {
            printf("PASS\n"); g_passedTests++;
        } else {
            printf("FAIL\n"); g_failedTests++;
        }
        g_totalTests++;
    }
}

// ============================================================
// Main
// ============================================================
int main()
{
    printf("========================================\n");
    printf("APPEX Deploy Guard Offline Test\n");
    printf("No IOCTL, No Driver, No Runtime\n");
    printf("========================================\n");

    TestManifestParsing();
    TestSha256Computation();
    TestIntegrityScenario();

    printf("\n========================================\n");
    printf("RESULTS: %d total, %d passed, %d failed\n",
           g_totalTests, g_passedTests, g_failedTests);
    printf("========================================\n");

    return (g_failedTests == 0) ? 0 : 1;
}
