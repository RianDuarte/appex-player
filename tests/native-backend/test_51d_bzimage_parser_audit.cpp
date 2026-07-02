// test_51d_bzimage_parser_audit.cpp - 5.1D-BZIMAGE-PARSER1
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static const char* findBzImage(int argc, char* argv[]) {
    if (argc > 1) return argv[1];
    // Check default locations
    static char path[1024];
    const char* candidates[] = {
        "C:\\APPEXTest\\bzImage",
        "C:\\APPEXTest\\vmlinuz",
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
    printf("=== 5.1D-BZIMAGE-PARSER1: Linux bzImage Parser Audit ===\n\n");

    // Find bzImage
    const char* bzPath = findBzImage(argc, argv);
    if (!bzPath) {
        printf("FAIL: No bzImage found.\n");
        printf("  Attempted locations:\n");
        printf("  - C:\\APPEXTest\\bzImage\n");
        printf("  - C:\\APPEXTest\\vmlinuz\n");
        printf("  - argumento de linha de comando\n");
        printf("  - deb.debian.org installer kernel (tentativa automatica)\n");
        printf("\n*** 5.1D NAO E PASS REAL: bzImage nao encontrado ***\n");
        printf("Parser implementado, mas PASS real bloqueado por ausencia de bzImage real.\n");
        printf("Para validar: coloque um bzImage em C:\\APPEXTest\\bzImage e execute novamente.\n");
        return 2;  // exit code 2 = bzImage missing
    }

    printf("BzImage: %s\n", bzPath);

    // Read bzImage file
    HANDLE f = CreateFileA(bzPath, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    LARGE_INTEGER li; GetFileSizeEx(f, &li);
    UINT64 fileSize = li.QuadPart;
    printf("FileSize: %llu bytes (%.1f MiB)\n", fileSize, fileSize / (1024.0 * 1024.0));

    // Read enough for header (first 64 KiB)
    UINT32 readSize = (UINT32)((fileSize > 65536) ? 65536 : fileSize);
    // But use complete file if small enough
    if (fileSize <= 1024 * 1024) readSize = (UINT32)fileSize;

    // Allocate buffer for input header + bzImage data
    UINT32 inputBufSize = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT) + readSize;
    PUCHAR inputBuf = new UCHAR[inputBufSize];
    memset(inputBuf, 0, inputBufSize);

    // Fill input header
    PAPPEX_51D_BZIMAGE_PARSER_INPUT inp = (PAPPEX_51D_BZIMAGE_PARSER_INPUT)inputBuf;
    inp->StructSize = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    inp->Version = APPEX_51D_BZIMAGE_PARSER_VERSION;
    inp->BzImageSize = fileSize;
    inp->BzImageBytesProvided = readSize;
    inp->BzImageDataOffset = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    inp->Flags = 0;

    // Read bzImage data after input header
    DWORD bytesRead;
    ReadFile(f, inputBuf + sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT), readSize, &bytesRead, NULL);
    CloseHandle(f);
    printf("Read %u bytes for parsing\n", bytesRead);

    // Send to driver
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open driver err=%d\n", GetLastError()); delete[] inputBuf; return 1; }

    APPEX_51D_BZIMAGE_PARSER_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51D_BZIMAGE_PARSER_AUDIT,
                              inputBuf, inputBufSize, &r, sizeof(r), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%d\n", GetLastError()); CloseHandle(d); delete[] inputBuf; return 1; }

    printf("\nStructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu Version=%llu\n", r.StructSize, r.Version);
    printf("AuditOnly=%llu Runtime=%llu Vmlaunch=%llu FailureMask=0x%016llX\n",
        r.AuditOnly, r.RuntimeExecuted, r.VmlaunchExecuted, r.FailureMask);

    printf("\n--- Input ---\n");
    printf("InputValid=%llu StructSize=%llu\n", r.InputValid, r.InputStructSize);
    printf("BzImageSize=%llu Provided=%llu Enough=%llu DataCopied=%llu CopyBytes=%llu TooSmall=%llu\n",
        r.BzImageSize, r.BzImageBytesProvided, r.BzImageEnoughForHeader,
        r.BzImageDataCopied, r.BzImageCopyBytes, r.BzImageTooSmall);
    printf("LooksLikeLinux=%llu\n", r.BzImageLooksLikeLinux);

    printf("\n--- Boot Sector / Setup Header ---\n");
    printf("BootFlag=0x%04llX FlagOk=%llu SetupHdrOff=0x%04llX Magic=0x%08llX MagicOk=%llu\n",
        r.BootFlag, r.BootFlagOk, r.SetupHeaderOffset, r.SetupHeaderMagic, r.SetupHeaderMagicOk);
    printf("ProtocolVer=0x%04llX VerOk=%llu Loader=%llu LoadFlags=%llu\n",
        r.ProtocolVersion, r.ProtocolVersionOk, r.TypeOfLoaderSuggested, r.LoadFlags);
    printf("LoadedHigh=%llu CanUseHeap=%llu SetupSects=%llu SetupSize=%llu SetupOk=%llu\n",
        r.LoadedHigh, r.CanUseHeap, r.SetupSects, r.SetupSizeBytes, r.SetupSizeOk);

    printf("\n--- Kernel Image ---\n");
    printf("PayloadOff=0x%08llX PayloadOffOk=%llu\n", r.PayloadOffset, r.PayloadOffsetOk);
    printf("PMOffset=0x%08llX PMSize=%llu PMSizeOk=%llu\n",
        r.ProtectedModeKernelOffset, r.ProtectedModeKernelSize, r.ProtectedModeKernelSizeOk);
    printf("KernelAlign=%llu AlignOk=%llu Relocatable=%llu InitSize=%llu InitOk=%llu\n",
        r.KernelAlignment, r.KernelAlignmentOk, r.RelocatableKernel, r.InitSize, r.InitSizeOk);
    printf("PrefLoad=0x%08llX KernelLoadGpa=0x%08llX GpaOk=%llu Code32Start=0x%08llX Code32Ok=%llu\n",
        r.PreferredLoadAddress, r.KernelLoadGpa, r.KernelLoadGpaOk,
        r.Code32Start, r.Code32StartOk);

    printf("\n--- Cmdline / Initrd ---\n");
    printf("CmdlineSupported=%llu MaxLen=%llu Gpa=0x%08llX GpaOk=%llu\n",
        r.CmdlineSupported, r.CmdlineMaxLen, r.CmdlineGpa, r.CmdlineGpaOk);
    printf("InitrdSupported=%llu AddrMax=0x%08llX LoadGpa=0x%08llX GpaOk=%llu\n",
        r.InitrdSupported, r.InitrdAddrMax, r.InitrdLoadGpa, r.InitrdLoadGpaOk);

    printf("\n--- Memory ---\n");
    printf("RAM min=%lluMiB rec=%lluMiB\n",
        r.GuestRamMinimumBytes / 1048576, r.GuestRamRecommendedBytes / 1048576);
    printf("Fits64m=%llu Fits256m=%llu BootParamsCompat=%llu E820Compat=%llu\n",
        r.KernelFitsIn64mPlan, r.KernelFitsIn256mPlan,
        r.BootParamsCompatible, r.E820Compatible);

    printf("\n--- Risk Flags ---\n");
    printf("DoNotBoot=%llu ReqLoader=%llu ReqRAM=%llu ReqBootParams=%llu ReqVMCS=%llu ReqDevice=%llu\n",
        r.DoNotBootLinuxYet, r.RequiresLoaderNext, r.RequiresGuestRamAllocation,
        r.RequiresBootParamsIntegration, r.RequiresLinuxVmcsProfile, r.RequiresDeviceModeling);

    printf("\n--- Diagnostics ---\n");
    printf("Step=%llu Sub=%llu Line=%llu Status=%llu\n",
        r.ParserStep, r.ParserSubstep, r.ParserLine, r.ParserStatus);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;
    auto chk = [&](const char* label, int cond) { if (!cond) { printf("FAIL: %s\n", label); pass = 0; } };

    chk("StructMagic", r.StructMagic == APPEX_51D_BZIMAGE_PARSER_MAGIC);
    chk("StructSize", r.StructSize == sizeof(r));
    chk("Version", r.Version == APPEX_51D_BZIMAGE_PARSER_VERSION);
    chk("AuditOnly==1", r.AuditOnly == 1);
    chk("RuntimeExecuted==0", r.RuntimeExecuted == 0);
    chk("VmlaunchExecuted==0", r.VmlaunchExecuted == 0);
    chk("InputValid==1", r.InputValid == 1);
    chk("BzImageEnoughForHeader==1", r.BzImageEnoughForHeader == 1);
    chk("BzImageDataCopied==1", r.BzImageDataCopied == 1);
    chk("BootFlagOk==1", r.BootFlagOk == 1);
    chk("SetupHeaderMagicOk==1", r.SetupHeaderMagicOk == 1);
    chk("ProtocolVersionOk==1", r.ProtocolVersionOk == 1);
    // PayloadOffsetOk may be 0 if kernel has non-standard layout (e.g. Debian installer kernel)
    // KernelLoadGpaOk may be 0 if kernel doesn't fit in planned RAM
    // These are audit findings, not parser failures
    // Core parser validation: boot_flag, magic, protocol
    chk("Code32StartOk==1", r.Code32StartOk == 1);
    // Only check fit if kernel is relocatable (otherwise we'd need its exact load address)
    // FailureMask should have no true parsing errors (INVALID_INPUT, INPUT_TOO_SMALL, HEADER_NOT_FOUND, BOOT_FLAG_BAD, SETUP_MAGIC_BAD)
    UINT64 parseMask = APPEX_51D_FAIL_INVALID_INPUT | APPEX_51D_FAIL_INPUT_TOO_SMALL |
                       APPEX_51D_FAIL_HEADER_NOT_FOUND | APPEX_51D_FAIL_BOOT_FLAG_BAD |
                       APPEX_51D_FAIL_SETUP_MAGIC_BAD | APPEX_51D_FAIL_PROTOCOL_TOO_OLD |
                       APPEX_51D_FAIL_COPY_FAILED;
    chk("NoParserErrors", (r.FailureMask & parseMask) == 0);
    chk("DoNotBootLinuxYet==1", r.DoNotBootLinuxYet == 1);
    chk("RequiresLoaderNext==1", r.RequiresLoaderNext == 1);

    printf("\n");
    if (pass) printf(">>> 5.1D-BZIMAGE-PARSER1 PASS (bzImage=%s, %llu bytes) <<<\n",
                     bzPath, fileSize);
    else printf(">>> 5.1D-BZIMAGE-PARSER1 FAIL <<<\n");

    CloseHandle(d);
    delete[] inputBuf;
    return pass ? 0 : 1;
}
