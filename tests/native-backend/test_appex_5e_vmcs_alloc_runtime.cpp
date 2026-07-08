#include <cstdio>
#include <cstring>
#include <windows.h>
#include <wincrypt.h>
#include "../../driver/appexhyper/inc/appex_5e_vmcs_alloc.h"
#include "../../driver/appexhyper/inc/appex_build_identity.h"

// BOOTFAST-5E-BUILD-ID-PROVENANCE1: Required phase name for this build
#define EXPECTED_BUILD_PHASE "BOOTFAST-5E-BUILD-ID-PROVENANCE1"

// BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Required paths
#define APPEX_MANIFEST_PATH "C:\\APPEXTest\\appex_runtime_manifest.json"
#define APPEX_SYS_PATH "C:\\APPEXTest\\appexhyper.sys"
#define APPEX_SERVICE_NAME L"APPEXHyper"

static const char* g_DevicePath = "\\\\.\\AppexHyper";

// BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Compute SHA256 of a file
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

// BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Read manifest file
static bool ReadManifestSha256(char* manifestSha256, size_t shaSize,
                               long long* manifestSize, long long* manifestMatch)
{
    HANDLE hFile = CreateFileA(APPEX_MANIFEST_PATH, GENERIC_READ, FILE_SHARE_READ,
                               NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    DWORD sz = GetFileSize(hFile, NULL);
    if (sz == INVALID_FILE_SIZE || sz == 0) { CloseHandle(hFile); return false; }

    char* content = new char[sz + 1];
    DWORD read = 0;
    BOOL ok = ReadFile(hFile, content, sz, &read, NULL);
    CloseHandle(hFile);
    if (!ok || read != sz) { delete[] content; return false; }
    content[sz] = 0;

    // Simple JSON field extraction (no dependency on full JSON parser)
    // Extract "CopiedSha256": "XXXX"
    const char* shaKey = "\"CopiedSha256\"";
    const char* shaPos = strstr(content, shaKey);
    if (!shaPos) { delete[] content; return false; }
    const char* colon = strchr(shaPos, ':');
    if (!colon) { delete[] content; return false; }
    const char* quote1 = strchr(colon, '"');
    if (!quote1) { delete[] content; return false; }
    const char* quote2 = strchr(quote1 + 1, '"');
    if (!quote2) { delete[] content; return false; }
    size_t len = quote2 - quote1 - 1;
    if (len >= shaSize) len = shaSize - 1;
    strncpy(manifestSha256, quote1 + 1, len);
    manifestSha256[len] = 0;

    // Extract "CopiedSize": NNN
    const char* sizeKey = "\"CopiedSize\"";
    const char* sizePos = strstr(content, sizeKey);
    if (sizePos) {
        const char* sizeColon = strchr(sizePos, ':');
        if (sizeColon) *manifestSize = _atoi64(sizeColon + 1);
    }

    // Extract "MATCH": N
    const char* matchKey = "\"MATCH\"";
    const char* matchPos = strstr(content, matchKey);
    if (matchPos) {
        const char* matchColon = strchr(matchPos, ':');
        if (matchColon) *manifestMatch = _atoi64(matchColon + 1);
    }

    delete[] content;
    return true;
}

// BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Verify binary integrity before any IOCTL
static bool VerifyBinaryHardstop()
{
    printf("--- BINARY HARDSTOP GUARD ---\n");

    // 1. Check manifest exists
    if (GetFileAttributesA(APPEX_MANIFEST_PATH) == INVALID_FILE_ATTRIBUTES) {
        printf("BINARY_MISMATCH_HARDSTOP: Manifest not found at %s\n", APPEX_MANIFEST_PATH);
        return false;
    }

    // 2. Read manifest SHA256
    char manifestSha256[65] = {0};
    long long manifestSize = 0;
    long long manifestMatch = 0;
    if (!ReadManifestSha256(manifestSha256, sizeof(manifestSha256), &manifestSize, &manifestMatch)) {
        printf("BINARY_MISMATCH_HARDSTOP: Failed to read manifest\n");
        return false;
    }

    printf("  Manifest CopiedSha256: %s\n", manifestSha256);
    printf("  Manifest CopiedSize  : %lld\n", manifestSize);
    printf("  Manifest MATCH       : %lld\n", manifestMatch);

    // 3. Check .sys exists
    if (GetFileAttributesA(APPEX_SYS_PATH) == INVALID_FILE_ATTRIBUTES) {
        printf("BINARY_MISMATCH_HARDSTOP: Binary not found at %s\n", APPEX_SYS_PATH);
        return false;
    }

    // 4. Compute actual SHA256
    char actualSha256[65] = {0};
    if (!ComputeFileSha256(APPEX_SYS_PATH, actualSha256, sizeof(actualSha256))) {
        printf("BINARY_MISMATCH_HARDSTOP: Failed to compute SHA256 of %s\n", APPEX_SYS_PATH);
        return false;
    }

    // 5. Compare
    printf("  Actual SHA256        : %s\n", actualSha256);

    bool shaMatch = (strcmp(manifestSha256, actualSha256) == 0);
    if (!shaMatch) {
        printf("BINARY_MISMATCH_HARDSTOP: SHA256 mismatch!\n");
        printf("  Manifest: %s\n", manifestSha256);
        printf("  Actual  : %s\n", actualSha256);
        return false;
    }

    // 6. Verify service BINARY_PATH_NAME if service exists
    SC_HANDLE scm = OpenSCManager(NULL, NULL, SC_MANAGER_CONNECT);
    if (scm) {
        SC_HANDLE svc = OpenServiceW(scm, APPEX_SERVICE_NAME, SERVICE_QUERY_CONFIG);
        if (svc) {
            DWORD bufSize = 0;
            QueryServiceConfigW(svc, NULL, 0, &bufSize);
            if (GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
                LPQUERY_SERVICE_CONFIGW cfg = (LPQUERY_SERVICE_CONFIGW)new BYTE[bufSize];
                if (QueryServiceConfigW(svc, cfg, bufSize, &bufSize)) {
                    wchar_t expectedPath[260];
                    swprintf(expectedPath, L"\\??\\%hs", APPEX_SYS_PATH);
                    bool pathMatch = (wcsstr(cfg->lpBinaryPathName, L"appexhyper.sys") != NULL);
                    printf("  Service BINARY_PATH_NAME: %ws\n", cfg->lpBinaryPathName);
                    printf("  Service path contains appexhyper.sys: %s\n", pathMatch ? "YES" : "NO");
                    if (cfg->lpBinaryPathName[0] != L'\0' && !pathMatch) {
                        printf("BINARY_MISMATCH_HARDSTOP: BINARY_PATH_NAME does not point to appexhyper.sys\n");
                        delete[] cfg;
                        CloseServiceHandle(svc);
                        CloseServiceHandle(scm);
                        return false;
                    }
                }
                delete[] cfg;
            }
            CloseServiceHandle(svc);
        }
        CloseServiceHandle(scm);
    }

    printf("--- BINARY HARDSTOP GUARD: PASS ---\n");
    return true;
}

static HANDLE OpenDevice() {
    HANDLE h = CreateFileA(g_DevicePath,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    if (h == INVALID_HANDLE_VALUE) printf("ERROR: Cannot open device (code=%lu)\n", GetLastError());
    return h;
}

// BOOTFAST-5E-BUILD-ID-PROVENANCE1: Verify build identity before any runtime IOCTL.
// Returns false if identity check fails (runtime ABORTED).
static bool CheckBuildIdentity(HANDLE h)
{
    APPEX_BUILD_IDENTITY id;
    memset(&id, 0, sizeof(id));
    DWORD br = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_BUILD_IDENTITY,
                              NULL, 0, &id, sizeof(id), &br, NULL);
    if (!ok) {
        printf("BUILD_IDENTITY: DeviceIoControl FAILED (code=%lu)\n", GetLastError());
        return false;
    }

    printf("BUILD_IDENTITY: Phase=%s Ver=%u.%u.%u Runtime=%u Block=%u\n",
           id.PhaseName, id.BuildIdMajor, id.BuildIdMinor, id.BuildIdPatch,
           id.RuntimeAllowed, id.FinalHardBlock);

    if (strcmp(id.PhaseName, EXPECTED_BUILD_PHASE) != 0) {
        printf("BUILD_IDENTITY: Phase mismatch! Expected=%s Got=%s\n",
               EXPECTED_BUILD_PHASE, id.PhaseName);
        return false;
    }

    if (id.RuntimeAllowed != 0) {
        printf("BUILD_IDENTITY: RuntimeAllowed=%u (expected 0 before explicit enable)\n",
               id.RuntimeAllowed);
        return false;
    }

    if (id.FinalHardBlock != 1) {
        printf("BUILD_IDENTITY: FinalHardBlock=%u (expected 1)\n",
               id.FinalHardBlock);
        return false;
    }

    printf("BUILD_IDENTITY: PASS - identity verified\n");
    return true;
}

static void Print(const char* lbl, const APPEX_5E_VMCS_ALLOC_RESULT* r) {
    printf("%s: en=%u blk=%u cyc=%u/%u/%u vmxon=%u/%u vmxoff=%u/%u "
           "vmptr=%u vmclr=%u vmrd=%u vmwr=%u vml=%u vmr=%u "
           "vbR=%u rev=%04x aloc=%u/%u sz=%u aln=%u zero=%u "
           "revW=%u revM=%u abort=%u phys=%u free=%u/%u "
           "cln=%u/%u fin=%u/%u err=%u/%u\n",
        lbl, r->RuntimeEnabled, r->BlockedByGate,
        r->CyclesRequested, r->CyclesAttempted, r->CyclesSucceeded,
        r->VmxonAttempted, r->VmxonSucceeded, r->VmxoffAttempted, r->VmxoffSucceeded,
        r->VmptrldAttempted, r->VmclearAttempted, r->VmreadAttempted, r->VmwriteAttempted,
        r->VmlaunchAttempted, r->VmresumeAttempted,
        r->VmxBasicRead, r->VmxBasicRevisionId,
        r->VmcsAllocAttempted, r->VmcsAllocSucceeded,
        r->VmcsRegionSize, r->VmcsRegionAligned4K, r->VmcsRegionZeroed,
        r->VmcsRevisionWritten, r->VmcsRevisionMatchesBasic,
        r->VmcsAbortIndicatorZero, r->VmcsPhysicalCaptured,
        r->VmcsFreeAttempted, r->VmcsFreeSucceeded,
        r->CleanupAttempted, r->CleanupSucceeded,
        r->FinalAllow, r->FinalHardBlock, r->ErrorStage, r->ErrorCode);
}

static bool CheckBlocked(const APPEX_5E_VMCS_ALLOC_RESULT* r) {
    return r->VmxonAttempted==0 && r->VmxoffAttempted==0 &&
           r->VmptrldAttempted==0 && r->VmclearAttempted==0 &&
           r->VmreadAttempted==0 && r->VmwriteAttempted==0 &&
           r->VmlaunchAttempted==0 && r->VmresumeAttempted==0 &&
           r->VmcsAllocAttempted==0 && r->FinalAllow==0 && r->FinalHardBlock==1;
}

static bool CheckEnabled(const APPEX_5E_VMCS_ALLOC_RESULT* r) {
    bool ok = true;
    ok = ok && (r->CyclesAttempted==1) && (r->CyclesSucceeded==1);
    ok = ok && (r->VmxonAttempted==1) && (r->VmxonSucceeded==1);
    ok = ok && (r->VmxoffAttempted==1) && (r->VmxoffSucceeded==1);
    ok = ok && (r->VmptrldAttempted==0) && (r->VmclearAttempted==0);
    ok = ok && (r->VmreadAttempted==0) && (r->VmwriteAttempted==0);
    ok = ok && (r->VmlaunchAttempted==0) && (r->VmresumeAttempted==0);
    ok = ok && (r->VmxBasicRead==1) && (r->VmxBasicRevisionId!=0);
    ok = ok && (r->VmcsAllocAttempted==1) && (r->VmcsAllocSucceeded==1);
    ok = ok && (r->VmcsRegionSize==4096) && (r->VmcsRegionAligned4K==1) && (r->VmcsRegionZeroed==1);
    ok = ok && (r->VmcsRevisionWritten==1) && (r->VmcsRevisionMatchesBasic==1);
    ok = ok && (r->VmcsAbortIndicatorZero==1) && (r->VmcsPhysicalCaptured==1);
    ok = ok && (r->VmcsFreeAttempted==1) && (r->VmcsFreeSucceeded==1);
    ok = ok && (r->CleanupAttempted==1) && (r->CleanupSucceeded==1);
    ok = ok && (r->FinalAllow==0) && (r->FinalHardBlock==1) && (r->ErrorStage==0);
    return ok;
}

static bool Run(const char* mode, unsigned int en) {
    // BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1: Verify binary BEFORE any IOCTL.
    if (!VerifyBinaryHardstop()) {
        printf("BINARY_MISMATCH_HARDSTOP: Aborting - refusing to call any IOCTL\n");
        return false;
    }

    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;

    // BOOTFAST-5E-BUILD-ID-PROVENANCE1: Verify identity BEFORE runtime IOCTL.
    if (!CheckBuildIdentity(h)) {
        printf("ABORT: Build identity check failed - refusing to call IOCTL 0x903\n");
        CloseHandle(h);
        return false;
    }

    APPEX_5E_VMCS_ALLOC_INPUT inp; memset(&inp,0,sizeof(inp));
    inp.Version=1; inp.Size=sizeof(inp); inp.RuntimeEnableOnce=en; inp.RequestedCycles=1;
    APPEX_5E_VMCS_ALLOC_RESULT res; memset(&res,0,sizeof(res));
    DWORD br=0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_5E_VMCS_ALLOC, &inp,sizeof(inp), &res,sizeof(res), &br, NULL);
    CloseHandle(h);
    if (!ok) { printf("%s: DeviceIoControl FAILED (code=%lu)\n", mode, GetLastError()); return false; }
    bool pass = (en==0) ? CheckBlocked(&res) : CheckEnabled(&res);
    Print(mode, &res);
    printf("%s: %s\n", mode, pass?"PASS":"FAIL");
    return pass;
}

int main(int argc, char** argv) {
    const char* mode = (argc>=2) ? argv[1] : "--full";
    bool pass = false;
    if (strcmp(mode,"--blocked-first")==0) pass = Run("BLOCKED_FIRST",0);
    else if (strcmp(mode,"--enabled-once")==0) pass = Run("ENABLED_ONCE",1);
    else if (strcmp(mode,"--full")==0) pass = Run("BLOCKED_FIRST",0);
    else { printf("Usage: ... [--blocked-first|--enabled-once|--full]\n"); return 1; }
    printf("%s\n", pass?"PASS":"FAIL");
    return pass?0:1;
}
