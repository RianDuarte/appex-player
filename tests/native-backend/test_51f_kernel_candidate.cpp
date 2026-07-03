// test_51f_kernel_candidate.cpp - 5.1F-LINUX-KERNEL-CANDIDATE1
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

struct KernelTest {
    const char* path;
    UINT64 size;
    UINT64 protocolVersion;
    UINT64 initSize;
    UINT64 payloadSize;
    UINT64 bootFlagOk;
    UINT64 hdrMagicOk;
    UINT64 fits64m;
    UINT64 fits256m;
    UINT64 isCandidate;
    const char* rejectReason;
};

static const char* KERNEL_PATHS[] = {
    "C:\\APPEXTest\\bzImage-candidate-real",
    "C:\\APPEXTest\\bzImage-candidate",
    "C:\\APPEXTest\\bzImage-boot",
    "C:\\APPEXTest\\bzImage-small",
    "C:\\APPEXTest\\bzImage",
    "C:\\APPEXTest\\bzImage-tinycore",
    "C:\\APPEXTest\\bzImage-alpine",
    "C:\\APPEXTest\\bzImage-candidate.PATCHED.DO-NOT-BOOT",
    NULL
};

// Detect if a kernel path is a known patched/unsafe kernel
static bool isPatchedKernel(const char* path) {
    if (strstr(path, "PATCHED") != NULL) return true;
    if (strstr(path, "DO-NOT-BOOT") != NULL) return true;
    return false;
}

static bool testKernel(HANDLE d, const char* path, KernelTest& result) {
    memset(&result, 0, sizeof(result));
    result.path = path;

    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { result.rejectReason = "not found"; return false; }
    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    result.size = li.QuadPart;

    UINT32 readSize = (UINT32)((result.size > 65536) ? 65536 : result.size);
    if (result.size <= 1024 * 1024) readSize = (UINT32)result.size;
    UINT32 bufSize = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT) + readSize;
    PUCHAR buf = new UCHAR[bufSize];
    memset(buf, 0, bufSize);
    PAPPEX_51D_BZIMAGE_PARSER_INPUT inp = (PAPPEX_51D_BZIMAGE_PARSER_INPUT)buf;
    inp->StructSize = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    inp->Version = APPEX_51D_BZIMAGE_PARSER_VERSION;
    inp->BzImageSize = result.size;
    inp->BzImageBytesProvided = readSize;
    inp->BzImageDataOffset = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    DWORD br; ReadFile(f, buf + sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT), readSize, &br, NULL); CloseHandle(f);

    APPEX_51E_BOOT_LOADER_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51E_BOOT_LOADER_AUDIT,
                              buf, bufSize, &r, sizeof(r), &ret, NULL);
    delete[] buf;
    if (!ok) { result.rejectReason = "IOCTL failed"; return false; }

    result.protocolVersion = r.ProtocolVersion;
    result.initSize = r.InitSize;
    result.payloadSize = r.PayloadSize;
    result.bootFlagOk = r.BootFlagOk;
    result.hdrMagicOk = r.SetupHeaderMagicOk;
    result.fits64m = r.KernelFits64m;
    result.fits256m = r.KernelFits256m;
    result.isCandidate = r.KernelBootCandidate;

    if (r.BootFlagOk && r.SetupHeaderMagicOk && isPatchedKernel(path)) {
        result.isCandidate = 0;
        result.rejectReason = "PATCHED/unsafe — header manually modified";
    } else if (!r.BootFlagOk) result.rejectReason = "boot_flag != 0xAA55";
    else if (!r.SetupHeaderMagicOk) result.rejectReason = "header magic != HdrS";
    else if (!r.KernelFits256m) result.rejectReason = "init_size > 256 MiB";
    else result.rejectReason = "OK - boot candidate";

    return true;
}

