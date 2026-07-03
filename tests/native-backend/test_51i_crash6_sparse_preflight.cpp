// test_51i_crash6_sparse_preflight.cpp - 5.1I-CRASH6 Sparse Guest Memory Model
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
    const char* c[] = {"C:\\APPEXTest\\bzImage-candidate-real","C:\\APPEXTest\\bzImage-candidate","C:\\APPEXTest\\bzImage",NULL};
    for (int i = 0; c[i]; i++) {
        HANDLE f = CreateFileA(c[i], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) { strcpy_s(path, sizeof(path), c[i]); CloseHandle(f); return path; }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    printf("=== 5.1I-CRASH6: Sparse Guest Memory Model Test ===\n\n");

    const char* bzPath = findBzImage(argc, argv);
    if (!bzPath) { printf("FAIL: no bzImage\n"); return 2; }
    printf("BzImage: %s\n", bzPath);

    HANDLE f = CreateFileA(bzPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }
    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    UINT64 bzSize = li.QuadPart;

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); CloseHandle(f); return 1; }

    BOOL allPass = TRUE;
    UINT32 outSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT) + 512;

    auto runPreflight = [&](UINT64 ramBytes, UINT64 execVm, UINT32 flags) -> PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT {
        UINT32 bufSize = (UINT32)(sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT) + bzSize);
        PUCHAR buf = new UCHAR[bufSize]; memset(buf, 0, bufSize);
        SetFilePointer(f, 0, NULL, FILE_BEGIN);
        DWORD br = 0; ReadFile(f, buf + sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT), (DWORD)bzSize, &br, NULL);
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT inp = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT)buf;
        inp->StructSize = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
        inp->Version = APPEX_51H_FIRST_LINUX_VMLAUNCH_VERSION;
        inp->Magic = APPEX_51H_FIRST_LINUX_VMLAUNCH_MAGIC;
        inp->BzImageSize = bzSize; inp->BzImageBytesProvided = (UINT32)bzSize;
        inp->BzImageDataOffset = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
        inp->Flags = flags; inp->MaxRuntimeExits = 128;
        inp->ExpectedKernelLoadGpa = 0x00100000;
        inp->GuestRamBytes = ramBytes; inp->ExecuteVmlaunch = execVm;
        PUCHAR outBuf = new UCHAR[outSize]; memset(outBuf, 0, outSize);
        DWORD ret = 0;
        DeviceIoControl(d, IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH, buf, bufSize, outBuf, outSize, &ret, NULL);
        delete[] buf;
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)new UCHAR[ret];
        memcpy(r, outBuf, (ret < outSize) ? ret : outSize);
        delete[] outBuf; return r;
    };

    // TEST 1: 0x8BB runtime blocked
    printf("[TEST 1] 0x8BB runtime blocked...\n");
    {
        UINT32 is = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
        PUCHAR ib = new UCHAR[is]; memset(ib, 0, is);
        PUCHAR ob = new UCHAR[outSize]; memset(ob, 0, outSize); DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51I_FIRST_LINUX_RUNTIME, ib, is, ob, outSize, &ret, NULL);
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)ob;
        BOOL b = ok && (r->FailureMask & APPEX_51H_FAIL_RUNTIME_BLOCKED) != 0;
        printf("  %s\n", b ? "PASS" : "FAIL"); if (!b) allPass = FALSE;
        delete[] ib; delete[] ob;
    }

    // TEST 2: 256 MiB rejected
    printf("\n[TEST 2] 256 MiB rejected...\n");
    {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(256ULL*1024*1024, 0, 0);
        BOOL p = (r->LargeGuestRamRejected == 1 && r->GuestRamAllocationSucceeded == 0 && r->SafeAbort == 1);
        printf("  LargeRejected=%llu Alloc=0 SafeAbort=1 -> %s\n", (unsigned long long)r->LargeGuestRamRejected, p?"PASS":"FAIL");
        if (!p) allPass = FALSE; delete[] (PUCHAR)r;
    }

    // TEST 3: Sparse preflight (Flags=APPEX_51H_FLAG_USE_SPARSE_PREFLIGHT=0x40)
    printf("\n[TEST 3] Sparse preflight (32 MiB, UseSparsePreflight)...\n");
    {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(32ULL*1024*1024, 0, APPEX_51H_FLAG_USE_SPARSE_PREFLIGHT);
        BOOL ok = (r->SparseModeEnabled == 1 && r->SparsePreflightUsed == 1 &&
                   r->SparseRegionCount >= 5 && r->SparseTotalBytesAllocated > 0 &&
                   r->SparseTotalBytesAllocated < (32ULL*1024*1024) &&
                   r->SparseStackMapped == 1 && r->SparseBootParamsMapped == 1 &&
                   r->SparseCmdlineMapped == 1 && r->SparseAcpiMapped == 1 &&
                   r->SparseKernelMapped == 1 && r->SparseGuestRipMapped == 1 &&
                   r->SparseGuestRspMapped == 1 && r->SparseNoOverlap == 1 &&
                   r->EptMappingValidationPassed == 1 && r->GuestRamAllocationSucceeded == 1 &&
                   r->EptBuildSucceeded == 1 && r->BootParamsBuilt == 1 &&
                   r->CmdlineBuilt == 1 && r->KernelPayloadCopied == 1 &&
                   r->CleanupCompleted == 1 && r->SparseAllRegionsFreed == 1 &&
                   r->CanaryPreOkAfter == 1 && r->FailureMask == 0 &&
                   r->VmlaunchExecuted == 0);

        printf("  SparseMode=%llu Used=%llu Regions=%llu\n",
               (unsigned long long)r->SparseModeEnabled,
               (unsigned long long)r->SparsePreflightUsed,
               (unsigned long long)r->SparseRegionCount);
        printf("  TotalBytes=%llu (<32 MiB=%d) Stack=%llu BootParams=%llu Cmdline=%llu ACPI=%llu Kernel=%llu\n",
               (unsigned long long)r->SparseTotalBytesAllocated,
               (int)(r->SparseTotalBytesAllocated < (32ULL*1024*1024)),
               (unsigned long long)r->SparseStackMapped,
               (unsigned long long)r->SparseBootParamsMapped,
               (unsigned long long)r->SparseCmdlineMapped,
               (unsigned long long)r->SparseAcpiMapped,
               (unsigned long long)r->SparseKernelMapped);
        printf("  RipMapped=%llu RspMapped=%llu NoOverlap=%llu EptValid=%llu\n",
               (unsigned long long)r->SparseGuestRipMapped,
               (unsigned long long)r->SparseGuestRspMapped,
               (unsigned long long)r->SparseNoOverlap,
               (unsigned long long)r->EptMappingValidationPassed);
        printf("  Alloc=%llu EptBuilt=%llu BootParams=%llu Cmdline=%llu KernelCopy=%llu\n",
               (unsigned long long)r->GuestRamAllocationSucceeded,
               (unsigned long long)r->EptBuildSucceeded,
               (unsigned long long)r->BootParamsBuilt,
               (unsigned long long)r->CmdlineBuilt,
               (unsigned long long)r->KernelPayloadCopied);
        printf("  Cleanup=%llu AllFreed=%llu Canary=%llu FailureMask=0x%llx Vmlaunch=%llu\n",
               (unsigned long long)r->CleanupCompleted,
               (unsigned long long)r->SparseAllRegionsFreed,
               (unsigned long long)r->CanaryPreOkAfter,
               (unsigned long long)r->FailureMask,
               (unsigned long long)r->VmlaunchExecuted);
        printf("  SparseEpt4k=%llu EptTables=%llu SparseBudget=%llu BudgetExceeded=%llu\n",
               (unsigned long long)r->SparseEpt4kMappings,
               (unsigned long long)r->SparseEptTableCount,
               (unsigned long long)r->SparseMemoryBudgetBytes,
               (unsigned long long)r->SparseMemoryBudgetExceeded);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) allPass = FALSE;
        delete[] (PUCHAR)r;
    }

    // TEST 4: Sparse preflight with 0 default
    printf("\n[TEST 4] Sparse preflight GuestRamBytes=0...\n");
    {
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(0, 0, APPEX_51H_FLAG_USE_SPARSE_PREFLIGHT);
        BOOL ok = (r->SparseModeEnabled == 1 && r->GuestRamAllocationSucceeded == 1);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) allPass = FALSE;
        delete[] (PUCHAR)r;
    }

    printf("\n========================================\n");
    printf("=== 5.1I-CRASH6 TEST SUMMARY ===\n");
    printf("Test 1 (0x8BB blocked):         %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 2 (256 MiB rejected):      %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 3 (sparse preflight):      %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 4 (sparse default):        %s\n", allPass ? "PASS" : "CHECK");
    printf("========================================\n");
    printf("Overall: %s\n\n", allPass ? "PASS" : "FAIL");

    CloseHandle(f); CloseHandle(d);
    return allPass ? 0 : 1;
}
