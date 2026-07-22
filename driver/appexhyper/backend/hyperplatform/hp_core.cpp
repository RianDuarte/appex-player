// Copyright (c) 2015-2022, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.
//
// Synced with HyperPlatform upstream vm.cpp + vmm.cpp + util.cpp.
// Adaptado para APPEX Player backend: mantém API HpCore* com lógica HP upstream.

#include <ntddk.h>
#include <intrin.h>

#include "inc/ia32_type.h"
#include "inc/vmm_structs.h"
#include "inc/common.h"
#include "inc/asm.h"

#ifndef STATUS_HV_OPERATION_FAILED
#define STATUS_HV_OPERATION_FAILED ((NTSTATUS)0xC0351002L)
#endif
#ifndef STATUS_HV_NOT_AVAILABLE
#define STATUS_HV_NOT_AVAILABLE   ((NTSTATUS)0xC0351001L)
#endif

extern "C" {
void __stdcall AsmVmmEntryPoint();
unsigned char __stdcall AsmInvept(ULONG type, const void* desc);
unsigned char __stdcall AsmInvvpid(ULONG type, const void* desc);
void __stdcall AsmInvalidateInternalCaches();
ULONG_PTR __stdcall AsmLoadAccessRightsByte(ULONG_PTR sel);
USHORT __stdcall AsmReadCS();
USHORT __stdcall AsmReadSS();
USHORT __stdcall AsmReadDS();
USHORT __stdcall AsmReadES();
USHORT __stdcall AsmReadFS();
USHORT __stdcall AsmReadGS();
USHORT __stdcall AsmReadLDTR();
USHORT __stdcall AsmReadTR();
void __stdcall AsmWriteCR2(ULONG_PTR cr2);
void __stdcall AsmReadGdtr(void* gdtr);
void __stdcall AsmReadIdtr(void* idtr);

// From hp_ept.cpp
ULONG64 HpEptGetPointer();
}

//==============================================================================
// Run-once globals (used by AsmRunVmOnce trampoline and HLT handler)
//==============================================================================

extern "C" {
    volatile ULONG64 g_RunOnceReturnRsp = 0;
    volatile ULONG64 g_RunOnceExitReason = 0;
    volatile BOOLEAN g_HpSingleShotMode = FALSE;
}

//==============================================================================
// Utility functions (from HP util.cpp)
//==============================================================================

static ULONG64 UtilPaFromVa(void* va) { return MmGetPhysicalAddress(va).QuadPart; }
static void* UtilVaFromPa(ULONG64 pa) { PHYSICAL_ADDRESS p; p.QuadPart = pa; return MmGetVirtualForPhysical(p); }
static ULONG64 UtilReadMsr64(ULONG msr) { return __readmsr(msr); }
static ULONG64 UtilReadMsr64FromEnum(Msr msr) { return __readmsr((ULONG)msr); }
static ULONG_PTR UtilReadMsr(ULONG msr) { return (ULONG_PTR)__readmsr(msr); }
static ULONG_PTR UtilReadMsrFromEnum(Msr msr) { return (ULONG_PTR)__readmsr((ULONG)msr); }
static void UtilWriteMsr64(ULONG msr, ULONG64 v) { __writemsr(msr, v); }
static void UtilWriteMsr64FromEnum(Msr msr, ULONG64 v) { __writemsr((ULONG)msr, v); }

static void* UtilAllocateContiguous(SIZE_T sz)
{
    PHYSICAL_ADDRESS high; high.QuadPart = -1;
    return MmAllocateContiguousMemorySpecifyCache(sz, {0}, high, {0}, MmCached);
}
static void UtilFreeContiguous(void* p) { MmFreeContiguousMemory(p); }

static ULONG_PTR UtilVmRead(VmcsField f)
{
    size_t v = 0;
    if (__vmx_vmread((ULONG)f, &v)) { KeBugCheckEx(UNEXPECTED_KERNEL_MODE_TRAP, 1, (ULONG_PTR)f, 0, 0); }
    return v;
}
static ULONG64 UtilVmRead64(VmcsField f) { return UtilVmRead(f); }
static void UtilVmWrite(VmcsField f, ULONG_PTR v)
{
    if (__vmx_vmwrite((ULONG)f, v)) { KeBugCheckEx(UNEXPECTED_KERNEL_MODE_TRAP, 2, (ULONG_PTR)f, v, 0); }
}
static void UtilVmWrite64(VmcsField f, ULONG64 v) { UtilVmWrite(f, v); }

static void UtilInveptGlobal()
{
    InvEptDescriptor d = {}; d.eptp = 0; d.reserved = 0;
    AsmInvept(1, &d);
}
static void UtilInvvpidAllContext()
{
    InvVpidDescriptor d = {}; d.vpid = 0; d.reserved = 0;
    AsmInvvpid(0, &d);
}
static void UtilInvvpidSingleContext(USHORT vpid)
{
    InvVpidDescriptor d = {}; d.vpid = vpid; d.reserved = 0;
    AsmInvvpid(1, &d);
}

template <typename T, typename U>
static bool UtilIsInBounds(T v, U min, U max) { return (v >= (T)min) && (v < (T)max); }

//==============================================================================
// VMCS helpers (from HP vm.cpp)
//==============================================================================



static ULONG VmpGetSegmentAccessRight(USHORT seg)
{
    if (seg == 0) return 0x10000; // unusable
    ULONG ar = (ULONG)AsmLoadAccessRightsByte(seg);
    ar >>= 8;
    ar &= ~0xF00; // clear reserved
    return ar | 0x1F0FF; // mask per Intel SDM
}

static ULONG_PTR VmpGetSegmentBase(ULONG_PTR gdtBase, USHORT sel)
{
    if (sel == 0) return 0;
    auto sd = (SegmentDescriptor*)(gdtBase + (sel & ~7));
    if (!sd->access.Bits.present) return 0;
    ULONG_PTR base = sd->base_0_15 | ((ULONG_PTR)sd->base_16_23 << 16) | ((ULONG_PTR)sd->base_24_31 << 24);
    return base;
}

//==============================================================================
// VMX enable (from HP vm.cpp)
//==============================================================================

