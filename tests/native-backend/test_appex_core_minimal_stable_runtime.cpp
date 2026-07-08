// BOOTFAST-CORE-MINIMAL-STABLE1: Runtime test - Loaded driver, safe IOCTLs only
// No VMX, No Runtime IOCTLs, No 0x903/0x905/0x8F2/0x8F4
#include <windows.h>
#include <stdio.h>
#pragma comment(lib, "advapi32.lib")

#define IOCTL_APPEX_BUILD_IDENTITY CTL_CODE(0x22, 0x904, 0, 0)
#define IOCTL_APPEX_PING           CTL_CODE(0x22, 0x800, 0, 0)
#ifndef CTL_CODE
#define CTL_CODE(Dev, Func, Method, Access) (((Dev)<<16)|((Access)<<14)|((Func)<<2)|(Method))
#endif

#pragma pack(push,4)
typedef struct {
    unsigned int Version, Size, BuildVerified, BuildPhase[8];
    unsigned int BuildMajor, BuildMinor, BuildPatch;
    unsigned int RuntimeAllowed, FinalHardBlock, ErrorStage, ErrorCode;
    unsigned int Reserved[4];
} APPEX_BUILD_IDENTITY;

typedef struct {
    unsigned int Magic, DriverStatus, Reserved0;
    long long Timestamp;
    void *ProcessId, *ThreadId;
} APPEX_PING_OUTPUT;
#pragma pack(pop)

static bool PrintBuildIdentity(const char* label, const APPEX_BUILD_IDENTITY* r) {
    printf("%s:\n  Version=%u Size=%u BuildVerified=%u\n", label, r->Version, r->Size, r->BuildVerified);
    printf("  BuildPhase=%.8s BuildId=%u.%u.%u\n", (char*)r->BuildPhase, r->BuildMajor, r->BuildMinor, r->BuildPatch);
    printf("  RuntimeAllowed=%u FinalHardBlock=%u ErrorStage=%u ErrorCode=0x%x\n",
           r->RuntimeAllowed, r->FinalHardBlock, r->ErrorStage, r->ErrorCode);
    return true;
}

int main() {
    printf("=== APPEX CORE MINIMAL STABLE RUNTIME TEST ===\n");
    printf("No VMX, No Runtime IOCTLs, No 0x903/0x905/0x8F2/0x8F4\n\n");

    HANDLE h = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open device (error=%lu)\n", GetLastError());
        printf("Is appexhyper.sys loaded?\n");
        return 1;
    }
    printf("Device opened OK.\n\n");

    bool allPass = true;
    DWORD bytesRet = 0;
    BOOL ok;

    // 1. Build Identity (0x904)
    {
        APPEX_BUILD_IDENTITY id;
        memset(&id, 0, sizeof(id));
        ok = DeviceIoControl(h, IOCTL_APPEX_BUILD_IDENTITY, NULL, 0, &id, sizeof(id), &bytesRet, NULL);
        if (!ok) {
            printf("FAIL: BuildIdentity IOCTL failed (error=%lu)\n", GetLastError());
            allPass = false;
        } else {
            PrintBuildIdentity("BuildIdentity", &id);
            if (id.FinalHardBlock != 1) {
                printf("  FAIL: FinalHardBlock=%u (expected 1)\n", id.FinalHardBlock);
                allPass = false;
            } else {
                printf("  PASS: FinalHardBlock=1 (runtime blocked)\n");
            }
            if (id.ErrorStage != 0 || id.ErrorCode != 0) {
                printf("  FAIL: ErrorStage=%u ErrorCode=0x%x\n", id.ErrorStage, id.ErrorCode);
                allPass = false;
            } else {
                printf("  PASS: No errors\n");
            }
        }
    }

    // 2. Ping (0x800)
    {
        unsigned int inpMagic = 0x41505045;
        APPEX_PING_OUTPUT out;
        memset(&out, 0, sizeof(out));
        ok = DeviceIoControl(h, IOCTL_APPEX_PING, &inpMagic, sizeof(inpMagic), &out, sizeof(out), &bytesRet, NULL);
        if (!ok) {
            printf("FAIL: Ping IOCTL failed (error=%lu)\n", GetLastError());
            allPass = false;
        } else {
            printf("Ping: Magic=0x%08x Status=0x%x ProcessId=%p ThreadId=%p\n",
                   out.Magic, out.DriverStatus, out.ProcessId, out.ThreadId);
            if (out.Magic != 0x41505045) {
                printf("  FAIL: Bad magic\n");
                allPass = false;
            } else {
                printf("  PASS: Ping OK\n");
            }
        }
    }

    printf("\n=== TEST COMPLETE ===\n");
    printf("Result: %s\n", allPass ? "PASS" : "FAIL");
    CloseHandle(h);
    return allPass ? 0 : 1;
}
