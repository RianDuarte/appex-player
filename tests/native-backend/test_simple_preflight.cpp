#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static const char* findBzImage(int argc, char* argv[]) {
    if (argc > 1) return argv[1];
    static char path[1024];
    const char* candidates[] = {
        "C:\\APPEXTest\\bzImage-candidate-real",
        "C:\\APPEXTest\\bzImage-candidate",
        "C:\\APPEXTest\\bzImage",
        NULL
    };
    for (int i = 0; candidates[i]; i++) {
        HANDLE f = CreateFileA(candidates[i], GENERIC_READ, FILE_SHARE_READ,
                               NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            strcpy_s(path, sizeof(path), candidates[i]);
            CloseHandle(f);
            return path;
        }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    const char* bzPath = findBzImage(argc, argv);
    if (!bzPath) { printf("FAIL: no bzImage\n"); return 2; }
    printf("BzImage: %s\n", bzPath);

    HANDLE f = CreateFileA(bzPath, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }
    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    UINT64 fileSize = li.QuadPart;
    UINT32 readSize = (UINT32)fileSize;
    UINT32 inputBufSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT) + readSize;
    PUCHAR inputBuf = new UCHAR[inputBufSize];
    memset(inputBuf, 0, inputBufSize);
    PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT inp = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT)inputBuf;
    inp->StructSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
    inp->Version = APPEX_51H_FIRST_LINUX_VMLAUNCH_VERSION;
    inp->Magic = APPEX_51H_FIRST_LINUX_VMLAUNCH_MAGIC;
    inp->BzImageSize = fileSize;
    inp->BzImageBytesProvided = readSize;
    inp->BzImageDataOffset = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
    inp->Flags = 0;
    inp->MaxRuntimeExits = 128;
    inp->ExpectedKernelLoadGpa = 0x00100000;
    inp->GuestRamBytes = 32ULL * 1024 * 1024;  // 32 MiB
    inp->ExecuteVmlaunch = 0;  // dry-run only
    DWORD bytesRead;
    ReadFile(f, inputBuf + sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT), readSize, &bytesRead, NULL);
    CloseHandle(f);
    printf("read %u bytes\n", bytesRead);

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); return 1; }

    UINT32 outSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT) + 512;
    PUCHAR outBuf = new UCHAR[outSize];
    memset(outBuf, 0, outSize);
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH,
                              inputBuf, inputBufSize,
                              outBuf, outSize,
                              &returned, NULL);
    DWORD err = GetLastError();
    printf("IOCTL ok=%d err=%u returned=%u\n", ok ? 1 : 0, err, returned);
    if (returned >= sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)) {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)outBuf;
        printf("  InputValid=%llu BzParsed=%llu FailureMask=0x%llx\n",
               (unsigned long long)r->InputValid,
               (unsigned long long)r->BzImageParsed,
               (unsigned long long)r->FailureMask);
        printf("  SmallPreflightEnabled=%llu\n", (unsigned long long)r->SmallPreflightEnabled);
        printf("  GuestRamAllocSucceeded=%llu PreflightPassed=%llu\n",
               (unsigned long long)r->GuestRamAllocationSucceeded,
               (unsigned long long)r->PreflightPassed);
        printf("  EffectiveGuestRam=%llu LargeGuestRamRejected=%llu\n",
               (unsigned long long)r->EffectiveGuestRamBytes,
               (unsigned long long)r->LargeGuestRamRejected);
        printf("  CleanupCompleted=%llu GuestRamFreed=%llu\n",
               (unsigned long long)r->CleanupCompleted,
               (unsigned long long)r->GuestRamFreed);
    } else {
        printf("  MALFORMED: returned=%u < min=%llu\n", returned,
               (unsigned long long)sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT));
    }

    delete[] inputBuf;
    delete[] outBuf;
    CloseHandle(d);
    return ok ? 0 : 1;
}