static ULONG VmpAdjustControlValue(ULONG msr, ULONG requested)
{
    ULONG64 msrVal = UtilReadMsr64(msr);
    ULONG32 allowed0 = (ULONG32)msrVal;
    ULONG32 allowed1 = (ULONG32)(msrVal >> 32);
    return (requested & allowed1) | allowed0;
}

static void VmpApplyFixedCrBits()
{
    Cr0 cr0 = {__readcr0()};
    Cr0 cr0Fixed0 = {UtilReadMsr64FromEnum(Msr::kIa32VmxCr0Fixed0)};
    Cr0 cr0Fixed1 = {UtilReadMsr64FromEnum(Msr::kIa32VmxCr0Fixed1)};
    cr0.all &= cr0Fixed1.all;
    cr0.all |= cr0Fixed0.all;
    __writecr0(cr0.all);

    Cr4 cr4 = {__readcr4()};
    Cr4 cr4Fixed0 = {UtilReadMsr64FromEnum(Msr::kIa32VmxCr4Fixed0)};
    Cr4 cr4Fixed1 = {UtilReadMsr64FromEnum(Msr::kIa32VmxCr4Fixed1)};
    cr4.all &= cr4Fixed1.all;
    cr4.all |= cr4Fixed0.all;
    __writecr4(cr4.all);
}

static bool VmpEnterVmxMode(ProcessorData* pd)
{
    VmpApplyFixedCrBits();

    Ia32VmxBasicMsr vmxBasic = {UtilReadMsr64FromEnum(Msr::kIa32VmxBasic)};
    pd->vmxon_region->Fields.RevisionId = vmxBasic.fields.revision_identifier;

    ULONG64 vmxonPa = UtilPaFromVa(pd->vmxon_region);
    if (__vmx_on(&vmxonPa)) return false;

    UtilInveptGlobal();
    UtilInvvpidAllContext();
    return true;
}

static void Vmxoff() { __vmx_off(); }

//==============================================================================
// VMCS lifecycle (from HP vm.cpp)
//==============================================================================

static bool VmpInitializeVmcs(ProcessorData* pd)
{
    Ia32VmxBasicMsr vmxBasic = {UtilReadMsr64FromEnum(Msr::kIa32VmxBasic)};
    pd->vmcs_region->Fields.RevisionId = vmxBasic.fields.revision_identifier;

    ULONG64 vmcsPa = UtilPaFromVa(pd->vmcs_region);
    if (__vmx_vmclear(&vmcsPa)) return false;
    if (__vmx_vmptrld(&vmcsPa)) return false;
    return true;
}

