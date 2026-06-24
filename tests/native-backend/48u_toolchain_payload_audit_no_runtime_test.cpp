#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver()
{
    return CreateFileA("\\\\.\\AppexHyper",
                       GENERIC_READ | GENERIC_WRITE,
                       0,
                       NULL,
                       OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL,
                       NULL);
}

static bool CallIoctl(HANDLE driver, DWORD code, void* out, DWORD outLen, const char* label)
{
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, code, NULL, 0, out, outLen, &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("%-50s ok=%s err=%lu bytes=%lu/%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err,
                bytes,
                outLen);
    return ok && bytes == outLen;
}

static UINT32 ComputeChecksum32(const UCHAR* data, DWORD len)
{
    UINT32 sum = 0;
    for (DWORD i = 0; i < len; ++i) {
        sum += data[i];
    }
    return sum;
}

int main()
{
    std::printf("================================================================\n");
    std::printf(" APPEX 4.8U-FIX1 Toolchain Payload Audit No-Runtime Test\n");
    std::printf(" Audit IOCTL: 0x864 (48U_FIX1)\n");
    std::printf(" Validates force-stable Imm64 encoding after BSOD1 fix.\n");
    std::printf(" Runtime IOCTL 0x862 is NOT executed by this test.\n");
    std::printf("================================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // ======== Step 1: Payload binary validation ========
    std::printf("--- Step 1: Payload Binary Validation ---\n");
    HANDLE f = CreateFileA("payloads/guest_flat/build/payload_48u.bin",
                           GENERIC_READ, FILE_SHARE_READ, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    bool fileOk = (f != INVALID_HANDLE_VALUE);
    std::printf("  payload_48u.bin exists:        %s\n", fileOk ? "PASS" : "FAIL");
    pass = fileOk && pass;

    if (!fileOk) {
        CloseHandle(d);
        return 1;
    }

    UCHAR bin[128] = {};
    DWORD binSize = 0;
    ReadFile(f, bin, sizeof(bin), &binSize, NULL);
    CloseHandle(f);

    // 1a. Size = 60 (was 55 before fix)
    bool size60 = (binSize == 60);
    std::printf("  Payload size = 60 (4.8T-match): %s (got %lu)\n",
                size60 ? "PASS" : "FAIL", binSize);
    pass = size60 && pass;

    // 1b. Checksum = 5924
    UINT32 cksum = ComputeChecksum32(bin, binSize);
    bool cksumOk = (cksum == 5924);
    std::printf("  Checksum32 = 5924:              %s (got %u)\n",
                cksumOk ? "PASS" : "FAIL", cksum);
    pass = cksumOk && pass;

    // 1c. Serial = UCMH
    char foundSerial[5] = {};
    int si = 0;
    for (DWORD i = 0; i + 1 < binSize && si < 4; ++i) {
        if (bin[i] == 0xB0) {
            UCHAR c = bin[i+1];
            if (c == 'U' || c == 'C' || c == 'M' || c == 'H') {
                foundSerial[si++] = (char)c;
            }
        }
    }
    foundSerial[4] = '\0';
    bool serialUcmh = (strcmp(foundSerial, "UCMH") == 0);
    std::printf("  Serial 'UCMH':                  %s (got '%s')\n",
                serialUcmh ? "PASS" : "FAIL", foundSerial);
    pass = serialUcmh && pass;

    // 1d. Imm64 encoding at offset 0x2E: 48 B8 00 70 00 00 00 00 00 00
    // This is the CRITICAL fix: NASM was optimizing this to mov eax (5 bytes).
    // Now it MUST be the full 10-byte REX.W mov rax, imm64.
    const UCHAR expectedImm64[10] = {
        0x48, 0xB8, 0x00, 0x70, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    };
    bool imm64Present = (binSize >= 0x2E + 10);
    if (imm64Present) {
        for (int i = 0; i < 10; ++i) {
            if (bin[0x2E + i] != expectedImm64[i]) {
                imm64Present = false;
                break;
            }
        }
    }
    std::printf("  Imm64 @0x2E (48 B8 00 70 ...):  %s\n",
                imm64Present ? "PASS" : "FAIL");
    if (!imm64Present) {
        std::printf("    Bytes at 0x2E: ");
        for (DWORD i = 0; i < 10 && 0x2E + i < binSize; ++i) {
            std::printf("%02X ", bin[0x2E + i]);
        }
        std::printf("\n");
    }
    pass = imm64Present && pass;

    // 1e. PfLoadInstruction: mov rax,[rax] at offset 0x38 = 48 8B 00
    bool loadPresent = (binSize >= 0x38 + 3 &&
                        bin[0x38] == 0x48 &&
                        bin[0x39] == 0x8B &&
                        bin[0x3A] == 0x00);
    std::printf("  mov rax,[rax] @0x38 (48 8B 00): %s\n",
                loadPresent ? "PASS" : "FAIL");
    pass = loadPresent && pass;

    // 1f. HLT at offset 0x3B
    bool hltPresent = (binSize >= 0x3B + 1 && bin[0x3B] == 0xF4);
    std::printf("  HLT @0x3B:                      %s\n",
                hltPresent ? "PASS" : "FAIL");
    pass = hltPresent && pass;

    // 1g. Full end sequence matches 4.8T: 48 B8 ... 48 8B 00 F4
    const UCHAR expectedSeq[14] = {
        0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x48, 0x8B, 0x00, 0xF4
    };
    UINT64 seqOffset = 0x2E; // expected in 60-byte payload
    bool seqMatch = (binSize >= seqOffset + sizeof(expectedSeq));
    if (seqMatch) {
        for (DWORD i = 0; i < sizeof(expectedSeq); ++i) {
            if (bin[seqOffset + i] != expectedSeq[i]) {
                seqMatch = false;
                break;
            }
        }
    }
    std::printf("  Full #PF sequence matches 4.8T: %s\n",
                seqMatch ? "PASS" : "FAIL");
    pass = seqMatch && pass;

    // 1h. Byte-exact comparison with 4.8T (only serial char should differ)
    // 4.8T had 'L' (0x4C) at offset 5; 4.8U has 'U' (0x55)
    bool onlySerialDiff = true;
    UCHAR expected48T[60] = {
        0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x4C, 0xEE,
        0x31, 0xC0, 0x0F, 0xA2,
        0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x43, 0xEE,
        0xB9, 0x80, 0x00, 0x00, 0xC0, 0x0F, 0x32,
        0xB9, 0x80, 0x00, 0x00, 0xC0, 0xB8, 0x01, 0x0D, 0x00, 0x00,
        0x31, 0xD2, 0x0F, 0x30,
        0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x4D, 0xEE,
        0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x48, 0x8B, 0x00, 0xF4
    };
    // Replace 'L' with 'U' for 4.8U comparison
    expected48T[5] = 0x55; // 'U'
    if (binSize == sizeof(expected48T)) {
        for (DWORD i = 0; i < binSize; ++i) {
            if (bin[i] != expected48T[i]) {
                onlySerialDiff = false;
                std::printf("    Byte mismatch at offset %u: got 0x%02X expected 0x%02X\n",
                            i, bin[i], expected48T[i]);
                break;
            }
        }
    } else {
        onlySerialDiff = false;
    }
    std::printf("  Byte-exact with 4.8T (s/U/L):   %s\n",
                onlySerialDiff ? "PASS" : "FAIL");
    pass = onlySerialDiff && pass;

    // ======== Step 2: APXP header validation ========
    std::printf("\n--- Step 2: APXP Header Validation ---\n");
    HANDLE apxf = CreateFileA("payloads/guest_flat/build/payload_48u.apxg",
                              GENERIC_READ, FILE_SHARE_READ, NULL,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    bool apxgOk = (apxf != INVALID_HANDLE_VALUE);
    std::printf("  payload_48u.apxg exists:        %s\n", apxgOk ? "PASS" : "FAIL");
    pass = apxgOk && pass;

    if (apxgOk) {
        UCHAR apxgBuf[512] = {};
        DWORD apxgSize = 0;
        ReadFile(apxf, apxgBuf, sizeof(apxgBuf), &apxgSize, NULL);
        CloseHandle(apxf);

        PAPPEX_GUEST_PAYLOAD_HEADER hdr = (PAPPEX_GUEST_PAYLOAD_HEADER)apxgBuf;

        bool magicOk = (hdr->Magic == APPEX_48T_HEADER_MAGIC);
        std::printf("  Magic=APXP:                     %s\n", magicOk ? "PASS" : "FAIL");
        pass = magicOk && pass;

        bool verOk = (hdr->Version == APPEX_48T_HEADER_VERSION);
        std::printf("  Version=1:                      %s\n", verOk ? "PASS" : "FAIL");
        pass = verOk && pass;

        bool hszOk = (hdr->HeaderSize == sizeof(APPEX_GUEST_PAYLOAD_HEADER));
        std::printf("  HeaderSize=128:                 %s\n", hszOk ? "PASS" : "FAIL");
        pass = hszOk && pass;

        bool pszOk = (hdr->PayloadSize == 60);
        std::printf("  PayloadSize=60:                 %s (got %u)\n",
                    pszOk ? "PASS" : "FAIL", hdr->PayloadSize);
        pass = pszOk && pass;

        bool totalOk = (hdr->TotalSize == 128 + 60);
        std::printf("  TotalSize=188:                  %s\n", totalOk ? "PASS" : "FAIL");
        pass = totalOk && pass;

        bool entryOk = (hdr->EntryGpa == 0 && hdr->LoadGpa == 0);
        std::printf("  EntryGpa=LoadGpa=0x0000:        %s\n", entryOk ? "PASS" : "FAIL");
        pass = entryOk && pass;

        bool handlerGpaOk = (hdr->HandlerGpa == 0x0100);
        std::printf("  HandlerGpa=0x0100:              %s\n", handlerGpaOk ? "PASS" : "FAIL");
        pass = handlerGpaOk && pass;

        bool gdtOk = (hdr->GdtGpa == 0x0700);
        std::printf("  GdtGpa=0x0700:                  %s\n", gdtOk ? "PASS" : "FAIL");
        pass = gdtOk && pass;

        bool idtOk = (hdr->IdtGpa == 0x0800);
        std::printf("  IdtGpa=0x0800:                  %s\n", idtOk ? "PASS" : "FAIL");
        pass = idtOk && pass;

        bool ptOk = (hdr->PageTablesGpa == 0x1000);
        std::printf("  PageTablesGpa=0x1000:           %s\n", ptOk ? "PASS" : "FAIL");
        pass = ptOk && pass;

        bool stackOk = (hdr->StackGpa == 0x6000);
        std::printf("  StackGpa=0x6000:                %s\n", stackOk ? "PASS" : "FAIL");
        pass = stackOk && pass;

        bool pfGlaOk = (hdr->PfTestGla == 0x7000);
        std::printf("  PfTestGla=0x7000:               %s\n", pfGlaOk ? "PASS" : "FAIL");
        pass = pfGlaOk && pass;

        bool magicValOk = (hdr->ExpectedMagic == 0x1122AA55CC33DD44ULL);
        std::printf("  ExpectedMagic=0x1122AA55CC33DD44: %s\n", magicValOk ? "PASS" : "FAIL");
        pass = magicValOk && pass;

        // Layout: payload (0x00-0x3B) vs handler (0x100)
        bool layoutOk = (hdr->LoadGpa + hdr->PayloadSize <= hdr->HandlerGpa);
        std::printf("  Payload ends before Handler:    %s (0x%llX <= 0x%llX)\n",
                    layoutOk ? "PASS" : "FAIL",
                    hdr->LoadGpa + hdr->PayloadSize,
                    hdr->HandlerGpa);
        pass = layoutOk && pass;

        // Handler (17 bytes) ends before GDT
        bool handlerNoConflict = (hdr->HandlerGpa + 17 <= hdr->GdtGpa);
        std::printf("  Handler ends before GDT:        %s (0x%llX <= 0x%llX)\n",
                    handlerNoConflict ? "PASS" : "FAIL",
                    hdr->HandlerGpa + 17,
                    hdr->GdtGpa);
        pass = handlerNoConflict && pass;
    }

    // ======== Step 3: Driver audit IOCTL (0x864) ========
    std::printf("\n--- Step 3: Driver Audit (IOCTL 0x864) ---\n");
    APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT audit = {};
    bool auditOk = CallIoctl(d,
                             IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME,
                             &audit,
                             sizeof(audit),
                             "48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME");
    pass = auditOk && pass;

    if (auditOk) {
        std::printf("  Runtime=%llu Vmxon=%llu Vmlaunch=%llu Vmresume=%llu\n",
                    audit.Runtime, audit.Vmxon, audit.Vmlaunch, audit.Vmresume);
        std::printf("  PayloadFileLoaded=%llu HeaderValid=%llu ChecksumMatches=%llu PayloadSize=%llu\n",
                    audit.PayloadFileLoaded, audit.HeaderValid,
                    audit.ChecksumMatches, audit.PayloadSize);
        std::printf("  HandlerGpaValid=%llu HandlerBytesPresent=%llu HandlerDoesNotOverlap=%llu\n",
                    audit.HandlerGpaValid, audit.HandlerBytesPresent,
                    audit.HandlerDoesNotOverlapPayload);
        std::printf("  PfHandlerTargetMatchesIdt=%llu LayoutNoConflict=%llu\n",
                    audit.PfHandlerTargetMatchesIdt, audit.LayoutNoConflict);
        std::printf("  Gate0x862Blocked=%llu\n", audit.Gate0x862BlockedAfterCrash);
        std::printf("  PfMovRaxImm64Encoding=%llu PfMovRaxImm64BytesMatch=%llu\n",
                    audit.PfMovRaxImm64EncodingPresent, audit.PfMovRaxImm64BytesMatch);
        std::printf("  PfLoadInstruction=%llu PfSequenceMatches48T=%llu\n",
                    audit.PfLoadInstructionPresent, audit.PfSequenceMatches48T);
        std::printf("  PfInstructionOffset=%llu ExpectedPfRip=0x%llX\n",
                    audit.PfInstructionOffset, audit.ExpectedPfRip);
        std::printf("  FailureMask=0x%llX Flags=0x%llX\n", audit.FailureMask, audit.Flags);

        pass = (audit.Runtime == 0 && audit.Vmxon == 0 &&
                audit.Vmlaunch == 0 && audit.Vmresume == 0) && pass;
        pass = (audit.PayloadFileLoaded == 1 && audit.HeaderValid == 1 &&
                audit.ChecksumMatches == 1) && pass;
        pass = (audit.PayloadSize == 60) && pass;
        pass = (audit.HandlerGpaValid == 1 && audit.HandlerBytesPresent == 1 &&
                audit.HandlerDoesNotOverlapPayload == 1) && pass;
        pass = (audit.PfHandlerTargetMatchesIdt == 1 && audit.LayoutNoConflict == 1) && pass;
        pass = (audit.Gate0x862BlockedAfterCrash == 1) && pass;
        // FIX1 Imm64 validation
        pass = (audit.PfMovRaxImm64EncodingPresent == 1 &&
                audit.PfMovRaxImm64BytesMatch == 1) && pass;
        pass = (audit.PfLoadInstructionPresent == 1 &&
                audit.PfSequenceMatches48T == 1) && pass;
        pass = (audit.PfInstructionOffset == 0x2E) && pass;
        pass = (audit.ExpectedPfRip == 0x111) && pass;
        pass = (audit.FailureMask == 0 &&
                (audit.Flags & APPEX_48U_AUDIT_FLAG_FINAL_PASS) != 0) && pass;
    }

    // ======== Step 4: Gate verification ========
    std::printf("\n--- Step 4: Gate Verification ---\n");
    HANDLE gateF = CreateFileA("C:\\APPEXTest\\logs\\runtime_gate_blocked.json",
                               GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    bool gateExists = (gateF != INVALID_HANDLE_VALUE);
    std::printf("  Gate file exists:               %s\n", gateExists ? "PASS" : "FAIL");
    pass = gateExists && pass;
    if (gateExists) {
        CloseHandle(gateF);
    }

    HANDLE stateF = CreateFileA("C:\\APPEXTest\\logs\\last_runtime_state.json",
                                GENERIC_READ, FILE_SHARE_READ, NULL,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    bool stateExists = (stateF != INVALID_HANDLE_VALUE);
    std::printf("  Runtime state file exists:      %s\n", stateExists ? "PASS" : "FAIL");
    pass = stateExists && pass;
    if (stateExists) {
        CloseHandle(stateF);
    }

    CloseHandle(d);

    std::printf("\n=== 4.8U-FIX1 TOOLCHAIN PAYLOAD AUDIT NO-RUNTIME %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
