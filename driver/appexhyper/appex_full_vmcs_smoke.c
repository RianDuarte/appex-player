// APPEXPlayer - Full VMCS Setup Smoke Test No-Launch
// Fase 4.7C: Full VMCS setup with controls, host state, guest state.
// Executes:
//   CR4.VMXE ON -> VMXON -> VMCLEAR -> VMPTRLD ->
//   VMWRITE (controls + host state + guest state) ->
//   VMREAD validation -> VMCLEAR -> VMXOFF -> CR4 restore
// No VMLAUNCH, no VMRESUME, no INVEPT, no guest code.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_full_vmcs_smoke.h"
#include "inc/appexhyper.h"

#define IA32_VMX_BASIC          0x00000480
#define IA32_EFER               0xC0000080
#define IA32_PAT                0x00000277
#define MSR_FS_BASE             0xC0000100
#define MSR_GS_BASE             0xC0000101
#define IA32_SYSENTER_CS        0x00000174
#define IA32_SYSENTER_ESP       0x00000175
#define IA32_SYSENTER_EIP       0x00000176
#define CR4_VMXE                (1ULL << 13)
#define IA32_VMX_CR0_FIXED0     0x00000486
#define IA32_VMX_CR4_FIXED0     0x00000488
#define POOL_TAG_VMXON          'XMVN'
#define POOL_TAG_VMCS           'SMVC'

// VMCS field encodings
#define VMCS_VM_INSTRUCTION_ERROR   0x00004400
#define VMCS_GUEST_VMCS_LINK_PTR    0x00002800
#define VMCS_EXCEPTION_BITMAP       0x00004004
#define VMCS_PIN_BASED_CTLS         0x00004000
#define VMCS_CPU_BASED_CTLS         0x00004002
#define VMCS_CPU_BASED_CTLS2        0x0000401E
#define VMCS_EXIT_CTLS              0x0000400C
#define VMCS_ENTRY_CTLS             0x00004012

#define VMCS_HOST_CR0               0x00006C00
#define VMCS_HOST_CR3               0x00006C02
#define VMCS_HOST_CR4               0x00006C04
#define VMCS_HOST_FS_BASE           0x00006C06
#define VMCS_HOST_GS_BASE           0x00006C08
#define VMCS_HOST_TR_BASE           0x00006C0A
#define VMCS_HOST_GDTR_BASE         0x00006C0C
#define VMCS_HOST_IDTR_BASE         0x00006C0E
#define VMCS_HOST_SYSENTER_ESP      0x00006C10
#define VMCS_HOST_SYSENTER_EIP      0x00006C12
#define VMCS_HOST_RSP               0x00006C14
#define VMCS_HOST_RIP               0x00006C16
#define VMCS_HOST_CS_SELECTOR       0x00000C02
#define VMCS_HOST_SS_SELECTOR       0x00000C04
#define VMCS_HOST_DS_SELECTOR       0x00000C06
#define VMCS_HOST_ES_SELECTOR       0x00000C00
#define VMCS_HOST_FS_SELECTOR       0x00000C08
#define VMCS_HOST_GS_SELECTOR       0x00000C0A
#define VMCS_HOST_TR_SELECTOR       0x00000C0C
#define VMCS_HOST_SYSENTER_CS       0x00004C00
#define VMCS_HOST_IA32_EFER         0x00002C02

#define VMCS_GUEST_CR0              0x00006800
#define VMCS_GUEST_CR3              0x00006802
#define VMCS_GUEST_CR4              0x00006804
#define VMCS_GUEST_RSP              0x0000681C
#define VMCS_GUEST_RIP              0x0000681E
#define VMCS_GUEST_RFLAGS           0x00006820
#define VMCS_GUEST_GDTR_BASE        0x00006816
#define VMCS_GUEST_GDTR_LIMIT       0x00004810
#define VMCS_GUEST_IDTR_BASE        0x00006818
#define VMCS_GUEST_IDTR_LIMIT       0x00004812
#define VMCS_GUEST_IA32_DEBUGCTL    0x00002802
#define VMCS_GUEST_IA32_PAT         0x00002804
#define VMCS_GUEST_IA32_EFER        0x00002806
#define VMCS_GUEST_DR7              0x0000681A
#define VMCS_GUEST_INTERRUPTIBILITY 0x00004824
#define VMCS_GUEST_ACTIVITY         0x00004826
#define VMCS_GUEST_SYSENTER_CS      0x0000482A
#define VMCS_GUEST_SYSENTER_ESP     0x00006824
#define VMCS_GUEST_SYSENTER_EIP     0x00006826