static bool VmpSetupVmcs(ProcessorData* pd, ULONG_PTR guestRsp, ULONG_PTR guestRip, ULONG_PTR vmmRsp)
{
    Gdtr gdtr = {};
    AsmReadGdtr(&gdtr);
    Idtr idtr = {};
    AsmReadIdtr(&idtr);

    Ia32VmxBasicMsr vmxBasic = {UtilReadMsr64FromEnum(Msr::kIa32VmxBasic)};
    bool useTrueMsrs = vmxBasic.fields.vmx_capability_hint != 0;

    // VM-entry controls
    VmxVmEntryControls entryCtl = {};
    entryCtl.Fields.ia_32e_mode_guest = 1;
    ULONG entryCtlAdj = VmpAdjustControlValue(
        useTrueMsrs ? (ULONG)Msr::kIa32VmxTrueEntryCtls : (ULONG)Msr::kIa32VmxEntryCtls,
        entryCtl.All);

    // VM-exit controls
    VmxVmExitControls exitCtl = {};
    exitCtl.Fields.host_address_space_size = 1;
    ULONG exitCtlAdj = VmpAdjustControlValue(
        useTrueMsrs ? (ULONG)Msr::kIa32VmxTrueExitCtls : (ULONG)Msr::kIa32VmxExitCtls,
        exitCtl.All);

    // Pin-based controls
    VmxPinBasedControls pinCtl = {};
    ULONG pinCtlAdj = VmpAdjustControlValue(
        useTrueMsrs ? (ULONG)Msr::kIa32VmxTruePinbasedCtls : (ULONG)Msr::kIa32VmxPinbasedCtls,
        pinCtl.All);

    // Primary proc-based controls
    VmxProcessorBasedControls procCtl = {};
    procCtl.Fields.hlt_exiting = 1;
    procCtl.Fields.use_msr_bitmaps = 1;
    procCtl.Fields.activate_secondary_controls = 1;
    procCtl.Fields.use_io_bitmaps = 1;
    ULONG procCtlAdj = VmpAdjustControlValue(
        useTrueMsrs ? (ULONG)Msr::kIa32VmxTrueProcbasedCtls : (ULONG)Msr::kIa32VmxProcbasedCtls,
        procCtl.All);

    // Secondary proc-based controls
    VmxSecondaryProcessorBasedControls secCtl = {};
    secCtl.Fields.enable_ept = 1;
    ULONG secCtlAdj = VmpAdjustControlValue((ULONG)Msr::kIa32VmxProcbasedCtls2, secCtl.All);

    // Exception bitmap: trap #PF, #GP, #BP for debugging
    ULONG exceptionBitmap = (1 << 14) | (1 << 13) | (1 << 3);

    // CR0/CR4 guest/host masks and shadows (all pass-through for now)
    Cr0 cr0Mask = {}; cr0Mask.all = 0;
    Cr0 cr0Shadow = {__readcr0()};
    Cr4 cr4Mask = {}; cr4Mask.all = 0;
    Cr4 cr4Shadow = {__readcr4()};

    // Write all VMCS fields (matching HP upstream order and values)
    ULONG_PTR error = 0;

    // 16-bit control
    error |= __vmx_vmwrite((ULONG)VmcsField::kVirtualProcessorId, KeGetCurrentProcessorNumberEx(nullptr) + 1);

    // 16-bit guest state
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestEsSelector, AsmReadES());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCsSelector, AsmReadCS());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSsSelector, AsmReadSS());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestDsSelector, AsmReadDS());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestFsSelector, AsmReadFS());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestGsSelector, AsmReadGS());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestLdtrSelector, AsmReadLDTR());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestTrSelector, AsmReadTR());

    // 16-bit host state
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostEsSelector, AsmReadES() & 0xF8);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostCsSelector, AsmReadCS() & 0xF8);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostSsSelector, AsmReadSS() & 0xF8);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostDsSelector, AsmReadDS() & 0xF8);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostFsSelector, AsmReadFS() & 0xF8);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostGsSelector, AsmReadGS() & 0xF8);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostTrSelector, AsmReadTR() & 0xF8);

    // 64-bit control fields
    if (pd->shared_data && pd->shared_data->io_bitmap_a) {
        error |= __vmx_vmwrite(0x00002000, UtilPaFromVa(pd->shared_data->io_bitmap_a));
        error |= __vmx_vmwrite(0x00002002, UtilPaFromVa(pd->shared_data->io_bitmap_b));
    }
    if (pd->shared_data && pd->shared_data->msr_bitmap) {
        error |= __vmx_vmwrite(0x00002004, UtilPaFromVa(pd->shared_data->msr_bitmap));
    }
    ULONG64 eptp = HpEptGetPointer();
    if (eptp != 0) {
        error |= __vmx_vmwrite(0x0000201A, eptp);
    }

    // 64-bit guest state
    error |= __vmx_vmwrite(0x00002800, (ULONG64)-1); // VMCS link pointer
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestIa32DebugCtl, UtilReadMsr64((ULONG)Msr::kIa32DebugCtl));

    // 32-bit control fields
    error |= __vmx_vmwrite((ULONG)VmcsField::kPinBasedVmExecControl, pinCtlAdj);
    error |= __vmx_vmwrite((ULONG)VmcsField::kPrimaryProcessorBasedVmExecControl, procCtlAdj);
    error |= __vmx_vmwrite((ULONG)VmcsField::kExceptionBitmap, exceptionBitmap);
    error |= __vmx_vmwrite((ULONG)VmcsField::kVmExitControls, exitCtlAdj);
    error |= __vmx_vmwrite((ULONG)VmcsField::kVmEntryControls, entryCtlAdj);
    error |= __vmx_vmwrite((ULONG)VmcsField::kSecondaryProcessorBasedVmExecControl, secCtlAdj);

    // 32-bit guest state
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestEsLimit, __segmentlimit(AsmReadES()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCsLimit, __segmentlimit(AsmReadCS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSsLimit, __segmentlimit(AsmReadSS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestDsLimit, __segmentlimit(AsmReadDS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestFsLimit, __segmentlimit(AsmReadFS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestGsLimit, __segmentlimit(AsmReadGS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestLdtrLimit, __segmentlimit(AsmReadLDTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestTrLimit, __segmentlimit(AsmReadTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestGdtrLimit, gdtr.limit);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestIdtrLimit, idtr.limit);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestEsAccessRights, VmpGetSegmentAccessRight(AsmReadES()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCsAccessRights, VmpGetSegmentAccessRight(AsmReadCS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSsAccessRights, VmpGetSegmentAccessRight(AsmReadSS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestDsAccessRights, VmpGetSegmentAccessRight(AsmReadDS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestFsAccessRights, VmpGetSegmentAccessRight(AsmReadFS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestGsAccessRights, VmpGetSegmentAccessRight(AsmReadGS()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestLdtrAccessRights, VmpGetSegmentAccessRight(AsmReadLDTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestTrAccessRights, VmpGetSegmentAccessRight(AsmReadTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSysenterCs, UtilReadMsrFromEnum(Msr::kIa32SysenterCs));

    // 32-bit host state
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostSysenterCs, UtilReadMsrFromEnum(Msr::kIa32SysenterCs));

    // Natural-width control fields
    error |= __vmx_vmwrite((ULONG)VmcsField::kCr0GuestHostMask, cr0Mask.all);
    error |= __vmx_vmwrite((ULONG)VmcsField::kCr4GuestHostMask, cr4Mask.all);
    error |= __vmx_vmwrite((ULONG)VmcsField::kCr0ReadShadow, cr0Shadow.all);
    error |= __vmx_vmwrite((ULONG)VmcsField::kCr4ReadShadow, cr4Shadow.all);

    // Natural-width guest state
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCr0, __readcr0());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCr3, __readcr3());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCr4, __readcr4());
    // On x64, ES/CS/SS/DS base can be 0 as they are not used in 64-bit mode
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestEsBase, 0);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestCsBase, 0);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSsBase, 0);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestDsBase, 0);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestFsBase, UtilReadMsrFromEnum(Msr::kIa32FsBase));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestGsBase, UtilReadMsrFromEnum(Msr::kIa32GsBase));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestLdtrBase, VmpGetSegmentBase(gdtr.base, AsmReadLDTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestTrBase, VmpGetSegmentBase(gdtr.base, AsmReadTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestGdtrBase, gdtr.base);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestIdtrBase, idtr.base);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestDr7, __readdr(7));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestRsp, guestRsp);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestRip, guestRip);
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestRflags, __readeflags());
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSysenterEsp, UtilReadMsrFromEnum(Msr::kIa32SysenterEsp));
    error |= __vmx_vmwrite((ULONG)VmcsField::kGuestSysenterEip, UtilReadMsrFromEnum(Msr::kIa32SysenterEip));

    // Natural-width host state
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostCr0, __readcr0());
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostCr3, __readcr3());
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostCr4, __readcr4());
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostFsBase, UtilReadMsrFromEnum(Msr::kIa32FsBase));
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostGsBase, UtilReadMsrFromEnum(Msr::kIa32GsBase));
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostTrBase, VmpGetSegmentBase(gdtr.base, AsmReadTR()));
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostGdtrBase, gdtr.base);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostIdtrBase, idtr.base);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostSysenterEsp, UtilReadMsrFromEnum(Msr::kIa32SysenterEsp));
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostSysenterEip, UtilReadMsrFromEnum(Msr::kIa32SysenterEip));
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostRsp, vmmRsp);
    error |= __vmx_vmwrite((ULONG)VmcsField::kHostRip, (ULONG_PTR)AsmVmmEntryPoint);

    return error == 0;
}

