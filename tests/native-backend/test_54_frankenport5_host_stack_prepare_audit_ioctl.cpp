// 5.4-FRANKENPORT5: Host stack alloc + PrepareHostRsp audit IOCTL test
// Build: cl /EHsc test_54_frankenport5_host_stack_prepare_audit_ioctl.cpp

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

#define IOCTL_APPEX_54_FRANKENPORT5_HOST_STACK_PREPARE_AUDIT \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8E2, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_FRANKENPORT5_HOST_STACK_PREPARE_AUDIT_MAGIC 0x355246415F505850ULL
#define APPEX_HOST_RSP_SOURCE_DEDICATED_STACK 1

typedef struct _APPEX_FRANKENPORT5_HOST_STACK_PREPARE_AUDIT_RESULT {
    UINT64 Magic; UINT64 Version; UINT32 Status; UINT32 IoctlAuditOnly;
    UINT32 RuntimeForbidden; UINT32 CallerStackRejected; UINT32 DedicatedStackRequired;
    UINT32 HostStackAllocateAttempted; UINT32 HostStackAllocated; UINT32 HostStackValidated;
    UINT32 HostStackFreed; UINT32 HostStackPoisoned;
    UINT32 HostStackCanaryLowValid; UINT32 HostStackCanaryHighValid;
    UINT64 HostStackSize; UINT64 StackTop; UINT64 StackBottom; UINT32 StackAlignmentValid;
    UINT32 PrepareHostRspAttempted; UINT32 PrepareHostRspSucceeded;
    UINT64 PreparedHostRsp; UINT32 PreparedHostRspValid;
    UINT32 PreparedHostRspSource; UINT32 PreparedHostRspFromDedicatedStack;
    UINT32 CallerRspUsedAsHostRsp; UINT32 VmcsHostRspWriteExecuted;
    UINT32 AsmStubExecuted; UINT32 VmxonExecuted; UINT32 VmlaunchExecuted;
    UINT32 VmresumeExecuted; UINT32 NoRuntime; UINT32 NoVmcsWrite;
    UINT32 NoAsmExecution; UINT32 NoVmxExecution; UINT32 Old54LoopAbsent;
    UINT32 Reserved[8];
} RESULT;

static const char* DEVICE_PATH = "\\\\.\\AppexHyper";
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { printf("[FAIL] %s\n", msg); g_fail++; } \
    else { printf("[PASS] %s\n", msg); } \
} while(0)