#define VMCS_GUEST_CS_SELECTOR      0x00000802
#define VMCS_GUEST_SS_SELECTOR      0x00000804
#define VMCS_GUEST_DS_SELECTOR      0x00000806
#define VMCS_GUEST_ES_SELECTOR      0x00000800
#define VMCS_GUEST_FS_SELECTOR      0x00000808
#define VMCS_GUEST_GS_SELECTOR      0x0000080A
#define VMCS_GUEST_TR_SELECTOR      0x0000080E

#define VMCS_GUEST_CS_BASE          0x00006808
#define VMCS_GUEST_SS_BASE          0x0000680A
#define VMCS_GUEST_DS_BASE          0x0000680C
#define VMCS_GUEST_ES_BASE          0x00006806
#define VMCS_GUEST_FS_BASE          0x0000680E
#define VMCS_GUEST_GS_BASE          0x00006810
#define VMCS_GUEST_TR_BASE          0x00006814

#define VMCS_GUEST_CS_LIMIT         0x00004802
#define VMCS_GUEST_SS_LIMIT         0x00004804
#define VMCS_GUEST_DS_LIMIT         0x00004806
#define VMCS_GUEST_ES_LIMIT         0x00004800
#define VMCS_GUEST_FS_LIMIT         0x00004808
#define VMCS_GUEST_GS_LIMIT         0x0000480A
#define VMCS_GUEST_TR_LIMIT         0x0000480E

#define VMCS_GUEST_CS_ACCESS_RIGHTS  0x00004816
#define VMCS_GUEST_SS_ACCESS_RIGHTS  0x00004818
#define VMCS_GUEST_DS_ACCESS_RIGHTS  0x0000481A
#define VMCS_GUEST_ES_ACCESS_RIGHTS  0x00004814
#define VMCS_GUEST_FS_ACCESS_RIGHTS  0x0000481C
#define VMCS_GUEST_GS_ACCESS_RIGHTS  0x0000481E
#define VMCS_GUEST_TR_ACCESS_RIGHTS  0x00004822

#define VMCS_GUEST_PENDING_DBG       0x00006822

// Control field count: PIN + CPU + CPU2 + EXIT + ENTRY + EXCEPTION + LINK
#define FULL_CTRL_COUNT  7

// Host state field count
#define FULL_HOST_COUNT  21

// Guest state field count
#define FULL_GUEST_COUNT 42

#define GUEST_DR7_SAFE_VALUE        0x400ULL
#define GUEST_DEBUGCTL_SAFE_VALUE   0ULL

typedef struct _VMCS_FIELD_ENTRY {
    UINT64 Encoding;
    UINT64 Value;
} VMCS_FIELD_ENTRY;

