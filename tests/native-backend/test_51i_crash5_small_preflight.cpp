// test_51i_crash5_small_preflight.cpp - 5.1I-CRASH5 Memory-Safe Small Preflight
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
    printf("=== 5.1I-CRASH5: Memory-Safe Linux Preflight Test ===\n\n");

    const char* bzPath = findBzImage(argc, argv);
    if (!bzPath) { printf("FAIL: No bzImage found.\n  Usage: %s <bzImage>\n", argv[0]); return 2; }
    printf("BzImage: %s\n\n", bzPath);

    HANDLE f = CreateFileA(bzPath, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }
    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    UINT64 bzSize = li.QuadPart;

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); CloseHandle(f); return 1; }

    BOOL allPass = TRUE;
    UINT32 outSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT) + 512;

    // Helper to run preflight
    auto runPreflight = [&](UINT64 ramBytes, UINT64 execVm) -> PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT {
        UINT32 inputBufSize = (UINT32)(sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT) + bzSize);
        PUCHAR inputBuf = new UCHAR[inputBufSize];
        memset(inputBuf, 0, inputBufSize);
        SetFilePointer(f, 0, NULL, FILE_BEGIN);
        DWORD bytesRead = 0;
        if (!ReadFile(f, inputBuf + sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT), (DWORD)bzSize, &bytesRead, NULL))
            bytesRead = 0;
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT inp = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT)inputBuf;
        inp->StructSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
        inp->Version = APPEX_51H_FIRST_LINUX_VMLAUNCH_VERSION;
        inp->Magic = APPEX_51H_FIRST_LINUX_VMLAUNCH_MAGIC;
        inp->BzImageSize = bzSize;
        inp->BzImageBytesProvided = (UINT32)bzSize;
        inp->BzImageDataOffset = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
        inp->Flags = 0;
        inp->MaxRuntimeExits = 128;
        inp->ExpectedKernelLoadGpa = 0x00100000;
        inp->GuestRamBytes = ramBytes;
        inp->ExecuteVmlaunch = execVm;

        PUCHAR outBuf = new UCHAR[outSize];
        memset(outBuf, 0, outSize);
        DWORD returned = 0;
        DeviceIoControl(d, IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH,
                        inputBuf, inputBufSize, outBuf, outSize, &returned, NULL);
        delete[] inputBuf;
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)new UCHAR[returned];
        memcpy(r, outBuf, (returned < outSize) ? returned : outSize);
        delete[] outBuf;
        return r;
    };

    // ============================================================
    // TEST 1: Confirm 0x8BB runtime blocked
    // ============================================================
    printf("[TEST 1] 0x8BB runtime blocked...\n");
    {
        UINT32 inBufSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
        PUCHAR inBuf = new UCHAR[inBufSize];
        memset(inBuf, 0, inBufSize);
        PUCHAR outBuf = new UCHAR[outSize];
        memset(outBuf, 0, outSize);
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51I_FIRST_LINUX_RUNTIME,
                                  inBuf, inBufSize, outBuf, outSize, &ret, NULL);
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)outBuf;
        BOOL blocked = ok && (r->FailureMask & APPEX_51H_FAIL_RUNTIME_BLOCKED) != 0;
        printf("  Blocked=%d FailureMask=0x%llx\n", blocked ? 1 : 0,
               (unsigned long long)r->FailureMask);
        printf("  %s\n", blocked ? "PASS" : "FAIL");
        if (!blocked) allPass = FALSE;
        delete[] inBuf;
        delete[] outBuf;
    }

    // ============================================================
    // TEST 2: Preflight with 256 MiB must be rejected
    // ============================================================
    printf("\n[TEST 2] 256 MiB preflight rejected...\n");
    {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(256ULL * 1024 * 1024, 0);
        BOOL rejected = (r->LargeGuestRamRejected == 1);
        BOOL noAlloc = (r->GuestRamAllocationSucceeded == 0);
        BOOL safeAbort = (r->SafeAbort == 1);
        printf("  LargeRejected=%llu AllocSucceeded=%llu SafeAbort=%llu FailureMask=0x%llx\n",
               (unsigned long long)r->LargeGuestRamRejected,
               (unsigned long long)r->GuestRamAllocationSucceeded,
               (unsigned long long)r->SafeAbort,
               (unsigned long long)r->FailureMask);
        printf("  SmallPreflight=%llu Requested=%llu\n",
               (unsigned long long)r->SmallPreflightEnabled,
               (unsigned long long)r->RequestedGuestRamBytes);
        BOOL pass = rejected && noAlloc && safeAbort;
        printf("  %s\n", pass ? "PASS" : "FAIL");
        if (!pass) allPass = FALSE;
        delete[] (PUCHAR)r;
    }

    // ============================================================
    // TEST 3: Preflight with 32 MiB must succeed
    // ============================================================
    printf("\n[TEST 3] 32 MiB small preflight...\n");
    {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(32ULL * 1024 * 1024, 0);
        BOOL work = (r->InputValid == 1 && r->BzImageParsed == 1 && r->SmallPreflightEnabled == 1 &&
                     r->GuestRamAllocationSucceeded == 1 && r->PreflightPassed == 1 &&
                     r->CleanupCompleted == 1 && r->GuestRamFreed == 1 &&
                     r->CanaryPreOkAfter == 1 && r->FailureMask == 0 &&
                     r->EptBuildSucceeded == 1 && r->BootParamsBuilt == 1 && r->CmdlineBuilt == 1 &&
                     r->KernelPayloadCopied == 1 && r->PreflightNoVmlaunch == 1 &&
                     r->VmlaunchExecuted == 0 && r->VmlaunchAttempted == 0);
        printf("  InputValid=%llu BzParsed=%llu SmallEnabled=%llu\n",
               (unsigned long long)r->InputValid, (unsigned long long)r->BzImageParsed,
               (unsigned long long)r->SmallPreflightEnabled);
        printf("  AllocSucceeded=%llu PreflightPassed=%llu FailureMask=0x%llx\n",
               (unsigned long long)r->GuestRamAllocationSucceeded,
               (unsigned long long)r->PreflightPassed,
               (unsigned long long)r->FailureMask);
        printf("  EffectiveRam=%llu MaxRam=%llu Strategy=%llu\n",
               (unsigned long long)r->EffectiveGuestRamBytes,
               (unsigned long long)r->MaxAllowedGuestRamBytes,
               (unsigned long long)r->AllocationStrategy);
        printf("  BytesAlloc=%llu PreflightNoLarge=%llu NoVmlaunch=%llu\n",
               (unsigned long long)r->GuestRamBytesActuallyAllocated,
               (unsigned long long)r->PreflightNoLargeAllocation,
               (unsigned long long)r->PreflightNoVmlaunch);
        printf("  Ept=%llu BootParams=%llu Cmdline=%llu KernelCopy=%llu\n",
               (unsigned long long)r->EptBuildSucceeded, (unsigned long long)r->BootParamsBuilt,
               (unsigned long long)r->CmdlineBuilt, (unsigned long long)r->KernelPayloadCopied);
        printf("  Cleanup=%llu RamFreed=%llu Canary=%llu Vmlaunch=%llu\n",
               (unsigned long long)r->CleanupCompleted, (unsigned long long)r->GuestRamFreed,
               (unsigned long long)r->CanaryPreOkAfter, (unsigned long long)r->VmlaunchExecuted);
        printf("  PoolAlloc=%llu PoolBytes=%llu PoolTag=0x%llx\n",
               (unsigned long long)r->PoolAllocSucceeded,
               (unsigned long long)r->PoolAllocBytes,
               (unsigned long long)r->PoolAllocTag);
        printf("  IrqlEntry=%llu IrqlAlloc=%llu IrqlCleanup=%llu\n",
               (unsigned long long)r->CurrentIrqlAtEntry,
               (unsigned long long)r->CurrentIrqlAtAllocation,
               (unsigned long long)r->CurrentIrqlAtCleanup);
        printf("  %s\n", work ? "PASS" : "FAIL");
        if (!work) allPass = FALSE;
        delete[] (PUCHAR)r;
    }

    // ============================================================
    // TEST 4: Preflight with default 0 bytes -> 32 MiB
    // ============================================================
    printf("\n[TEST 4] Default GuestRamBytes=0 -> 32 MiB...\n");
    {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(0, 0);
        BOOL ok = (r->GuestRamAllocationSucceeded == 1 &&
                   r->EffectiveGuestRamBytes == APPEX_51H_SAFE_PREFLIGHT_DEFAULT_RAM);
        printf("  EffectiveRam=%llu (expect %llu)\n",
               (unsigned long long)r->EffectiveGuestRamBytes,
               (unsigned long long)APPEX_51H_SAFE_PREFLIGHT_DEFAULT_RAM);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) allPass = FALSE;
        delete[] (PUCHAR)r;
    }

    // ============================================================
    // SUMMARY
    // ============================================================
    printf("\n========================================\n");
    printf("=== 5.1I-CRASH5 TEST SUMMARY ===\n");
    printf("Test 1 (0x8BB blocked):         %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 2 (256 MiB rejected):      %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 3 (32 MiB preflight):      %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 4 (default 32 MiB):        %s\n", allPass ? "PASS" : "CHECK");
    printf("========================================\n");
    printf("Overall: %s\n\n", allPass ? "PASS" : "FAIL");

    CloseHandle(f);
    CloseHandle(d);
    return allPass ? 0 : 1;
}