BOOL OpenDevice(HANDLE* h) {
    *h = CreateFileA(DEVICE_PATH, GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    return (*h != INVALID_HANDLE_VALUE);
}

BOOL SendIoctl(HANDLE h, RESULT* r) {
    DWORD ret = 0;
    return DeviceIoControl(h, IOCTL_APPEX_54_FRANKENPORT5_HOST_STACK_PREPARE_AUDIT,
        NULL, 0, r, sizeof(*r), &ret, NULL);
}

void PrintResult(const RESULT* r) {
    printf("  Status=0x%X Alloc=%u Valid=%u Freed=%u Poison=%u\n",
        r->Status, r->HostStackAllocated, r->HostStackValidated, r->HostStackFreed, r->HostStackPoisoned);
    printf("  PrepareRspAttempt=%u Succeed=%u Valid=%u Source=%u FromDed=%u CallerRspUsed=%u\n",
        r->PrepareHostRspAttempted, r->PrepareHostRspSucceeded, r->PreparedHostRspValid,
        r->PreparedHostRspSource, r->PreparedHostRspFromDedicatedStack, r->CallerRspUsedAsHostRsp);
    printf("  VMCSWrite=%u Asm=%u VMXON=%u VMLAUNCH=%u VMRESUME=%u\n",
        r->VmcsHostRspWriteExecuted, r->AsmStubExecuted, r->VmxonExecuted,
        r->VmlaunchExecuted, r->VmresumeExecuted);
}

int RunTest(const char* mode) {
    HANDLE h; RESULT r; memset(&r, 0, sizeof(r));
    if (!OpenDevice(&h)) { printf("[FAIL] Open device\n"); return 1; }
    if (!SendIoctl(h, &r)) { printf("[FAIL] IOCTL err=%u\n", GetLastError()); CloseHandle(h); return 1; }

    if (strcmp(mode, "--audit-ioctl") == 0) {
        printf("=== --audit-ioctl ===\n"); PrintResult(&r);
        CHECK(r.Magic == APPEX_FRANKENPORT5_HOST_STACK_PREPARE_AUDIT_MAGIC, "Magic");
        CHECK(r.IoctlAuditOnly == 1, "IoctlAuditOnly");
        CHECK(r.Status == 0, "Status");
    } else if (strcmp(mode, "--host-stack-allocate-validate-free") == 0) {
        printf("=== --host-stack-allocate-validate-free ===\n");
        CHECK(r.HostStackAllocateAttempted == 1, "AllocAttempted");
        CHECK(r.HostStackAllocated == 1, "Allocated");
        CHECK(r.HostStackValidated == 1, "Validated");
        CHECK(r.HostStackFreed == 1, "Freed");
        CHECK(r.HostStackPoisoned == 1, "Poisoned");
        CHECK(r.HostStackCanaryLowValid == 1, "CanaryLow");
        CHECK(r.HostStackCanaryHighValid == 1, "CanaryHigh");
        CHECK(r.StackAlignmentValid == 1, "Alignment");
    } else if (strcmp(mode, "--prepare-host-rsp") == 0) {
        printf("=== --prepare-host-rsp ===\n");
        CHECK(r.PrepareHostRspAttempted == 1, "Attempted");
        CHECK(r.PrepareHostRspSucceeded == 1, "Succeeded");
        CHECK(r.PreparedHostRspValid == 1, "Valid");
        CHECK(r.PreparedHostRspSource == APPEX_HOST_RSP_SOURCE_DEDICATED_STACK, "Source=DEDICATED");
        CHECK(r.PreparedHostRspFromDedicatedStack == 1, "FromDedicated");
    } else if (strcmp(mode, "--caller-stack-rejected") == 0) {
        printf("=== --caller-stack-rejected ===\n");
        CHECK(r.CallerStackRejected == 1, "CallerStackRejected");
        CHECK(r.CallerRspUsedAsHostRsp == 0, "CallerRspNotUsed");
        CHECK(r.DedicatedStackRequired == 1, "DedicatedStackReq");
    } else if (strcmp(mode, "--no-vmx-execution") == 0) {
        printf("=== --no-vmx-execution ===\n");
        CHECK(r.VmxonExecuted == 0, "VMXON=0");
        CHECK(r.VmlaunchExecuted == 0, "VMLAUNCH=0");
        CHECK(r.VmresumeExecuted == 0, "VMRESUME=0");
        CHECK(r.NoVmxExecution == 1, "NoVmxExecution");
    } else if (strcmp(mode, "--no-vmcs-write") == 0) {
        printf("=== --no-vmcs-write ===\n");
        CHECK(r.VmcsHostRspWriteExecuted == 0, "VMCSWrite=0");
        CHECK(r.NoVmcsWrite == 1, "NoVmcsWrite");
    } else if (strcmp(mode, "--no-asm-execution") == 0) {
        printf("=== --no-asm-execution ===\n");
        CHECK(r.AsmStubExecuted == 0, "Asm=0");
        CHECK(r.NoAsmExecution == 1, "NoAsm");
    } else if (strcmp(mode, "--no-old-54-loop") == 0) {
        printf("=== --no-old-54-loop ===\n");
        CHECK(r.Old54LoopAbsent == 1, "Old54Absent");
    } else {
        printf("Unknown mode: %s\n", mode); CloseHandle(h); return 1;
    }
    CloseHandle(h);
    if (g_fail == 0) printf("[PASS]\n"); else printf("[FAIL]\n");
    return g_fail;
}

int main(int argc, char* argv[]) {
    const char* mode = (argc > 1) ? argv[1] : "--audit-ioctl";
    return RunTest(mode);
}