static UINT64 ReadTrBase(UINT64 gdtrBase, UINT32 gdtrLimit, USHORT trSel) {
    UINT64 descOffset = trSel & ~0x7ULL;
    UINT64 trBase = 0;
    if (trSel == 0 || descOffset + 15 > gdtrLimit) return 0;
    __try {
        PUCHAR entry = (PUCHAR)(gdtrBase + descOffset);
        trBase = (UINT64)entry[2] | ((UINT64)entry[3] << 8) |
                 ((UINT64)entry[4] << 16) | ((UINT64)entry[7] << 24);
        trBase |= ((UINT64)*(UINT32*)(entry + 8) << 32);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return trBase;
}

static UINT64 ReadCr0Fixed0(void) {
    return __readmsr(IA32_VMX_CR0_FIXED0);
}
static UINT64 ReadCr4Fixed0(void) {
    return __readmsr(IA32_VMX_CR4_FIXED0);
}

NTSTATUS AppexFullVmcsSetupSmokeNoLaunch(PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT Result)
{
    ULONG_PTR prevAff = 0;
    PVOID vmxonAlloc = NULL, vmxonRegion = NULL;
    PVOID vmcsAlloc = NULL, vmcsRegion = NULL;
    PHYSICAL_ADDRESS vmxonPa, vmcsPa;
    UINT64 vmcsRegionPa = 0;
    BOOLEAN vmxonStarted = FALSE;
    BOOLEAN vmcsLoaded = FALSE;
    UINT64 cr0Fixed0, cr4Fixed0;
    UINT64 hostCr0, hostCr3, hostCr4, hostEfer;
    USHORT csSel, ssSel, dsSel, esSel, fsSel, gsSel, trSel;
    UINT64 gdtrBase, idtrBase;
    UINT32 gdtrLimit, idtrLimit;
    UINT64 trBase;
    UINT64 hostFsBase, hostGsBase;
    UINT64 hostSysenterCs, hostSysenterEsp, hostSysenterEip;
    UINT64 hostRsp;

    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;

    // Pin to current processor
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << Result->TargetCpu));

    __try {
        // Save original CR4
        Result->Cr4Original = __readcr4();

        // Read IA32_VMX_BASIC MSR
        Result->Ia32VmxBasic = __readmsr(IA32_VMX_BASIC);
        Result->VmcsRevisionId = (UINT64)((UINT32)(Result->Ia32VmxBasic & 0x7FFFFFFFULL));

        // Allocate VMXON region (2 pages for safe 4KB alignment)
        vmxonAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMXON);
        if (!vmxonAlloc) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMXON_ALLOC;
            goto cleanup;
        }
        vmxonRegion = (PVOID)(((ULONG_PTR)vmxonAlloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmxonRegion, PAGE_SIZE);
        *(volatile UINT32*)vmxonRegion = (UINT32)Result->VmcsRevisionId;

        vmxonPa = MmGetPhysicalAddress(vmxonRegion);
        Result->VmxonRegionPa = vmxonPa.QuadPart;
        if (Result->VmxonRegionPa == 0 || (Result->VmxonRegionPa & 0xFFFULL) != 0) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_PA_INVALID;
            goto cleanup;
        }

        // Allocate VMCS region (2 pages for safe 4KB alignment)
        vmcsAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMCS);
        if (!vmcsAlloc) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMCS_ALLOC;
            goto cleanup;
        }
        vmcsRegion = (PVOID)(((ULONG_PTR)vmcsAlloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmcsRegion, PAGE_SIZE);
        *(volatile UINT32*)vmcsRegion = (UINT32)Result->VmcsRevisionId;

        vmcsPa = MmGetPhysicalAddress(vmcsRegion);
        vmcsRegionPa = vmcsPa.QuadPart;
        Result->VmcsRegionPa = vmcsRegionPa;
        if (vmcsRegionPa == 0 || (vmcsRegionPa & 0xFFFULL) != 0) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_PA_INVALID;
            goto cleanup;
        }

        // Gather host state values
        cr0Fixed0 = ReadCr0Fixed0();
        cr4Fixed0 = ReadCr4Fixed0();
        hostCr0 = __readcr0() | cr0Fixed0;
        hostCr3 = __readcr3();
        hostCr4 = (__readcr4() | CR4_VMXE | cr4Fixed0);
        hostEfer = __readmsr(IA32_EFER);

        {
            APPEX_DTR gdtr, idtr;
            csSel = AppexAsmReadCs();
            ssSel = AppexAsmReadSs();
            dsSel = AppexAsmReadDs();
            esSel = AppexAsmReadEs();
            fsSel = AppexAsmReadFs();
            gsSel = AppexAsmReadGs();
            AppexAsmReadTr(&trSel);
            AppexAsmReadGdtr(&gdtr);
            AppexAsmReadIdtr(&idtr);
            gdtrBase = gdtr.Base;
            gdtrLimit = gdtr.Limit;
            idtrBase = idtr.Base;
            idtrLimit = idtr.Limit;
        }
        trBase = ReadTrBase(gdtrBase, gdtrLimit, trSel);

        hostFsBase = __readmsr(MSR_FS_BASE);
        hostGsBase = __readmsr(MSR_GS_BASE);
        hostSysenterCs = __readmsr(IA32_SYSENTER_CS);
        hostSysenterEsp = __readmsr(IA32_SYSENTER_ESP);
        hostSysenterEip = __readmsr(IA32_SYSENTER_EIP);
        hostRsp = (UINT64)&hostRsp;

        // Enable CR4.VMXE
        Result->Cr4WithVmxe = hostCr4;
        __writecr4(hostCr4);

        // ==== VMXON ====
        Result->VmxonExecuted = 1;
        {
            UINT64 pa = Result->VmxonRegionPa;
            unsigned char st = __vmx_on(&pa);
            if (st == 0) {
                Result->VmxonSucceeded = 1;
                vmxonStarted = TRUE;
            } else {
                Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMXON;
                goto cleanup;
            }
        }

        // ==== VMCLEAR (initial) ====
        Result->VmclearExecuted = 1;
        {
            UINT64 pa = vmcsRegionPa;
            unsigned char st = __vmx_vmclear(&pa);
            if (st == 0) {
                Result->VmclearSucceeded = 1;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                if (Result->VmInstructionError == 0) Result->VmInstructionError = (UINT32)-1;
                Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMCLEAR;
                goto cleanup;
            }
        }

        // ==== VMPTRLD ====
        Result->VmptrldExecuted = 1;
        {
            UINT64 pa = vmcsRegionPa;
            unsigned char st = __vmx_vmptrld(&pa);
            if (st == 0) {
                Result->VmptrldSucceeded = 1;
                vmcsLoaded = TRUE;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                if (Result->VmInstructionError == 0) Result->VmInstructionError = (UINT32)-1;
                Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMPTRLD;
                goto cleanup;
            }
        }

        // ==== CONTROL FIELDS ====
        {
            VMCS_FIELD_ENTRY ctrls[FULL_CTRL_COUNT];
            UINT32 i;

            ctrls[0].Encoding = VMCS_PIN_BASED_CTLS;      ctrls[0].Value = 0x00000001ULL | 0x00000008ULL;
            ctrls[1].Encoding = VMCS_CPU_BASED_CTLS;      ctrls[1].Value = (1ULL << 6) | 0x00000080ULL;
            ctrls[2].Encoding = VMCS_CPU_BASED_CTLS2;     ctrls[2].Value = 0;
            ctrls[3].Encoding = VMCS_EXIT_CTLS;           ctrls[3].Value = (1ULL << 9);
            ctrls[4].Encoding = VMCS_ENTRY_CTLS;          ctrls[4].Value = (1ULL << 9);
            ctrls[5].Encoding = VMCS_EXCEPTION_BITMAP;    ctrls[5].Value = 0;
            ctrls[6].Encoding = VMCS_GUEST_VMCS_LINK_PTR; ctrls[6].Value = 0xFFFFFFFFFFFFFFFFULL;

            for (i = 0; i < FULL_CTRL_COUNT; i++, Result->VmwriteCount++) {
                UINT64 writeVal = ctrls[i].Value;
                unsigned char st = __vmx_vmwrite(ctrls[i].Encoding, writeVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st == 0) {
                    Result->VmwriteSucceededCount++;
                }
            }

            for (i = 0; i < FULL_CTRL_COUNT; i++, Result->VmreadCount++) {
                UINT64 readVal = 0;
                unsigned char st = __vmx_vmread(ctrls[i].Encoding, &readVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st == 0) {
                    Result->VmreadSucceededCount++;
                    if (readVal != ctrls[i].Value) {
                        Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VALUE_MISMATCH;
                    }
                }
            }

            if (i == FULL_CTRL_COUNT && Result->VmwriteSucceededCount >= FULL_CTRL_COUNT) {
                Result->FullControlsWritten = 1;
            }
            if (i == FULL_CTRL_COUNT && Result->VmreadSucceededCount >= FULL_CTRL_COUNT) {
                Result->FullControlsValidated = 1;
            }
        }

        // ==== HOST STATE FIELDS ====
        {
            VMCS_FIELD_ENTRY hostFields[FULL_HOST_COUNT];
            UINT32 i;

            hostFields[0].Encoding = VMCS_HOST_CR0;           hostFields[0].Value = hostCr0;
            hostFields[1].Encoding = VMCS_HOST_CR3;           hostFields[1].Value = hostCr3;
            hostFields[2].Encoding = VMCS_HOST_CR4;           hostFields[2].Value = hostCr4;
            hostFields[3].Encoding = VMCS_HOST_CS_SELECTOR;   hostFields[3].Value = csSel;
            hostFields[4].Encoding = VMCS_HOST_SS_SELECTOR;   hostFields[4].Value = ssSel;
            hostFields[5].Encoding = VMCS_HOST_DS_SELECTOR;   hostFields[5].Value = dsSel;
            hostFields[6].Encoding = VMCS_HOST_ES_SELECTOR;   hostFields[6].Value = esSel;
            hostFields[7].Encoding = VMCS_HOST_FS_SELECTOR;   hostFields[7].Value = fsSel;
            hostFields[8].Encoding = VMCS_HOST_GS_SELECTOR;   hostFields[8].Value = gsSel;
            hostFields[9].Encoding = VMCS_HOST_TR_SELECTOR;   hostFields[9].Value = trSel;
            hostFields[10].Encoding = VMCS_HOST_FS_BASE;      hostFields[10].Value = hostFsBase;
            hostFields[11].Encoding = VMCS_HOST_GS_BASE;      hostFields[11].Value = hostGsBase;
            hostFields[12].Encoding = VMCS_HOST_TR_BASE;      hostFields[12].Value = trBase;
            hostFields[13].Encoding = VMCS_HOST_GDTR_BASE;    hostFields[13].Value = gdtrBase;
            hostFields[14].Encoding = VMCS_HOST_IDTR_BASE;    hostFields[14].Value = idtrBase;
            hostFields[15].Encoding = VMCS_HOST_SYSENTER_CS;  hostFields[15].Value = hostSysenterCs;
            hostFields[16].Encoding = VMCS_HOST_SYSENTER_ESP; hostFields[16].Value = hostSysenterEsp;
            hostFields[17].Encoding = VMCS_HOST_SYSENTER_EIP; hostFields[17].Value = hostSysenterEip;
            hostFields[18].Encoding = VMCS_HOST_IA32_EFER;    hostFields[18].Value = hostEfer;
            hostFields[19].Encoding = VMCS_HOST_RSP;          hostFields[19].Value = hostRsp;
            hostFields[20].Encoding = VMCS_HOST_RIP;          hostFields[20].Value = (UINT64)AppexFullVmcsSetupSmokeNoLaunch;

            for (i = 0; i < FULL_HOST_COUNT; i++, Result->VmwriteCount++) {
                unsigned char st = __vmx_vmwrite(hostFields[i].Encoding, hostFields[i].Value);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st == 0) {
                    Result->VmwriteSucceededCount++;
                }
            }

            for (i = 0; i < FULL_HOST_COUNT; i++, Result->VmreadCount++) {
                UINT64 readVal = 0;
                unsigned char st = __vmx_vmread(hostFields[i].Encoding, &readVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st == 0) {
                    Result->VmreadSucceededCount++;
                    if (readVal != hostFields[i].Value) {
                        Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VALUE_MISMATCH;
                    }
                }
            }

            if (Result->VmwriteSucceededCount >= FULL_CTRL_COUNT + FULL_HOST_COUNT) {
                Result->FullHostStateWritten = 1;
            }
            if (Result->VmreadSucceededCount >= FULL_CTRL_COUNT + FULL_HOST_COUNT) {
                Result->FullHostStateValidated = 1;
            }
        }

        // ==== GUEST STATE FIELDS ====
        {
            VMCS_FIELD_ENTRY guestFields[FULL_GUEST_COUNT];
            UINT32 i;

            guestFields[0].Encoding = VMCS_GUEST_CR0;              guestFields[0].Value = hostCr0;
            guestFields[1].Encoding = VMCS_GUEST_CR3;              guestFields[1].Value = hostCr3;
            guestFields[2].Encoding = VMCS_GUEST_CR4;              guestFields[2].Value = hostCr4 & ~CR4_VMXE;
            guestFields[3].Encoding = VMCS_GUEST_CS_SELECTOR;      guestFields[3].Value = csSel;
            guestFields[4].Encoding = VMCS_GUEST_SS_SELECTOR;      guestFields[4].Value = ssSel;
            guestFields[5].Encoding = VMCS_GUEST_DS_SELECTOR;      guestFields[5].Value = dsSel;
            guestFields[6].Encoding = VMCS_GUEST_ES_SELECTOR;      guestFields[6].Value = esSel;
            guestFields[7].Encoding = VMCS_GUEST_FS_SELECTOR;      guestFields[7].Value = fsSel;
            guestFields[8].Encoding = VMCS_GUEST_GS_SELECTOR;      guestFields[8].Value = gsSel;
            guestFields[9].Encoding = VMCS_GUEST_TR_SELECTOR;      guestFields[9].Value = trSel;
            guestFields[10].Encoding = VMCS_GUEST_CS_BASE;         guestFields[10].Value = 0;
            guestFields[11].Encoding = VMCS_GUEST_SS_BASE;         guestFields[11].Value = 0;
            guestFields[12].Encoding = VMCS_GUEST_DS_BASE;         guestFields[12].Value = 0;
            guestFields[13].Encoding = VMCS_GUEST_ES_BASE;         guestFields[13].Value = 0;
            guestFields[14].Encoding = VMCS_GUEST_FS_BASE;         guestFields[14].Value = hostFsBase;
            guestFields[15].Encoding = VMCS_GUEST_GS_BASE;         guestFields[15].Value = hostGsBase;
            guestFields[16].Encoding = VMCS_GUEST_TR_BASE;         guestFields[16].Value = trBase;
            guestFields[17].Encoding = VMCS_GUEST_CS_LIMIT;        guestFields[17].Value = 0xFFFFFFFF;
            guestFields[18].Encoding = VMCS_GUEST_SS_LIMIT;        guestFields[18].Value = 0xFFFFFFFF;
            guestFields[19].Encoding = VMCS_GUEST_DS_LIMIT;        guestFields[19].Value = 0xFFFFFFFF;
            guestFields[20].Encoding = VMCS_GUEST_ES_LIMIT;        guestFields[20].Value = 0xFFFFFFFF;
            guestFields[21].Encoding = VMCS_GUEST_FS_LIMIT;        guestFields[21].Value = 0xFFFFFFFF;
            guestFields[22].Encoding = VMCS_GUEST_GS_LIMIT;        guestFields[22].Value = 0xFFFFFFFF;
            guestFields[23].Encoding = VMCS_GUEST_TR_LIMIT;        guestFields[23].Value = 0x0000206B;
            guestFields[24].Encoding = VMCS_GUEST_CS_ACCESS_RIGHTS; guestFields[24].Value = 0xA09B;
            guestFields[25].Encoding = VMCS_GUEST_SS_ACCESS_RIGHTS; guestFields[25].Value = 0xC093;
            guestFields[26].Encoding = VMCS_GUEST_DS_ACCESS_RIGHTS; guestFields[26].Value = 0xC093;
            guestFields[27].Encoding = VMCS_GUEST_ES_ACCESS_RIGHTS; guestFields[27].Value = 0xC093;
            guestFields[28].Encoding = VMCS_GUEST_FS_ACCESS_RIGHTS; guestFields[28].Value = 0xC093;
            guestFields[29].Encoding = VMCS_GUEST_GS_ACCESS_RIGHTS; guestFields[29].Value = 0xC093;
            guestFields[30].Encoding = VMCS_GUEST_TR_ACCESS_RIGHTS; guestFields[30].Value = 0x008B;
            guestFields[31].Encoding = VMCS_GUEST_GDTR_BASE;       guestFields[31].Value = gdtrBase;
            guestFields[32].Encoding = VMCS_GUEST_GDTR_LIMIT;      guestFields[32].Value = gdtrLimit;
            guestFields[33].Encoding = VMCS_GUEST_IDTR_BASE;       guestFields[33].Value = idtrBase;
            guestFields[34].Encoding = VMCS_GUEST_IDTR_LIMIT;      guestFields[34].Value = idtrLimit;
            guestFields[35].Encoding = VMCS_GUEST_RSP;             guestFields[35].Value = hostRsp;
            guestFields[36].Encoding = VMCS_GUEST_RIP;             guestFields[36].Value = hostRsp;
            guestFields[37].Encoding = VMCS_GUEST_RFLAGS;          guestFields[37].Value = 0x2;
            guestFields[38].Encoding = VMCS_GUEST_DR7;             guestFields[38].Value = GUEST_DR7_SAFE_VALUE;
            guestFields[39].Encoding = VMCS_GUEST_IA32_DEBUGCTL;   guestFields[39].Value = GUEST_DEBUGCTL_SAFE_VALUE;
            guestFields[40].Encoding = VMCS_GUEST_IA32_PAT;        guestFields[40].Value = __readmsr(IA32_PAT);
            guestFields[41].Encoding = VMCS_GUEST_IA32_EFER;       guestFields[41].Value = hostEfer;

            // Write guest state fields
            for (i = 0; i < FULL_GUEST_COUNT; i++, Result->VmwriteCount++) {
                unsigned char st = __vmx_vmwrite(guestFields[i].Encoding, guestFields[i].Value);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st == 0) {
                    Result->VmwriteSucceededCount++;
                }
            }

            // Read back and validate guest state fields
            for (i = 0; i < FULL_GUEST_COUNT; i++, Result->VmreadCount++) {
                UINT64 readVal = 0;
                unsigned char st = __vmx_vmread(guestFields[i].Encoding, &readVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st == 0) {
                    Result->VmreadSucceededCount++;
                    if (readVal != guestFields[i].Value) {
                        Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VALUE_MISMATCH;
                    }
                }
            }

            if (Result->VmwriteSucceededCount >= FULL_CTRL_COUNT + FULL_HOST_COUNT + FULL_GUEST_COUNT) {
                Result->FullGuestStateWritten = 1;
                // Also reflect the individual written flags
                Result->FullControlsWritten = 1;
                Result->FullHostStateWritten = 1;
            }
            if (Result->VmreadSucceededCount >= FULL_CTRL_COUNT + FULL_HOST_COUNT + FULL_GUEST_COUNT) {
                Result->FullControlsValidated = 1;
                Result->FullHostStateValidated = 1;
                Result->FullGuestStateValidated = 1;
            }
        }

        // Also write activity and interruptibility separately
        {
            unsigned char st;
            st = __vmx_vmwrite(VMCS_GUEST_INTERRUPTIBILITY, 0);
            if (st == 0) Result->VmwriteSucceededCount++;
            Result->VmwriteCount++;
            st = __vmx_vmwrite(VMCS_GUEST_ACTIVITY, 0);
            if (st == 0) Result->VmwriteSucceededCount++;
            Result->VmwriteCount++;
            st = __vmx_vmwrite(VMCS_GUEST_SYSENTER_CS, (UINT64)hostSysenterCs);
            if (st == 0) Result->VmwriteSucceededCount++;
            Result->VmwriteCount++;
            st = __vmx_vmwrite(VMCS_GUEST_SYSENTER_ESP, hostSysenterEsp);
            if (st == 0) Result->VmwriteSucceededCount++;
            Result->VmwriteCount++;
            st = __vmx_vmwrite(VMCS_GUEST_SYSENTER_EIP, hostSysenterEip);
            if (st == 0) Result->VmwriteSucceededCount++;
            Result->VmwriteCount++;
            st = __vmx_vmwrite(VMCS_GUEST_PENDING_DBG, 0);
            if (st == 0) Result->VmwriteSucceededCount++;
            Result->VmwriteCount++;

            // Readback activity/interruptibility
            {
                UINT64 readVal = 0;
                st = __vmx_vmread(VMCS_GUEST_INTERRUPTIBILITY, &readVal);
                if (st == 0) { Result->VmreadSucceededCount++; if (readVal != 0) Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VALUE_MISMATCH; }
                Result->VmreadCount++;
            }
            {
                UINT64 readVal = 0;
                st = __vmx_vmread(VMCS_GUEST_ACTIVITY, &readVal);
                if (st == 0) { Result->VmreadSucceededCount++; if (readVal != 0) Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VALUE_MISMATCH; }
                Result->VmreadCount++;
            }
        }

        // ==== FINAL VMCLEAR ====
        Result->FinalVmclearExecuted = 1;
        {
            UINT64 pa = vmcsRegionPa;
            unsigned char st = __vmx_vmclear(&pa);
            if (st == 0) {
                Result->FinalVmclearSucceeded = 1;
                vmcsLoaded = FALSE;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                if (Result->VmInstructionError == 0) Result->VmInstructionError = (UINT32)-1;
                Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_FINAL_VMCLEAR;
            }
        }

        // ==== VMXOFF ====
        if (vmxonStarted) {
            __try {
                __vmx_off();
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 1;
                vmxonStarted = FALSE;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 0;
                Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMXOFF;
            }
        }

        // Restore CR4
        __writecr4(Result->Cr4Original);
        Result->Cr4Restored = __readcr4();
        if (Result->Cr4Restored != Result->Cr4Original) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_CR4_NOT_RESTORED;
        }