static void VmpLaunchVm()
{
    ULONG_PTR preError = UtilVmRead(VmcsField::kVmInstructionError);
    if (preError) {
        DbgPrint("[HP] VMLAUNCH pre-error: VM_INSTRUCTION_ERROR = %Iu\n", preError);
    }

    unsigned char status = __vmx_vmlaunch();
    if (status != 0) {
        ULONG_PTR postError = UtilVmRead(VmcsField::kVmInstructionError);
        DbgPrint("[HP] VMLAUNCH failed. status=%u VM_INSTRUCTION_ERROR=%Iu\n",
            (ULONG)status, postError);
    }
}

//==============================================================================
// VMEXIT handler (from HP vmm.cpp)
//==============================================================================

static void VmmpAdjustGuestInstructionPointer(GuestContext* ctx)
{
    ULONG_PTR instrLen = UtilVmRead(VmcsField::kVmExitInstructionLength);
    UtilVmWrite(VmcsField::kGuestRip, ctx->ip + instrLen);
}

static ULONG_PTR VmmpGetKernelCr3()
{
    ULONG_PTR guestCr3 = UtilVmRead(VmcsField::kGuestCr3);
    static const long kDtbOffset = 0x28;
    if (guestCr3 & 1) {
        auto process = (PUCHAR)PsGetCurrentProcess();
        guestCr3 = *(PULONG_PTR)(process + kDtbOffset);
    }
    return guestCr3;
}

static void VmmpInjectInterruption(ULONG type, ULONG vector, bool deliverCode, ULONG32 errorCode)
{
    ULONG32 inject = (1 << 31) | (vector & 0xFF) | ((type & 7) << 8);
    if (deliverCode) inject |= (1 << 11);
    UtilVmWrite(VmcsField::kVmEntryInterruptionInformation, inject);
    if (deliverCode) {
        UtilVmWrite(VmcsField::kVmEntryExceptionErrorCode, errorCode);
    }
}