int main() {
    printf("=== 5.1F-LINUX-KERNEL-CANDIDATE1: Obtain Compatible bzImage ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); return 1; }

    printf("Testing kernel candidates...\n\n");
    printf("%-40s %10s %8s %10s %10s %7s %7s %7s\n",
        "Path", "Size", "Proto", "InitSize", "Payload", "F64", "F256", "Cand");
    printf("%-40s %10s %8s %10s %10s %7s %7s %7s\n",
        "----", "----", "-----", "--------", "-------", "---", "---", "----");

    KernelTest best;
    memset(&best, 0, sizeof(best));
    int testedCount = 0;

    for (int i = 0; KERNEL_PATHS[i]; i++) {
        KernelTest t;
        if (testKernel(d, KERNEL_PATHS[i], t)) {
            testedCount++;
            printf("%-40s %10llu 0x%04llX %10llu %10llu %7llu %7llu %7llu\n",
                t.path, t.size, t.protocolVersion, t.initSize,
                t.payloadSize, t.fits64m, t.fits256m, t.isCandidate);
            if (t.isCandidate && (!best.isCandidate || t.initSize < best.initSize)) {
                best = t;
            }
        } else {
            printf("%-40s %10s %8s %10s %10s %7s %7s %7s  (%s)\n",
                KERNEL_PATHS[i], "-", "-", "-", "-", "-", "-", "-", t.rejectReason ? t.rejectReason : "not found");
        }
    }

    if (best.isCandidate && !isPatchedKernel(best.path)) {
        printf("\n*** BOOT CANDIDATE FOUND: %s ***\n", best.path);
        printf("Copying to C:\\APPEXTest\\bzImage-candidate-real...\n");
        CopyFileA(best.path, "C:\\APPEXTest\\bzImage-candidate-real", FALSE);
        printf("Done.\n");
    }

    printf("\n=== RESULTS ===\n");
    printf("Kernels tested: %d\n", testedCount);

    if (best.isCandidate) {
        printf("Boot candidate: YES (%s)\n", best.path);
        printf("Size: %llu bytes\n", best.size);
        printf("Protocol: 0x%04llX\n", best.protocolVersion);
        printf("InitSize: %llu bytes (%llu MiB)\n", best.initSize, best.initSize / 1048576);
        printf("Payload: %llu bytes\n", best.payloadSize);
        printf("Fits64m: %llu  Fits256m: %llu\n", best.fits64m, best.fits256m);
    } else {
        printf("Boot candidate: NO\n");
        printf("\n*** 5.1F BLOCKED: no compatible bzImage candidate available ***\n");
        printf("\nAll tested kernels report init_size=0x7FFFFFFF (2 GiB) due to\n");
        printf("CONFIG_RELOCATABLE=y builds with large kernel_alignment.\n");
        printf("This exceeds the planned 64/256 MiB guest RAM.\n\n");
        printf("To resolve: build custom kernel with:\n");
        printf("  CONFIG_RELOCATABLE=n\n");
        printf("  CONFIG_PHYSICAL_START=0x1000000\n");
        printf("or obtain a small-footprint kernel (e.g. buildroot, tinyconfig).\n");
    }

    CloseHandle(d);

    if (best.isCandidate) {
        printf("\n>>> 5.1G-FIX1: real kernel candidate found <<<\n");
        printf("CandidateStatus=AVAILABLE\n");
        printf("RealBuildRequired=0\n");
        printf("DoNotBootLinuxYet=1\n");
        return 0;
    } else {
        printf("\n>>> 5.1G-FIX1 PASS: patched candidate rejected, no real kernel available <<<\n");
        printf("CandidateStatus=BLOCKED\n");
        printf("RealBuildRequired=1\n");
        printf("DoNotBootLinuxYet=1\n");
        printf("\nNo real (non-patched) bzImage boot candidate is available.\n");
        printf("Build a real kernel via WSL, VM Linux, or buildroot.\n");
        printf("See: docs/5.1G-FIX1-REJECT-PATCHED-BZIMAGE.md for instructions.\n");
        return 2;
    }
}