cleanup:
        if (vmcsAlloc) {
            ExFreePoolWithTag(vmcsAlloc, POOL_TAG_VMCS);
            vmcsAlloc = NULL;
        }
        if (vmxonAlloc) {
            ExFreePoolWithTag(vmxonAlloc, POOL_TAG_VMXON);
            vmxonAlloc = NULL;
        }

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (Result) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_EXCEPTION;
            Result->Cr4Restored = __readcr4();
        }
        if (vmxonStarted) {
            __try { __vmx_off(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            vmxonStarted = FALSE;
        }
        __try { __writecr4(Result ? Result->Cr4Original : 0); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        if (vmcsAlloc) ExFreePoolWithTag(vmcsAlloc, POOL_TAG_VMCS);
        if (vmxonAlloc) ExFreePoolWithTag(vmxonAlloc, POOL_TAG_VMXON);
    }

    KeRevertToUserAffinityThreadEx(prevAff);

    Result->Flags =
        APPEX_FULL_VMCS_SMOKE_FLAG_NO_RUNTIME |
        APPEX_FULL_VMCS_SMOKE_FLAG_NO_LAUNCH |
        APPEX_FULL_VMCS_SMOKE_FLAG_NO_RESUME |
        APPEX_FULL_VMCS_SMOKE_FLAG_NO_INVEPT;
    if (Result->VmxonSucceeded && Result->VmxoffSucceeded &&
        Result->VmclearSucceeded && Result->VmptrldSucceeded &&
        Result->FullControlsValidated && Result->FullHostStateValidated &&
        Result->FullGuestStateValidated) {
        Result->Flags |= APPEX_FULL_VMCS_SMOKE_FLAG_FULL_SETUP_PASS;
    }

    return STATUS_SUCCESS;
}
