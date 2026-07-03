// test_51h_first_linux_vmlaunch.cpp - 5.1H-FIRST-LINUX-VMLAUNCH0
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
    printf("=== 5.1H-FIRST-LINUX-VMLAUNCH0: Controlled Linux VMLAUNCH Smoke Test ===\n\n");

    const char* bzPath = findBzImage(argc, argv);
    if (!bzPath) {
        printf("FAIL: No bzImage found.\n");
        printf("  - argumento de linha de comando\n");
        printf("  - C:\\APPEXTest\\bzImage-candidate-real\n");
        printf("  - C:\\APPEXTest\\bzImage-candidate\n");
        printf("  - C:\\APPEXTest\\bzImage\n");
        return 2;
    }

    printf("BzImage: %s\n", bzPath);

    HANDLE f = CreateFileA(bzPath, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    UINT64 fileSize = li.QuadPart;
    printf("FileSize: %llu bytes (%.1f MiB)\n", fileSize, fileSize / (1024.0 * 1024.0));

    // Read entire bzImage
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
    inp->GuestRamBytes = 256ULL * 1024 * 1024; // 256 MiB
    inp->ExecuteVmlaunch = 1; // enable actual VMLAUNCH

    DWORD bytesRead;
    ReadFile(f, inputBuf + sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT), readSize, &bytesRead, NULL);
    CloseHandle(f);
    printf("Read %u bytes for kernel\n\n", (UINT32)bytesRead);

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); delete[] inputBuf; return 1; }

    APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH,
                              inputBuf, inputBufSize, &r, sizeof(r), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%d\n", GetLastError()); CloseHandle(d); delete[] inputBuf; return 1; }

    // Print header info
    printf("StructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu Version=%llu\n", r.StructSize, r.Version);
    printf("SafeRuntime=%llu SafeAbort=%llu FailureMask=0x%016llX\n",
           r.SafeRuntime, r.SafeAbort, r.FailureMask);
    printf("RuntimeExecuted=%llu VmlaunchExecuted=%llu\n",
           r.RuntimeExecuted, r.VmlaunchExecuted);

    // Print input/kernel
    printf("\n--- Input / Kernel ---\n");
    printf("InputValid=%llu BzImageParsed=%llu BzImageSize=%llu\n",
           r.InputValid, r.BzImageParsed, r.BzImageSize);
    printf("KernelBootCandidate=%llu KernelLoadGpa=0x%llX\n",
           r.KernelBootCandidate, r.KernelLoadGpa);
    printf("KernelPayloadSize=%llu KernelInitSize=%llu\n",
           r.KernelPayloadSize, r.KernelInitSize);
    printf("KernelFitsGuestRam=%llu\n", r.KernelFitsGuestRam);
    printf("BootParamsBuilt=%llu CmdlineBuilt=%llu E820Built=%llu\n",
           r.BootParamsBuilt, r.CmdlineBuilt, r.E820Built);

    // Print guest memory
    printf("\n--- Guest Memory ---\n");
    printf("GuestRamBytes=%llu MB\n", r.GuestRamBytes / 1048576);
    printf("GuestRamAllocated=%llu AllocSucceeded=%llu Freed=%llu\n",
           r.GuestRamAllocated, r.GuestRamAllocationSucceeded, r.GuestRamFreed);
    printf("EptBuilt=%llu EptBuildSucceeded=%llu\n", r.EptBuilt, r.EptBuildSucceeded);
    printf("Ept2mPages=%llu Ept4kPages=%llu\n", r.Ept2mPagesUsed, r.Ept4kPagesUsed);
    printf("BootParamsCopied=%llu CmdlineCopied=%llu KernelPayloadCopied=%llu\n",
           r.BootParamsCopied, r.CmdlineCopied, r.KernelPayloadCopied);

    // Print VMCS
    printf("\n--- VMCS ---\n");
    printf("PreflightPassed=%llu VmlaunchAttempted=%llu\n",
           r.PreflightPassed, r.VmlaunchAttempted);
    printf("VmcsBuildCalled=%llu VmcsBuildSucceeded=%llu\n",
           r.VmcsBuildCalled, r.VmcsBuildSucceeded);
    printf("VmcsBuildStep=%llu Substep=%llu Line=%llu\n",
           r.VmcsBuildStep, r.VmcsBuildSubstep, r.VmcsBuildLine);
    printf("VmInstructionError=%llu\n", r.VmInstructionError);
    printf("VmxonSucceeded=%llu VmptrldSucceeded=%llu VmclearSucceeded=%llu\n",
           r.VmxonSucceeded, r.VmptrldSucceeded, r.VmclearSucceeded);
    printf("VmlaunchSucceeded=%llu VmxoffSucceeded=%llu\n",
           r.VmlaunchSucceeded, r.VmxoffSucceeded);
    printf("EntryMode32BitProtected=%llu EntryModeLongMode=%llu\n",
           r.EntryMode32BitProtected, r.EntryModeLongMode);

    // Print guest entry
    printf("\n--- Guest Entry ---\n");
    printf("GuestRip=0x%llX GuestRsp=0x%llX\n", r.GuestRip, r.GuestRsp);
    printf("GuestCr0=0x%llX GuestCr3=0x%llX GuestCr4=0x%llX\n",
           r.GuestCr0, r.GuestCr3, r.GuestCr4);
    printf("GuestEfer=0x%llX GuestRflags=0x%llX\n", r.GuestEfer, r.GuestRflags);
    printf("EntryPointValid=%llu\n", r.EntryPointValid);

    // Print serial
    printf("\n--- Serial ---\n");
    printf("SerialBytesCaptured=%llu\n", r.SerialBytesCaptured);
    printf("SerialPreview: ");
    for (UINT64 si = 0; si < r.SerialBytesCaptured && si < 64; si++) {
        UCHAR c = r.SerialPreview[si];
        if (c >= 32 && c < 127) printf("%c", c);
        else printf(".");
    }
    printf("\n");
    printf("ContainsLinux=%llu Decompressing=%llu Booting=%llu Panic=%llu Error=%llu\n",
           r.SerialContainsLinux, r.SerialContainsDecompressing,
           r.SerialContainsBooting, r.SerialContainsPanic, r.SerialContainsError);

    // Print exit trace
    printf("\n--- Exit Trace ---\n");
    printf("ExitTraceMax=%llu Used=%llu Overflow=%llu Truncated=%llu\n",
           r.ExitTraceMax, r.ExitTraceUsed, r.ExitTraceOverflowCount, r.ExitTraceTruncated);
    printf("FirstExitReason=0x%llX LastExitReason=0x%llX\n",
           r.FirstExitReason, r.LastExitReason);
    printf("FinalExitReasonRaw=0x%llX Basic=0x%llX\n",
           r.FinalExitReasonRaw, r.FinalExitBasicReason);

    // Print exceptions
    printf("\n--- Exceptions ---\n");
    printf("ExceptionExitCount=%llu LastVector=%llu\n",
           r.ExceptionExitCount, r.LastExceptionVector);
    printf("PfExitCount=%llu GpExitCount=%llu UdExitCount=%llu\n",
           r.PfExitCount, r.GpExitCount, r.UdExitCount);
    printf("TripleFault=%llu Shutdown=%llu\n",
           r.TripleFaultDetected, r.ShutdownDetected);

    // Print hardening
    printf("\n--- Hardening ---\n");
    printf("CanaryPreOkBefore=%llu PostOkBefore=%llu\n",
           r.CanaryPreOkBefore, r.CanaryPostOkBefore);
    printf("CanaryPreOkAfter=%llu PostOkAfter=%llu\n",
           r.CanaryPreOkAfter, r.CanaryPostOkAfter);
    printf("CleanupCompleted=%llu NoBsodObserved=%llu\n",
           r.CleanupCompleted, r.NoBsodObserved);

    // Print diagnostics
    printf("\n--- Diagnostics ---\n");
    printf("LoaderStep=%llu LoaderStatus=%llu\n", r.LoaderStep, r.LoaderStatus);
    printf("RuntimeStep=%llu RuntimeStatus=%llu\n", r.RuntimeStep, r.RuntimeStatus);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;
    auto chk = [&](const char* label, int cond) { if (!cond) { printf("FAIL: %s\n", label); pass = 0; } };

    chk("StructMagic", r.StructMagic == APPEX_51H_FIRST_LINUX_VMLAUNCH_MAGIC);
    chk("SafeRuntime==1", r.SafeRuntime == 1);
    chk("InputValid==1", r.InputValid == 1);
    chk("BzImageParsed==1", r.BzImageParsed == 1);
    chk("KernelBootCandidate==1", r.KernelBootCandidate == 1);
    chk("GuestRamAllocationSucceeded==1", r.GuestRamAllocationSucceeded == 1);
    chk("EptBuildSucceeded==1", r.EptBuildSucceeded == 1);
    chk("BootParamsBuilt==1", r.BootParamsBuilt == 1);
    chk("KernelPayloadCopied==1", r.KernelPayloadCopied == 1);
    chk("PreflightPassed==1", r.PreflightPassed == 1);
    chk("VmlaunchAttempted==1", r.VmlaunchAttempted == 1);
    chk("VmlaunchExecuted==1", r.VmlaunchExecuted == 1);
    chk("VmcsBuildCalled==1", r.VmcsBuildCalled == 1);
    chk("GuestRamFreed==1", r.GuestRamFreed == 1);
    chk("CleanupCompleted==1", r.CleanupCompleted == 1);
    chk("NoBsodObserved==1", r.NoBsodObserved == 1);
    chk("NoCanaryFailure", r.FailureMask & APPEX_51H_FAIL_CANARY_FAIL ? 0 : 1);

    printf("\n");
    if (pass) {
        printf(">>> 5.1H-FIRST-LINUX-VMLAUNCH0 PASS (ExecuteVmlaunch=1, bzImage=%s) <<<\n", bzPath);
        printf(">>> Preflight=OK VmcsBuilt=%llu VmlaunchSucceeded=%llu VmxoffSucceeded=%llu <<<\n",
               r.VmcsBuildSucceeded, r.VmlaunchSucceeded, r.VmxoffSucceeded);
        printf(">>> FirstExitReason=0x%llX <<<\n", r.FirstExitReason);
    } else {
        printf(">>> 5.1H-FIRST-LINUX-VMLAUNCH0 FAIL (FailureMask=0x%016llX) <<<\n", r.FailureMask);
    }

    CloseHandle(d);
    delete[] inputBuf;
    return pass ? 0 : 1;
}
