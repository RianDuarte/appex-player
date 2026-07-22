#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_ref_vmx.h"

#define APPEX_VMCS_DUMP_MAX_FIELDS 120

static const struct {
    UINT64 Encoding;
    const char* Name;
} g_VmcsFieldNames[] = {
    {0x0000, "VPID"},
    {0x0002, "POSTED_INTR_NV"},
    {0x0004, "EPTP_INDEX"},
    {0x2000, "IO_BITMAP_A"},
    {0x2002, "IO_BITMAP_B"},
    {0x2004, "MSR_BITMAP_ADDR"},
    {0x2006, "VMEXIT_MSR_STORE_ADDR"},
    {0x2008, "VMEXIT_MSR_LOAD_ADDR"},
    {0x200A, "VMENTRY_MSR_LOAD_ADDR"},
    {0x200C, "EXECUTIVE_VMCS_PTR"},
    {0x200E, "VMCS_LINK_PTR64"},
    {0x2010, "TSC_OFFSET"},
    {0x2012, "VIRTUAL_APIC_ADDR"},
    {0x2014, "APIC_ACCESS_ADDR"},
    {0x2016, "POSTED_INTR_DESC"},
    {0x2018, "VMFUNC_CTRLS"},
    {0x201A, "EPT_POINTER"},
    {0x201C, "EOI_EXIT_BITMAP0"},
    {0x201E, "EOI_EXIT_BITMAP1"},
    {0x2020, "EOI_EXIT_BITMAP2"},
    {0x2022, "EOI_EXIT_BITMAP3"},
    {0x2024, "EPT_PTR_LIST_PTR"},
    {0x2026, "VMREAD_BITMAP_PTR"},
    {0x2028, "VMWRITE_BITMAP_PTR"},
    {0x2032, "TSC_MULTIPLIER"},
    {0x2400, "GUEST_PHYSICAL_ADDR"},
    {0x2800, "GUEST_VMCS_LINK_PTR"},
    {0x2802, "GUEST_DEBUGCTL"},
    {0x2804, "GUEST_PAT"},
    {0x2806, "GUEST_EFER"},
    {0x2808, "GUEST_PERF_GLOBAL_CTRL"},
    {0x280A, "GUEST_PDPTE0"},
    {0x280C, "GUEST_PDPTE1"},
    {0x280E, "GUEST_PDPTE2"},
    {0x2810, "GUEST_PDPTE3"},
    {0x2812, "GUEST_BNDCFGS"},
    {0x2C00, "HOST_PAT"},
    {0x2C02, "HOST_EFER"},
    {0x2C04, "HOST_PERF_GLOBAL_CTRL"},
    {0x4000, "PIN_BASED_CTLS"},
    {0x4002, "PROC_BASED_CTLS"},
    {0x4004, "EXCEPTION_BITMAP"},
    {0x4006, "PF_ERROR_CODE_MASK"},
    {0x4008, "PF_ERROR_CODE_MATCH"},
    {0x400A, "CR3_TARGET_COUNT"},
    {0x400C, "EXIT_CTLS"},
    {0x400E, "EXIT_MSR_STORE_COUNT"},
    {0x4010, "EXIT_MSR_LOAD_COUNT"},
    {0x4012, "ENTRY_CTLS"},
    {0x4014, "ENTRY_MSR_LOAD_COUNT"},
    {0x4016, "ENTRY_INTERRUPTION_INFO"},
    {0x4018, "ENTRY_EXCEPTION_ERRCODE"},
    {0x401A, "ENTRY_INSTRUCTION_LENGTH"},
    {0x401C, "TPR_THRESHOLD"},
    {0x401E, "SECONDARY_PROC_CTLS"},
    {0x4020, "PLE_GAP"},
    {0x4022, "PLE_WINDOW"},
    {0x4400, "VM_INSTRUCTION_ERROR"},
    {0x4402, "VMEXIT_REASON"},
    {0x4404, "VMEXIT_INTERRUPTION_INFO"},
    {0x4406, "VMEXIT_INTERRUPTION_ERR"},
    {0x4408, "IDT_VECTORING_INFO"},
    {0x440A, "IDT_VECTORING_ERR"},
    {0x440C, "VMEXIT_INSTRUCTION_LEN"},
    {0x440E, "VMEXIT_INSTRUCTION_INFO"},
    {0x6000, "CR0_GUEST_HOST_MASK"},
    {0x6002, "CR4_GUEST_HOST_MASK"},
    {0x6004, "CR0_READ_SHADOW"},
    {0x6006, "CR4_READ_SHADOW"},
    {0x6008, "CR3_TARGET_VALUE0"},
    {0x600A, "CR3_TARGET_VALUE1"},
    {0x600C, "CR3_TARGET_VALUE2"},
    {0x600E, "CR3_TARGET_VALUE3"},
    {0x6400, "EXIT_QUALIFICATION"},
    {0x6402, "IO_RCX"},
    {0x6404, "IO_RSI"},
    {0x6406, "IO_RDI"},
    {0x6408, "IO_RIP"},
    {0x640A, "GUEST_LINEAR_ADDRESS"},
    {0x0800, "GUEST_ES_SELECTOR"},
    {0x0802, "GUEST_CS_SELECTOR"},
    {0x0804, "GUEST_SS_SELECTOR"},
    {0x0806, "GUEST_DS_SELECTOR"},
    {0x0808, "GUEST_FS_SELECTOR"},
    {0x080A, "GUEST_GS_SELECTOR"},
    {0x080C, "GUEST_LDTR_SELECTOR"},
    {0x080E, "GUEST_TR_SELECTOR"},
    {0x0810, "GUEST_INTR_STATUS"},
    {0x0812, "PML_INDEX"},
    {0x0C00, "HOST_ES_SELECTOR"},
    {0x0C02, "HOST_CS_SELECTOR"},
    {0x0C04, "HOST_SS_SELECTOR"},
    {0x0C06, "HOST_DS_SELECTOR"},
    {0x0C08, "HOST_FS_SELECTOR"},
    {0x0C0A, "HOST_GS_SELECTOR"},
    {0x0C0C, "HOST_TR_SELECTOR"},
    {0x4800, "GUEST_ES_LIMIT"},
    {0x4802, "GUEST_CS_LIMIT"},
    {0x4804, "GUEST_SS_LIMIT"},
    {0x4806, "GUEST_DS_LIMIT"},
    {0x4808, "GUEST_FS_LIMIT"},
    {0x480A, "GUEST_GS_LIMIT"},
    {0x480C, "GUEST_LDTR_LIMIT"},
    {0x480E, "GUEST_TR_LIMIT"},
    {0x4810, "GUEST_GDTR_LIMIT"},
    {0x4812, "GUEST_IDTR_LIMIT"},
    {0x4814, "GUEST_ES_ACCESS_RIGHTS"},
    {0x4816, "GUEST_CS_ACCESS_RIGHTS"},
    {0x4818, "GUEST_SS_ACCESS_RIGHTS"},
    {0x481A, "GUEST_DS_ACCESS_RIGHTS"},
    {0x481C, "GUEST_FS_ACCESS_RIGHTS"},
    {0x481E, "GUEST_GS_ACCESS_RIGHTS"},
    {0x4820, "GUEST_LDTR_ACCESS_RIGHTS"},
    {0x4822, "GUEST_TR_ACCESS_RIGHTS"},
    {0x4824, "GUEST_INTERRUPTIBILITY"},
    {0x4826, "GUEST_ACTIVITY_STATE"},
    {0x482A, "GUEST_SYSENTER_CS"},
    {0x482E, "GUEST_PREEMPTION_TIMER"},
    {0x4C00, "HOST_SYSENTER_CS"},
    {0x6800, "GUEST_CR0"},
    {0x6802, "GUEST_CR3"},
    {0x6804, "GUEST_CR4"},
    {0x6806, "GUEST_ES_BASE"},
    {0x6808, "GUEST_CS_BASE"},
    {0x680A, "GUEST_SS_BASE"},
    {0x680C, "GUEST_DS_BASE"},
    {0x680E, "GUEST_FS_BASE"},
    {0x6810, "GUEST_GS_BASE"},
    {0x6812, "GUEST_LDTR_BASE"},
    {0x6814, "GUEST_TR_BASE"},
    {0x6816, "GUEST_GDTR_BASE"},
    {0x6818, "GUEST_IDTR_BASE"},
    {0x681A, "GUEST_DR7"},
    {0x681C, "GUEST_RSP"},
    {0x681E, "GUEST_RIP"},
    {0x6820, "GUEST_RFLAGS"},
    {0x6822, "GUEST_PENDING_DBG_XCPTS"},
    {0x6824, "GUEST_SYSENTER_ESP"},
    {0x6826, "GUEST_SYSENTER_EIP"},
    {0x6C00, "HOST_CR0"},
    {0x6C02, "HOST_CR3"},
    {0x6C04, "HOST_CR4"},
    {0x6C06, "HOST_FS_BASE"},
    {0x6C08, "HOST_GS_BASE"},
    {0x6C0A, "HOST_TR_BASE"},
    {0x6C0C, "HOST_GDTR_BASE"},
    {0x6C0E, "HOST_IDTR_BASE"},
    {0x6C10, "HOST_SYSENTER_ESP"},
    {0x6C12, "HOST_SYSENTER_EIP"},
    {0x6C14, "HOST_RSP"},
    {0x6C16, "HOST_RIP"},
};

static UINT32 g_VmcsDumpCount = 0;

VOID
AppexVmcsDumpAll(VOID)
{
    UINT32 totalFields = sizeof(g_VmcsFieldNames) / sizeof(g_VmcsFieldNames[0]);
    UINT32 i;

    g_VmcsDumpCount = 0;

    DbgPrint("APPEX: ====== VMCS DUMP (before launch) ======\n");
    DbgPrint("APPEX: Idx  Enc    Name                            Value               Status\n");

    for (i = 0; i < totalFields; i++) {
        UINT64 encoding = g_VmcsFieldNames[i].Encoding;
        const char* name = g_VmcsFieldNames[i].Name;
        UINT64 value = 0;
        UINT64 instrErr = 0;
        UINT8 st;

        st = AppexRefVmread(encoding, &value, &instrErr);

        DbgPrint("APPEX: %4u 0x%04X %-30s 0x%016llX  st=%u",
                 i, (UINT32)encoding, name, value, (UINT32)st);
        if (st != 0) {
            DbgPrint(" err=%llu", instrErr);
        }
        DbgPrint("\n");

        g_VmcsDumpCount++;
    }

    DbgPrint("APPEX: ====== VMCS DUMP END (total %u fields) ======\n", g_VmcsDumpCount);
}
