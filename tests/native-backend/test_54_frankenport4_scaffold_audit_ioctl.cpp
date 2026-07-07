// 5.4-FRANKENPORT4: Scaffold plan audit IOCTL test
// cl /EHsc test_54_frankenport4_scaffold_audit_ioctl.cpp

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

#define IOCTL_APPEX_54_FRANKENPORT4_SCAFFOLD_AUDIT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8E1, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_MAGIC 0x345246415F505850ULL

typedef struct _APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT {
    UINT64 Magic;
    UINT64 Version;
    UINT32 Status;
    UINT32 RuntimeForbidden;
    UINT32 CallerStackRejected;
    UINT32 DedicatedStackRequired;
    UINT32 HostStackContractPresent;
    UINT32 PreparedHostRspContractPresent;
    UINT32 VmcsHostRspWriteHelperAvailable;
    UINT32 VmcsHostRspWriteExecuted;
    UINT32 AsmSymbolsAvailable;
    UINT32 AsmStubExecuted;
    UINT32 VmxonExecuted;
    UINT32 VmlaunchExecuted;
    UINT32 VmresumeExecuted;
    UINT32 Old54LoopAbsent;
    UINT32 IoctlAuditOnly;
    UINT32 NoRuntime;
    UINT32 NoVmcsWrite;
    UINT32 NoAsmExecution;
    UINT32 NoVmxExecution;
    UINT32 Reserved[8];
} APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT;

static const char* DEVICE_PATH = "\\\\.\\AppexHyper";

static int g_failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("[FAIL] %s\n", msg); g_failures++; } \
    else { printf("[PASS] %s\n", msg); } \
} while(0)

BOOL OpenDevice(HANDLE* hDevice) {
    *hDevice = CreateFileA(DEVICE_PATH, GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    return (*hDevice != INVALID_HANDLE_VALUE);
}

BOOL SendAuditIoctl(HANDLE hDevice, APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT* result) {
    DWORD bytesReturned = 0;
    return DeviceIoControl(hDevice, IOCTL_APPEX_54_FRANKENPORT4_SCAFFOLD_AUDIT,
        NULL, 0, result, sizeof(*result), &bytesReturned, NULL);
}

void PrintResult(const APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT* r) {
    printf("  Magic: 0x%llX (expect 0x%llX)\n", r->Magic, (ULONGLONG)APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_MAGIC);
    printf("  Status: 0x%X\n", r->Status);
    printf("  RuntimeForbidden: %u\n", r->RuntimeForbidden);
    printf("  CallerStackRejected: %u\n", r->CallerStackRejected);
    printf("  DedicatedStackRequired: %u\n", r->DedicatedStackRequired);
    printf("  VmcsHostRspWriteExecuted: %u\n", r->VmcsHostRspWriteExecuted);
    printf("  AsmStubExecuted: %u\n", r->AsmStubExecuted);
    printf("  VmxonExecuted: %u\n", r->VmxonExecuted);
    printf("  VmlaunchExecuted: %u\n", r->VmlaunchExecuted);
    printf("  VmresumeExecuted: %u\n", r->VmresumeExecuted);
    printf("  IoctlAuditOnly: %u\n", r->IoctlAuditOnly);
    printf("  NoVmxExecution: %u\n", r->NoVmxExecution);
}

int TestAuditIoctl() {
    printf("=== --audit-ioctl ===\n");
    printf("  Struct size (user): %zu\n", sizeof(APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT));
    HANDLE hDevice;
    if (!OpenDevice(&hDevice)) {
        printf("[FAIL] Open device failed\n");
        return 1;
    }
    APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT result;
    memset(&result, 0xCC, sizeof(result));
    DWORD bytesReturned = 0;
    BOOL ok = DeviceIoControl(hDevice, IOCTL_APPEX_54_FRANKENPORT4_SCAFFOLD_AUDIT,
        NULL, 0, &result, sizeof(result), &bytesReturned, NULL);
    printf("  DeviceIoControl: %d, LastError: %u, BytesReturned: %u\n", ok, GetLastError(), bytesReturned);
    if (!ok) {
        CloseHandle(hDevice);
        return 1;
    }
    PrintResult(&result);
    CHECK(result.Magic == APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_MAGIC, "Magic check");
    CHECK(result.Status == 0, "Status=SUCCESS");
    CHECK(result.IoctlAuditOnly == 1, "IoctlAuditOnly");
    CloseHandle(hDevice);
    return g_failures;
}

int TestNoVmxExecution() {
    printf("=== --no-vmx-execution ===\n");
    HANDLE hDevice;
    if (!OpenDevice(&hDevice)) return 1;
    APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT result;
    memset(&result, 0, sizeof(result));
    SendAuditIoctl(hDevice, &result);
    CHECK(result.VmxonExecuted == 0, "VmxonExecuted=0");
    CHECK(result.VmlaunchExecuted == 0, "VmlaunchExecuted=0");
    CHECK(result.VmresumeExecuted == 0, "VmresumeExecuted=0");
    CHECK(result.NoVmxExecution == 1, "NoVmxExecution=1");
    CloseHandle(hDevice);
    return g_failures;
}

int TestNoVmcsWrite() {
    printf("=== --no-vmcs-write ===\n");
    HANDLE hDevice;
    if (!OpenDevice(&hDevice)) return 1;
    APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT result;
    memset(&result, 0, sizeof(result));
    SendAuditIoctl(hDevice, &result);
    CHECK(result.VmcsHostRspWriteExecuted == 0, "VmcsWriteExecuted=0");
    CHECK(result.NoVmcsWrite == 1, "NoVmcsWrite=1");
    CloseHandle(hDevice);
    return g_failures;
}

int TestNoAsmExecution() {
    printf("=== --no-asm-execution ===\n");
    HANDLE hDevice;
    if (!OpenDevice(&hDevice)) return 1;
    APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT result;
    memset(&result, 0, sizeof(result));
    SendAuditIoctl(hDevice, &result);
    CHECK(result.AsmStubExecuted == 0, "AsmStubExecuted=0");
    CHECK(result.NoAsmExecution == 1, "NoAsmExecution=1");
    CloseHandle(hDevice);
    return g_failures;
}

int TestNoOld54Loop() {
    printf("=== --no-old-54-loop ===\n");
    HANDLE hDevice;
    if (!OpenDevice(&hDevice)) return 1;
    APPEX_FRANKENPORT4_SCAFFOLD_AUDIT_RESULT result;
    memset(&result, 0, sizeof(result));
    SendAuditIoctl(hDevice, &result);
    CHECK(result.Old54LoopAbsent == 1, "Old54LoopAbsent=1");
    CloseHandle(hDevice);
    return g_failures;
}

int main(int argc, char* argv[]) {
    const char* mode = (argc > 1) ? argv[1] : "--audit-ioctl";
    int ret = 0;
    if (strcmp(mode, "--audit-ioctl") == 0) ret = TestAuditIoctl();
    else if (strcmp(mode, "--no-vmx-execution") == 0) ret = TestNoVmxExecution();
    else if (strcmp(mode, "--no-vmcs-write") == 0) ret = TestNoVmcsWrite();
    else if (strcmp(mode, "--no-asm-execution") == 0) ret = TestNoAsmExecution();
    else if (strcmp(mode, "--no-old-54-loop") == 0) ret = TestNoOld54Loop();
    else { printf("Unknown mode: %s\n", mode); return 1; }
    if (ret == 0) printf("\n[PASS]\n"); else printf("\n[FAIL]\n");
    return ret;
}