static void VmmpHandleCpuid(GuestContext* ctx)
{
    int cpuInfo[4] = {};
    int function = (int)ctx->gp_regs->rax;
    int subfunction = (int)ctx->gp_regs->rcx;
    __cpuidex(cpuInfo, function, subfunction);

    if (function == 1) {
        CpuFeaturesEcx features = {(ULONG32)cpuInfo[2]};
        features.fields.not_used = true; // indicate hypervisor presence
        cpuInfo[2] = (int)features.all;
    }

    ctx->gp_regs->rax = (ULONG64)cpuInfo[0];
    ctx->gp_regs->rbx = (ULONG64)cpuInfo[1];
    ctx->gp_regs->rcx = (ULONG64)cpuInfo[2];
    ctx->gp_regs->rdx = (ULONG64)cpuInfo[3];

    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleMsrReadAccess(GuestContext* ctx)
{
    ULONG32 msr = (ULONG32)ctx->gp_regs->rcx;

    bool toVmcs = false;
    ULONG vmcsField = 0;
    switch (msr) {
    case (ULONG)Msr::kIa32SysenterCs:  toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestSysenterCs; break;
    case (ULONG)Msr::kIa32SysenterEsp: toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestSysenterEsp; break;
    case (ULONG)Msr::kIa32SysenterEip: toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestSysenterEip; break;
    case (ULONG)Msr::kIa32DebugCtl:   toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestIa32DebugCtl; break;
    case (ULONG)Msr::kIa32GsBase:     toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestGsBase; break;
    case (ULONG)Msr::kIa32FsBase:     toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestFsBase; break;
    }

    ULONG64 value;
    if (toVmcs) {
        value = UtilVmRead((VmcsField)vmcsField);
    } else {
        value = UtilReadMsr64(msr);
    }

    ctx->gp_regs->rax = (ULONG64)(ULONG32)value;
    ctx->gp_regs->rdx = (ULONG64)(ULONG32)(value >> 32);

    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleMsrWriteAccess(GuestContext* ctx)
{
    ULONG32 msr = (ULONG32)ctx->gp_regs->rcx;
    ULONG64 value = (ctx->gp_regs->rax & 0xFFFFFFFF) | (ctx->gp_regs->rdx << 32);

    bool toVmcs = false;
    ULONG vmcsField = 0;
    switch (msr) {
    case (ULONG)Msr::kIa32SysenterCs:  toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestSysenterCs; break;
    case (ULONG)Msr::kIa32SysenterEsp: toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestSysenterEsp; break;
    case (ULONG)Msr::kIa32SysenterEip: toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestSysenterEip; break;
    case (ULONG)Msr::kIa32DebugCtl:   toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestIa32DebugCtl; break;
    case (ULONG)Msr::kIa32GsBase:      toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestGsBase; break;
    case (ULONG)Msr::kIa32FsBase:      toVmcs = true; vmcsField = (ULONG)VmcsField::kGuestFsBase; break;
    }

    if (toVmcs) {
        UtilVmWrite((VmcsField)vmcsField, value);
    } else {
        UtilWriteMsr64(msr, value);
    }

    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleHlt(GuestContext* ctx)
{
    VmmpAdjustGuestInstructionPointer(ctx);
    if (g_HpSingleShotMode)
    {
        ctx->vm_continue = false;
    }
}

static void VmmpHandleCrAccess(GuestContext* ctx)
{
    ULONG64 exitQual = UtilVmRead(VmcsField::kExitQualification);
    ULONG32 crNum = (ULONG32)(exitQual & 0xF);
    ULONG32 accessType = (ULONG32)((exitQual >> 4) & 0x3);
    ULONG32 regIndex = (ULONG32)((exitQual >> 8) & 0xF);

    ULONG64* gpReg = &ctx->gp_regs->rax;
    if (regIndex < 16) {
        gpReg = ((ULONG64*)ctx->gp_regs) + (15 - regIndex);
    }

    if (accessType == 0) {
        switch (crNum) {
        case 0: __writecr0(*gpReg); break;
        case 3: __writecr3(*gpReg); break;
        case 4: __writecr4(*gpReg); break;
        case 8: ctx->cr8 = *gpReg; break;
        }
    } else if (accessType == 1) {
        switch (crNum) {
        case 0: *gpReg = __readcr0(); break;
        case 2: *gpReg = __readcr2(); break;
        case 3: *gpReg = __readcr3(); break;
        case 4: *gpReg = __readcr4(); break;
        case 8: *gpReg = ctx->cr8; break;
        }
    }

    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleDrAccess(GuestContext* ctx)
{
    MovDrQualification exitQual = {UtilVmRead(VmcsField::kExitQualification)};
    ULONG regIndex = exitQual.fields.gp_register;

    ULONG64* gpReg = &ctx->gp_regs->rax;
    if (regIndex < 16) {
        gpReg = ((ULONG64*)ctx->gp_regs) + (15 - regIndex);
    }

    if (exitQual.fields.direction == 0) {
        // MOV from DR
        switch (exitQual.fields.debugl_register) {
        case 0: *gpReg = __readdr(0); break;
        case 1: *gpReg = __readdr(1); break;
        case 2: *gpReg = __readdr(2); break;
        case 3: *gpReg = __readdr(3); break;
        case 6: *gpReg = __readdr(6); break;
        case 7: *gpReg = UtilVmRead(VmcsField::kGuestDr7); break;
        }
    } else {
        // MOV to DR
        switch (exitQual.fields.debugl_register) {
        case 0: __writedr(0, *gpReg); break;
        case 1: __writedr(1, *gpReg); break;
        case 2: __writedr(2, *gpReg); break;
        case 3: __writedr(3, *gpReg); break;
        case 6: __writedr(6, *gpReg); break;
        case 7: UtilVmWrite(VmcsField::kGuestDr7, *gpReg); break;
        }
    }

    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleIoInstruction(GuestContext* ctx)
{
    ULONG64 exitQual = UtilVmRead(VmcsField::kExitQualification);
    ULONG32 port = (ULONG32)(exitQual >> 16) & 0xFFFF;
    ULONG32 direction = (ULONG32)(exitQual >> 0) & 1;
    ULONG32 size = (ULONG32)(exitQual >> 4) & 7;
    ULONG32 isString = (ULONG32)(exitQual >> 7) & 1;

    ULONG64 data = ctx->gp_regs->rax;
    if (!isString && direction == 1) {
        switch (size) {
        case 1: data = __inbyte((USHORT)port); break;
        case 2: data = __inword((USHORT)port); break;
        default: data = __indword((USHORT)port); break;
        }
        ctx->gp_regs->rax = data;
    } else if (!isString && direction == 0) {
        switch (size) {
        case 1: __outbyte((USHORT)port, (UCHAR)data); break;
        case 2: __outword((USHORT)port, (USHORT)data); break;
        default: __outdword((USHORT)port, (ULONG)data); break;
        }
    }

    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleException(GuestContext* ctx)
{
    ULONG32 intrInfo = (ULONG32)UtilVmRead(VmcsField::kVmExitInterruptionInformation);
    ULONG32 vector = intrInfo & 0xFF;
    ULONG32 type = (intrInfo >> 8) & 7;

    if (type == 3) {
        // Hardware exception
        if (vector == 14) {
            ULONG32 errorCode = (ULONG32)UtilVmRead(VmcsField::kVmExitInterruptionErrorCode);
            ULONG64 faultAddr = UtilVmRead(VmcsField::kExitQualification);
            VmmpInjectInterruption(3, vector, true, errorCode);
            AsmWriteCR2(faultAddr);
        } else if (vector == 13) {
            ULONG32 errorCode = (ULONG32)UtilVmRead(VmcsField::kVmExitInterruptionErrorCode);
            VmmpInjectInterruption(3, vector, true, errorCode);
        } else {
            DbgPrint("[HP] Unhandled hardware exception vector=%lu\n", vector);
            ctx->vm_continue = false;
        }
    } else if (type == 6) {
        // Software exception (#BP from INT3)
        if (vector == 3) {
            VmmpInjectInterruption(6, vector, false, 0);
            ULONG_PTR instrLen = UtilVmRead(VmcsField::kVmExitInstructionLength);
            UtilVmWrite(VmcsField::kVmEntryInstructionLen, instrLen);
        } else {
            DbgPrint("[HP] Unhandled software exception vector=%lu\n", vector);
            ctx->vm_continue = false;
        }
    }
}

static void VmmpHandleEptViolation(GuestContext* ctx)
{
    DbgPrint("[HP] EPT violation at GPA=0x%llx\n",
        UtilVmRead64(VmcsField::kGuestPhysicalAddress));
    // For Android boot, EPT identity mapping should already cover all memory.
    // If we get here, the guest accessed unmapped memory - halt for now.
    ctx->vm_continue = false;
}

static void VmmpHandleRdtsc(GuestContext* ctx)
{
    ULONG64 tsc = __rdtsc();
    ctx->gp_regs->rax = tsc & 0xFFFFFFFF;
    ctx->gp_regs->rdx = tsc >> 32;
    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleXsetbv(GuestContext* ctx)
{
    ULONG64 xcr0 = (ctx->gp_regs->rax & 0xFFFFFFFF) | (ctx->gp_regs->rdx << 32);
    _xsetbv((ULONG32)ctx->gp_regs->rcx, xcr0);
    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleInvd(GuestContext* ctx)
{
    AsmInvalidateInternalCaches();
    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleInvlpg(GuestContext* ctx)
{
    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleTripleFault(GuestContext* ctx)
{
    DbgPrint("[HP] TRIPLE FAULT - guest crashed at RIP=0x%llx\n", ctx->ip);
    ctx->vm_continue = false;
}

static void VmmpHandleVmCall(GuestContext* ctx)
{
    DbgPrint("[HP] VMCALL from guest at RIP=0x%llx, RAX=0x%llx\n", ctx->ip, ctx->gp_regs->rax);
    VmmpAdjustGuestInstructionPointer(ctx);
}

static void VmmpHandleUnhandled(GuestContext* ctx, ULONG32 reason)
{
    DbgPrint("[HP] Unhandled VMEXIT reason=%lu at RIP=0x%llx\n", reason, ctx->ip);
    ctx->vm_continue = false;
}

static void VmmpHandleVmExit(GuestContext* ctx)
{
    ULONG32 exitReason = (ULONG32)UtilVmRead(VmcsField::kVmExitReason);

    switch ((VmxExitReason)exitReason) {
    case VmxExitReason::kExceptionOrNmi:  VmmpHandleException(ctx); break;
    case VmxExitReason::kTripleFault:     VmmpHandleTripleFault(ctx); break;
    case VmxExitReason::kCpuid:           VmmpHandleCpuid(ctx); break;
    case VmxExitReason::kInvd:            VmmpHandleInvd(ctx); break;
    case VmxExitReason::kInvlpg:          VmmpHandleInvlpg(ctx); break;
    case VmxExitReason::kRdtsc:           VmmpHandleRdtsc(ctx); break;
    case VmxExitReason::kCrAccess:        VmmpHandleCrAccess(ctx); break;
    case VmxExitReason::kDrAccess:        VmmpHandleDrAccess(ctx); break;
    case VmxExitReason::kIoInstruction:   VmmpHandleIoInstruction(ctx); break;
    case VmxExitReason::kMsrRead:         VmmpHandleMsrReadAccess(ctx); break;
    case VmxExitReason::kMsrWrite:        VmmpHandleMsrWriteAccess(ctx); break;
    case VmxExitReason::kEptViolation:    VmmpHandleEptViolation(ctx); break;
    case VmxExitReason::kXsetbv:          VmmpHandleXsetbv(ctx); break;
    case VmxExitReason::kVmcallThreeA:          VmmpHandleVmCall(ctx); break;
    default:                              VmmpHandleUnhandled(ctx, exitReason); break;
    }
}

static const char* VmmpGetExitReasonName(ULONG32 reason)
{
    switch ((VmxExitReason)reason) {
    case VmxExitReason::kExceptionOrNmi: return "EXCEPTION_NMI";
    case VmxExitReason::kExternalInterrupt: return "EXTERNAL_INT";
    case VmxExitReason::kTripleFault: return "TRIPLE_FAULT";
    case VmxExitReason::kCpuid: return "CPUID";
    case VmxExitReason::kHlt: return "HLT";
    case VmxExitReason::kInvd: return "INVD";
    case VmxExitReason::kInvlpg: return "INVLPG";
    case VmxExitReason::kRdtsc: return "RDTSC";
    case VmxExitReason::kVmcallThreeA: return "VMCALL";
    case VmxExitReason::kCrAccess: return "CR_ACCESS";
    case VmxExitReason::kDrAccess: return "DR_ACCESS";
    case VmxExitReason::kIoInstruction: return "IO_INSTRUCTION";
    case VmxExitReason::kMsrRead: return "MSR_READ";
    case VmxExitReason::kMsrWrite: return "MSR_WRITE";
    case VmxExitReason::kEptViolation: return "EPT_VIOLATION";
    case VmxExitReason::kEptMisconfig: return "EPT_MISCONFIG";
    case VmxExitReason::kXsetbv: return "XSETBV";
    case VmxExitReason::kMonitorInstruction: return "MONITOR";
    case VmxExitReason::kMwaitInstruction: return "MWAIT";
    case VmxExitReason::kPauseInstruction: return "PAUSE";
    case VmxExitReason::kRdtscp: return "RDTSCP";
    case VmxExitReason::kInvalidGuestState: return "INVALID_GUEST_STATE";
    default: return "UNKNOWN";
    }
}

extern "C" bool VmmVmExitHandler(void* stack)
{
    static ULONG64 s_VmExitCount = 0;
    s_VmExitCount++;

    auto initialStack = (VmmInitialStack*)stack;

    GuestContext ctx = {};
    ctx.stack = initialStack;
    ctx.gp_regs = &initialStack->gp_regs;

    ULONG32 exitReason = (ULONG32)UtilVmRead(VmcsField::kVmExitReason);

    ctx.rflags = UtilVmRead(VmcsField::kGuestRflags);
    ctx.ip = UtilVmRead(VmcsField::kGuestRip);
    ctx.cr8 = __readcr8();
    ctx.irql = KeGetCurrentIrql();
    ctx.vm_continue = true;

    ULONG_PTR exitQual = UtilVmRead(VmcsField::kExitQualification);
    ULONG_PTR instrLen = UtilVmRead(VmcsField::kVmExitInstructionLength);
    ULONG_PTR guestRsp = UtilVmRead(VmcsField::kGuestRsp);
    ULONG_PTR guestCr0 = UtilVmRead(VmcsField::kGuestCr0);
    ULONG_PTR guestCr3 = UtilVmRead(VmcsField::kGuestCr3);
    ULONG_PTR guestCr4 = UtilVmRead(VmcsField::kGuestCr4);
    ULONG64 guestPhysAddr = UtilVmRead64(VmcsField::kGuestPhysicalAddress);
    ULONG_PTR guestLinearAddr = UtilVmRead(VmcsField::kGuestLinearAddress);

    DbgPrint("[HP] VMEXIT #%llu: %s(%lu) Qual=0x%llx RIP=0x%llx RSP=0x%llx "
             "CR0=0x%llx CR3=0x%llx CR4=0x%llx RFLAGS=0x%llx InstrLen=%Iu "
             "GPA=0x%llx GLA=0x%llx\n",
        s_VmExitCount,
        VmmpGetExitReasonName(exitReason), exitReason,
        exitQual, ctx.ip, guestRsp,
        guestCr0, guestCr3, guestCr4, ctx.rflags, instrLen,
        guestPhysAddr, guestLinearAddr);

    if (ctx.irql < DISPATCH_LEVEL) KeRaiseIrqlToDpcLevel();

    VmmpHandleVmExit(&ctx);

    if (ctx.irql < DISPATCH_LEVEL) KeLowerIrql(ctx.irql);

    if (!ctx.vm_continue) {
        DbgPrint("[HP] VMEXIT #%llu: vm_continue=false -> VMM will stop\n", s_VmExitCount);
    }

    __writecr8(ctx.cr8);
    return ctx.vm_continue;
}

extern "C" void VmmVmxFailureHandler(void* allRegs)
{
    DbgPrint("[HP] Critical VMX failure!\n");
    KeBugCheckEx(UNEXPECTED_KERNEL_MODE_TRAP, 3, 0, 0, 0);
}

extern "C" void UtilDumpGpRegisters(void* allRegs, void* stackPointer)
{
    auto regs = (VmmInitialStack::GpRegisters*)allRegs;
    DbgPrint("[HP] RAX=0x%llx RBX=0x%llx RCX=0x%llx RDX=0x%llx\n",
        regs->rax, regs->rbx, regs->rcx, regs->rdx);
    DbgPrint("[HP] RSI=0x%llx RDI=0x%llx RBP=0x%llx RSP=0x%llx\n",
        regs->rsi, regs->rdi, regs->rbp, regs->rsp_dummy);
    DbgPrint("[HP] R8=0x%llx R9=0x%llx R10=0x%llx R11=0x%llx\n",
        regs->r8, regs->r9, regs->r10, regs->r11);
    DbgPrint("[HP] R12=0x%llx R13=0x%llx R14=0x%llx R15=0x%llx\n",
        regs->r12, regs->r13, regs->r14, regs->r15);
}

//==============================================================================
// MSR/IO bitmap builders (from HP vm.cpp)
//==============================================================================

static void* VmpBuildMsrBitmap()
{
    auto bitmap = (UCHAR*)ExAllocatePoolZero(NonPagedPool, 0x1000, 'PpyH');
    if (!bitmap) return nullptr;
    RtlFillMemory(bitmap, 0x1000, 0xFF);

    RTL_BITMAP bitmapLow = {};
    RtlInitializeBitMap(&bitmapLow, (PULONG)bitmap, 1024 * 8);
    RtlClearBits(&bitmapLow, 0xE7, 2); // IA32_MPERF, IA32_APERF

    // Clear #GP-causing MSRs from 0 to 0xFFF
    for (auto msr = 0ul; msr < 0x1000; ++msr) {
        __try {
            __readmsr(msr);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            RtlClearBits(&bitmapLow, msr, 1);
        }
    }

    RTL_BITMAP bitmapHigh = {};
    ULONG highOffset = 2048;
    RtlInitializeBitMap(&bitmapHigh, (PULONG)(bitmap + highOffset), 1024 * 8);
    RtlClearBits(&bitmapHigh, 0x101, 2); // IA32_GS_BASE, IA32_KERNEL_GS_BASE

    return bitmap;
}

static UCHAR* VmpBuildIoBitmaps()
{
    auto ioBitmaps = (UCHAR*)ExAllocatePoolZero(NonPagedPool, 0x2000, 'PpyH');
    if (!ioBitmaps) return nullptr;
    RtlZeroMemory(ioBitmaps, 0x2000);
    return ioBitmaps;
}

//==============================================================================
// ProcessorData state
//==============================================================================

static ProcessorData* g_ProcessorData = nullptr;

extern "C" NTSTATUS HpCoreInitialize()
{
    if (g_ProcessorData) return STATUS_SUCCESS;

    int cpuInfo[4] = {};
    __cpuid(cpuInfo, 1);
    if (!(cpuInfo[2] & (1 << 5))) {
        return STATUS_HV_NOT_AVAILABLE;
    }

    Ia32FeatureControlMsr featCtl = {UtilReadMsr64FromEnum(Msr::kIa32FeatureControl)};
    if (!featCtl.fields.lock) {
        featCtl.fields.lock = true;
        UtilWriteMsr64FromEnum(Msr::kIa32FeatureControl, featCtl.all);
        featCtl.all = UtilReadMsr64FromEnum(Msr::kIa32FeatureControl);
        if (!featCtl.fields.lock) return STATUS_HV_NOT_AVAILABLE;
    }
    if (!featCtl.fields.enable_vmxon) {
        return STATUS_HV_NOT_AVAILABLE;
    }

    return STATUS_SUCCESS;
}

extern "C" NTSTATUS HpCoreVmxOn()
{
    NTSTATUS status = HpCoreInitialize();
    if (!NT_SUCCESS(status)) return status;

    auto pd = (ProcessorData*)ExAllocatePoolZero(NonPagedPool, sizeof(ProcessorData), 'PpyH');
    if (!pd) return STATUS_INSUFFICIENT_RESOURCES;

    // Allocate VMXON region
    pd->vmxon_region = (VmControlStructure*)UtilAllocateContiguous(0x1000);
    if (!pd->vmxon_region) { ExFreePool(pd); return STATUS_INSUFFICIENT_RESOURCES; }

    // Allocate VMCS region
    pd->vmcs_region = (VmControlStructure*)UtilAllocateContiguous(0x1000);
    if (!pd->vmcs_region) {
        UtilFreeContiguous(pd->vmxon_region);
        ExFreePool(pd);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    // Allocate VMM stack (8KB)
    pd->vmm_stack_limit = UtilAllocateContiguous(0x2000);
    if (!pd->vmm_stack_limit) {
        UtilFreeContiguous(pd->vmcs_region);
        UtilFreeContiguous(pd->vmxon_region);
        ExFreePool(pd);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    // Allocate shared data with bitmaps
    auto sharedData = (SharedProcessorData*)ExAllocatePoolZero(
        NonPagedPool, sizeof(SharedProcessorData), 'PpyH');
    if (sharedData) {
        sharedData->msr_bitmap = VmpBuildMsrBitmap();
        auto ioBitmaps = VmpBuildIoBitmaps();
        if (ioBitmaps) {
            sharedData->io_bitmap_a = ioBitmaps;
            sharedData->io_bitmap_b = ioBitmaps + 0x1000;
        }
        sharedData->reference_count = 1;
    }
    pd->shared_data = sharedData;

    g_ProcessorData = pd;

    if (!VmpEnterVmxMode(pd)) {
        DbgPrint("[HP] VmpEnterVmxMode FAILED\n");
        if (pd->shared_data) {
            if (pd->shared_data->msr_bitmap) ExFreePool(pd->shared_data->msr_bitmap);
            if (pd->shared_data->io_bitmap_a) ExFreePool(pd->shared_data->io_bitmap_a);
            ExFreePool(pd->shared_data);
        }
        UtilFreeContiguous(pd->vmm_stack_limit);
        UtilFreeContiguous(pd->vmcs_region);
        UtilFreeContiguous(pd->vmxon_region);
        ExFreePool(pd);
        g_ProcessorData = nullptr;
        return STATUS_HV_OPERATION_FAILED;
    }

    pd->VmxOn = true;
    DbgPrint("[HP] VMX root operation entered on processor %d\n",
        KeGetCurrentProcessorNumberEx(nullptr));
    return STATUS_SUCCESS;
}

extern "C" NTSTATUS HpCoreVmxOff()
{
    if (!g_ProcessorData) return STATUS_SUCCESS;
    Vmxoff();
    g_ProcessorData->VmxOn = false;

    if (g_ProcessorData->shared_data) {
        if (g_ProcessorData->shared_data->msr_bitmap) ExFreePool(g_ProcessorData->shared_data->msr_bitmap);
        if (g_ProcessorData->shared_data->io_bitmap_a) ExFreePool(g_ProcessorData->shared_data->io_bitmap_a);
        ExFreePool(g_ProcessorData->shared_data);
    }
    UtilFreeContiguous(g_ProcessorData->vmm_stack_limit);
    UtilFreeContiguous(g_ProcessorData->vmcs_region);
    UtilFreeContiguous(g_ProcessorData->vmxon_region);
    ExFreePool(g_ProcessorData);
    g_ProcessorData = nullptr;
    return STATUS_SUCCESS;
}

extern "C" NTSTATUS HpCoreCreateVM()
{
    if (!g_ProcessorData) return STATUS_INVALID_DEVICE_STATE;
    if (!g_ProcessorData->VmxOn) return STATUS_INVALID_DEVICE_STATE;

    if (!VmpInitializeVmcs(g_ProcessorData)) {
        DbgPrint("[HP] VmpInitializeVmcs FAILED\n");
        return STATUS_UNSUCCESSFUL;
    }

    return STATUS_SUCCESS;
}

extern "C" NTSTATUS HpCoreSetupVMCS(ULONG64 guestRip, ULONG64 guestRsp)
{
    if (!g_ProcessorData) return STATUS_INVALID_DEVICE_STATE;
    if (!g_ProcessorData->VmxOn) return STATUS_INVALID_DEVICE_STATE;

    // Build VMM stack following HP layout:
    //   vmm_stack_region_base (= vmm_stack_limit + 0x2000)
    //     [8 bytes] ProcessorData*     (vmm_stack_data)
    //     [28h]     MachineFrame       (just space, for unwind)
    //   vmm_stack_base = vmm_stack_data - sizeof(MachineFrame)  <-- HostRsp
    ULONG_PTR stackTop = (ULONG_PTR)g_ProcessorData->vmm_stack_limit + 0x2000;
    ULONG_PTR vmmStackData = stackTop - sizeof(void*);
    *(ProcessorData**)vmmStackData = g_ProcessorData;
    ULONG_PTR vmmStackBase = vmmStackData - sizeof(MachineFrame);

    g_ProcessorData->GuestRip = guestRip;
    g_ProcessorData->GuestRsp = guestRsp;

    if (!VmpSetupVmcs(g_ProcessorData, guestRsp, guestRip, vmmStackBase)) {
        DbgPrint("[HP] VmpSetupVmcs FAILED\n");
        return STATUS_UNSUCCESSFUL;
    }

    return STATUS_SUCCESS;
}

extern "C" NTSTATUS HpCoreRun()
{
    if (!g_ProcessorData) return STATUS_INVALID_DEVICE_STATE;
    if (!g_ProcessorData->VmxOn) {
        DbgPrint("[HP] HpCoreRun: VMX not on\n");
        return STATUS_INVALID_DEVICE_STATE;
    }

    DbgPrint("[HP] VMLAUNCH: GuestRIP=0x%llx GuestRSP=0x%llx\n",
        g_ProcessorData->GuestRip, g_ProcessorData->GuestRsp);

    VmpLaunchVm();

    DbgPrint("[HP] VMLAUNCH returned (should not happen with success)\n");
    return STATUS_HV_OPERATION_FAILED;
}

// Diagnostic stub for driver.c IOCTL handler (returns zeros, data ignored)
extern "C" void HpCoreGetDiagData(void* out, ULONG size)
{
    if (out && size > 0) RtlZeroMemory(out, size);
}

extern "C" VOID HpCoreDestroy()
{
    if (!g_ProcessorData) return;
    if (g_ProcessorData->VmxOn) {
        Vmxoff();
        g_ProcessorData->VmxOn = false;
    }

    if (g_ProcessorData->shared_data) {
        if (g_ProcessorData->shared_data->msr_bitmap) ExFreePool(g_ProcessorData->shared_data->msr_bitmap);
        if (g_ProcessorData->shared_data->io_bitmap_a) ExFreePool(g_ProcessorData->shared_data->io_bitmap_a);
        ExFreePool(g_ProcessorData->shared_data);
    }
    if (g_ProcessorData->vmm_stack_limit) UtilFreeContiguous(g_ProcessorData->vmm_stack_limit);
    if (g_ProcessorData->vmcs_region) UtilFreeContiguous(g_ProcessorData->vmcs_region);
    if (g_ProcessorData->vmxon_region) UtilFreeContiguous(g_ProcessorData->vmxon_region);
    ExFreePool(g_ProcessorData);
    g_ProcessorData = nullptr;
}

extern "C" BOOLEAN HpCoreIsAvailable()
{
    int cpuInfo[4] = {};
    __cpuid(cpuInfo, 1);
    return (cpuInfo[2] >> 5) & 1;
}

extern "C" const char* HpCoreGetName()
{
    return "HyperPlatform";
}

extern "C" VOID HpCoreSetVmxOnFlag(BOOLEAN on)
{
    if (g_ProcessorData)
    {
        g_ProcessorData->VmxOn = on;
    }
}
