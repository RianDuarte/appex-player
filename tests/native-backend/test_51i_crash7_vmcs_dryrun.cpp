// test_51i_crash7_vmcs_dryrun.cpp - 5.1I-CRASH7 VMCS Dry-Run Audit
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
    printf("=== 5.1I-CRASH7: Sparse Linux VMCS Dry-Run Audit ===\n\n");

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
        BOOL p = (r->LargeGuestRamRejected == 1);
        printf("  %s\n", p ? "PASS" : "FAIL"); if (!p) allPass = FALSE; delete[] (PUCHAR)r;
    }

    // TEST 3: VMCS dry-run (sparse + VMCS build, no VMLAUNCH)
    printf("\n[TEST 3] VMCS dry-run...\n");
    {
        UINT32 flags = APPEX_51H_FLAG_USE_SPARSE_PREFLIGHT | APPEX_51H_FLAG_DRY_RUN_VMCS_ONLY;
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r = runPreflight(32ULL*1024*1024, 0, flags);
        BOOL ok = (r->SparseModeEnabled == 1 && r->SparsePreflightUsed == 1 &&
                   r->VmcsDryRunAttempted == 1 && r->VmcsLinuxDryRunPassed == 1 &&
                   r->VmxonSucceeded == 1 && r->VmptrldSucceeded == 1 &&
                   r->VmwriteControlsSucceeded == 1 && r->VmwriteHostStateSucceeded == 1 &&
                   r->VmwriteGuestStateSucceeded == 1 &&
                   r->VmlaunchExecuted == 0 && r->VmlaunchAttempted == 0 &&
                   r->VmxoffSucceeded == 1 && r->CleanupCompleted == 1 &&
                   r->SparseAllRegionsFreed == 1 && r->EptFreed == 1 &&
                   r->CanaryPreOkAfter == 1 && r->FailureMask == 0 &&
                   r->EptPointerValid == 1 && r->EptSparseMappingsValid == 1);

        printf("  SparseMode=%llu Used=%llu\n",
               (unsigned long long)r->SparseModeEnabled, (unsigned long long)r->SparsePreflightUsed);
        printf("  VmcsDryRunAttempted=%llu Passed=%llu\n",
               (unsigned long long)r->VmcsDryRunAttempted, (unsigned long long)r->VmcsLinuxDryRunPassed);
        printf("  Vmxon=%llu Vmclear=%llu Vmptrld=%llu\n",
               (unsigned long long)r->VmxonSucceeded, (unsigned long long)r->VmclearSucceeded,
               (unsigned long long)r->VmptrldSucceeded);
        printf("  Ctrl=%llu Host=%llu Guest=%llu\n",
               (unsigned long long)r->VmwriteControlsSucceeded,
               (unsigned long long)r->VmwriteHostStateSucceeded,
               (unsigned long long)r->VmwriteGuestStateSucceeded);
        printf("  Vmlaunch=%llu Vmxoff=%llu\n",
               (unsigned long long)r->VmlaunchExecuted, (unsigned long long)r->VmxoffSucceeded);
        printf("  Cleanup=%llu SparseFreed=%llu EptFreed=%llu Canary=%llu FailureMask=0x%llx\n",
               (unsigned long long)r->CleanupCompleted, (unsigned long long)r->SparseAllRegionsFreed,
               (unsigned long long)r->EptFreed, (unsigned long long)r->CanaryPreOkAfter,
               (unsigned long long)r->FailureMask);
        printf("  Cr0Fixed0=0x%llx Cr0Fixed1=0x%llx\n",
               (unsigned long long)r->Cr0Fixed0, (unsigned long long)r->Cr0Fixed1);
        printf("  Cr4Fixed0=0x%llx Cr4Fixed1=0x%llx\n",
               (unsigned long long)r->Cr4Fixed0, (unsigned long long)r->Cr4Fixed1);
        printf("  GuestCr0Before=0x%llx After=0x%llx FixedOk=%llu\n",
               (unsigned long long)r->GuestCr0BeforeFixed, (unsigned long long)r->GuestCr0AfterFixed,
               (unsigned long long)r->GuestCr0FixedBitsOk);
        printf("  GuestCr4Before=0x%llx After=0x%llx FixedOk=%llu\n",
               (unsigned long long)r->GuestCr4BeforeFixed, (unsigned long long)r->GuestCr4AfterFixed,
               (unsigned long long)r->GuestCr4FixedBitsOk);
        printf("  EptPointer=0x%llx Pml4Pa=0x%llx Valid=%llu\n",
               (unsigned long long)r->EptPointer, (unsigned long long)r->EptPml4Pa,
               (unsigned long long)r->EptPointerValid);
        printf("  EptSparseValid=%llu EptMemType=%llu EptWalkLen=%llu AD=%llu\n",
               (unsigned long long)r->EptSparseMappingsValid,
               (unsigned long long)r->EptMemoryType,
               (unsigned long long)r->EptPageWalkLength,
               (unsigned long long)r->EptAdEnabled);
        printf("  SparseRegionCount=%llu TotalBytes=%llu\n",
               (unsigned long long)r->SparseRegionCount,
               (unsigned long long)r->SparseTotalBytesAllocated);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) allPass = FALSE;
        delete[] (PUCHAR)r;
    }

    printf("\n========================================\n");
    printf("=== 5.1I-CRASH7 TEST SUMMARY ===\n");
    printf("Test 1 (0x8BB blocked):         %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 2 (256 MiB rejected):      %s\n", allPass ? "PASS" : "CHECK");
    printf("Test 3 (VMCS dry-run):          %s\n", allPass ? "PASS" : "CHECK");
    printf("========================================\n");
    printf("Overall: %s\n\n", allPass ? "PASS" : "FAIL");

    CloseHandle(f); CloseHandle(d);
    return allPass ? 0 : 1;
}
