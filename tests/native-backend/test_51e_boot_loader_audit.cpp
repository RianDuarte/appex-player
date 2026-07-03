// test_51e_boot_loader_audit.cpp - 5.1E-BOOT-LOADER1
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static const char* findBzImage() {
    const char* candidates[] = {
        "C:\\APPEXTest\\bzImage-boot",
        "C:\\APPEXTest\\bzImage-small",
        "C:\\APPEXTest\\bzImage",
        NULL
    };
    for (int i = 0; candidates[i]; i++) {
        HANDLE f = CreateFileA(candidates[i], GENERIC_READ, FILE_SHARE_READ,
                               NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) { CloseHandle(f); return candidates[i]; }
    }
    return NULL;
}

int main() {
    printf("=== 5.1E-BOOT-LOADER1: bzImage Load Plan + boot_params Integration Audit ===\n\n");

    const char* bzPath = findBzImage();
    if (!bzPath) {
        printf("FAIL: No bzImage found (checked: bzImage-boot, bzImage-small, bzImage)\n");
        return 2;
    }
    printf("BzImage: %s\n", bzPath);

    HANDLE f = CreateFileA(bzPath, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }
    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    UINT64 fileSize = li.QuadPart;
    printf("Size: %llu bytes (%.1f MiB)\n", fileSize, fileSize / (1024.0 * 1024.0));

    UINT32 readSize = (UINT32)((fileSize > 65536) ? 65536 : fileSize);
    if (fileSize <= 1024 * 1024) readSize = (UINT32)fileSize;
    UINT32 bufSize = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT) + readSize;
    PUCHAR buf = new UCHAR[bufSize];
    memset(buf, 0, bufSize);
    PAPPEX_51D_BZIMAGE_PARSER_INPUT inp = (PAPPEX_51D_BZIMAGE_PARSER_INPUT)buf;
    inp->StructSize = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    inp->Version = APPEX_51D_BZIMAGE_PARSER_VERSION;
    inp->BzImageSize = fileSize;
    inp->BzImageBytesProvided = readSize;
    inp->BzImageDataOffset = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    DWORD br; ReadFile(f, buf + sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT), readSize, &br, NULL); CloseHandle(f);

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); delete[] buf; return 1; }

    APPEX_51E_BOOT_LOADER_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51E_BOOT_LOADER_AUDIT,
                              buf, bufSize, &r, sizeof(r), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%d\n", GetLastError()); CloseHandle(d); delete[] buf; return 1; }

    printf("\nStructMagic=0x%016llX  StructSize=%llu  Version=%llu\n", r.StructMagic, r.StructSize, r.Version);
    printf("AuditOnly=%llu  Runtime=%llu  Vmlaunch=%llu  FailureMask=0x%016llX\n",
        r.AuditOnly, r.RuntimeExecuted, r.VmlaunchExecuted, r.FailureMask);

    printf("\n--- Kernel Parser ---\n");
    printf("Parsed=%llu  BootFlagOk=%llu  HdrMagicOk=%llu  ProtoVer=0x%04llX  VerOk=%llu\n",
        r.BzImageParsed, r.BootFlagOk, r.SetupHeaderMagicOk, r.ProtocolVersion, r.ProtocolVersionOk);
    printf("SetupSects=%llu  SetupSize=%llu  PayloadOff=0x%08llX  OffOk=%llu\n",
        r.SetupSects, r.SetupSizeBytes, r.PayloadOffset, r.PayloadOffsetOk);
    printf("PayloadSize=%llu  InitSize=%llu  Code32Start=0x%08llX\n",
        r.PayloadSize, r.InitSize, r.Code32Start);

    printf("\n--- Boot Candidate ---\n");
    printf("Fits64m=%llu  Fits256m=%llu  Candidate=%llu\n",
        r.KernelFits64m, r.KernelFits256m, r.KernelBootCandidate);
    printf("SmallerKernel=%llu  RamAbove256m=%llu  Unsupported=%llu\n",
        r.RequiresSmallerKernel, r.RequiresRamAbove256m, r.UnsupportedKernelForFirstBoot);

    printf("\n--- Load Plan ---\n");
    printf("BootParamsGpa=0x%08llX  CmdlineGpa=0x%08llX\n", r.BootParamsGpa, r.CmdlineGpa);
    printf("KernelLoadGpa=0x%08llX  KernelEnd=0x%08llX\n", r.KernelLoadGpa, r.KernelLoadEndGpa);
    printf("Inside64m=%llu  Inside256m=%llu\n", r.KernelLoadInside64m, r.KernelLoadInside256m);
    printf("SetupCopy=%llu  SetupGpa=0x%08llX\n", r.SetupCopyRequired, r.SetupCopyGpa);
    printf("PayloadCopy=%llu  SrcOff=0x%08llX  Size=%llu  DstGpa=0x%08llX  EndGpa=0x%08llX\n",
        r.PayloadCopyRequired, r.PayloadCopySourceOffset, r.PayloadCopySize,
        r.PayloadCopyDestinationGpa, r.PayloadCopyEndGpa);
    printf("InitrdPlanned=%llu  InitrdGpa=0x%08llX\n", r.InitrdPlanned, r.InitrdLoadGpa);

    printf("\n--- boot_params Integration ---\n");
    printf("ParamsBuilt=%llu  ZeroCleared=%llu  SetupHdr=%llu  BootFlagOk=%llu  HdrOk=%llu\n",
        r.BootParamsBuilt, r.ZeroPageCleared, r.SetupHeaderIntegrated,
        r.SetupHeaderBootFlagOk, r.SetupHeaderMagicOk2);
    printf("CmdLinePtrOk=%llu  E820Built=%llu  E820Compat=%llu\n",
        r.CmdLinePtrOk, r.E820Built, r.E820Compatible);
    printf("TypeOfLoader=%llu  LoadFlags=%llu  Code32=%llu  Ramdisk=%llu\n",
        r.TypeOfLoaderSet, r.LoadFlagsSet, r.Code32StartIntegrated, r.RamdiskFieldsIntegrated);

    printf("\n--- Overlap Validation ---\n");
    printf("LoadPlanValid=%llu  NoBootParams=%llu  NoCmdline=%llu  NoACPI=%llu  NoInitrd=%llu  NoMMIO=%llu  EntryValid=%llu\n",
        r.LoadPlanValidationPassed, r.NoOverlapWithBootParams, r.NoOverlapWithCmdline,
        r.NoOverlapWithAcpi, r.NoOverlapWithInitrd, r.NoOverlapWithMmio, r.EntryPointValid);

    printf("\n--- Risk Flags ---\n");
    printf("DoNotBoot=%llu  ReqVMCS=%llu  ReqRAM=%llu  ReqSerial=%llu  ReqMSRCPUID=%llu\n",
        r.DoNotBootLinuxYet, r.RequiresVmcsLinuxProfileNext, r.RequiresGuestRamAllocationNext,
        r.RequiresEarlySerialNext, r.RequiresMsrCpuidCoverageNext);

    printf("\n--- Diagnostics ---\n");
    printf("Step=%llu  Sub=%llu  Line=%llu  Status=%llu\n",
        r.LoaderStep, r.LoaderSubstep, r.LoaderLine, r.LoaderStatus);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;
    auto chk = [&](const char* label, int cond) { if (!cond) { printf("FAIL: %s\n", label); pass = 0; } };

    chk("StructMagic", r.StructMagic == APPEX_51E_BOOT_LOADER_MAGIC);
    chk("StructSize", r.StructSize == sizeof(r));
    chk("Version", r.Version == APPEX_51E_BOOT_LOADER_VERSION);
    chk("AuditOnly==1", r.AuditOnly == 1);
    chk("RuntimeExecuted==0", r.RuntimeExecuted == 0);
    chk("VmlaunchExecuted==0", r.VmlaunchExecuted == 0);
    chk("InputValid==1", r.InputValid == 1);
    chk("BzImageParsed==1", r.BzImageParsed == 1);
    chk("BootFlagOk==1", r.BootFlagOk == 1);
    chk("SetupHeaderMagicOk==1", r.SetupHeaderMagicOk == 1);
    chk("ProtocolVersionOk==1", r.ProtocolVersionOk == 1);
    chk("BootParamsBuilt==1", r.BootParamsBuilt == 1);
    chk("ZeroPageCleared==1", r.ZeroPageCleared == 1);
    chk("SetupHeaderIntegrated==1", r.SetupHeaderIntegrated == 1);
    chk("CmdLinePtrOk==1", r.CmdLinePtrOk == 1);
    chk("E820Built==1", r.E820Built == 1);
    chk("E820Compatible==1", r.E820Compatible == 1);
    chk("TypeOfLoaderSet==1", r.TypeOfLoaderSet == 1);
    chk("Code32StartIntegrated==1", r.Code32StartIntegrated == 1);
    chk("DoNotBootLinuxYet==1", r.DoNotBootLinuxYet == 1);
    chk("RequiresVmcsLinuxProfileNext==1", r.RequiresVmcsLinuxProfileNext == 1);

    // Boot candidate checks
    if (r.KernelBootCandidate) {
        chk("KernelFits256m==1", r.KernelFits256m == 1);
        chk("UnsupportedKernelForFirstBoot==0", r.UnsupportedKernelForFirstBoot == 0);
        chk("RequiresSmallerKernel==0", r.RequiresSmallerKernel == 0);
        chk("LoadPlanValidationPassed==1", r.LoadPlanValidationPassed == 1);
        chk("EntryPointValid==1", r.EntryPointValid == 1);
        chk("NoOverlapWithBootParams==1", r.NoOverlapWithBootParams == 1);
        chk("NoOverlapWithCmdline==1", r.NoOverlapWithCmdline == 1);
        chk("NoOverlapWithAcpi==1", r.NoOverlapWithAcpi == 1);
        chk("NoOverlapWithMmio==1", r.NoOverlapWithMmio == 1);
    } else {
        printf("  INFO: Kernel is NOT a boot candidate (Fits256m=%llu, BootFlagOk=%llu, HdrOk=%llu)\n",
            r.KernelFits256m, r.BootFlagOk, r.SetupHeaderMagicOk);
        printf("  INFO: Infrastructure PASS, but kernel needs replacement\n");
    }

    printf("\n");
    if (pass) printf(">>> 5.1E-BOOT-LOADER1 PASS (infra OK, candidate=%s) <<<\n",
                     r.KernelBootCandidate ? "YES" : "NO");
    else printf(">>> 5.1E-BOOT-LOADER1 FAIL <<<\n");

    CloseHandle(d);
    delete[] buf;
    return pass ? (r.KernelBootCandidate ? 0 : 2) : 1;
}
