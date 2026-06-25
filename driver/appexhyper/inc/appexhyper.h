// APPEXPlayer - Native Hypervisor Driver
// Shared header: used by both driver (appexhyper.sys) and user-mode (NativeBackend)
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_DEVICE_NAME          L"\\Device\\AppexHyper"
#define APPEX_SYMBOLIC_LINK_NAME   L"\\DosDevices\\AppexHyper"
#define APPEX_USERMODE_PATH        L"\\\\.\\AppexHyper"

// IOCTL codes
#define IOCTL_APPEX_PING             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VERSION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_CAPABILITIES CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMXON            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x810, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMXOFF           CTL_CODE(FILE_DEVICE_UNKNOWN, 0x811, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMX_STATE    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x812, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_LOAD        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x813, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_UNLOAD      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x814, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMCS_STATE   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x815, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.2 safe incremental: single field VMWRITE/VMREAD
#define IOCTL_APPEX_VMCS_WRITE_FIELD      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x818, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_READ_FIELD       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x819, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.3: VMCS controls setup and get
#define IOCTL_APPEX_VMCS_SETUP_CONTROLS   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81A, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMCS_CONTROLS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81B, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.4A: VMCS Host/Guest State validation (VMREAD/VMWRITE apenas, sem VMLAUNCH)
#define IOCTL_APPEX_VMCS_STATE_TEST       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81C, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5A: CPU table state helpers (GDTR/IDTR/TR, sem VMX)
#define IOCTL_APPEX_GET_CPU_TABLE_STATE   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5B: Host stack dedicada em pool nao paginavel
#define IOCTL_APPEX_ALLOC_HOST_STACK      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x820, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_FREE_HOST_STACK       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x821, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_HOST_STACK_STATE  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x822, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5C: Real Host/Guest State (valores reais da CPU, sem VMLAUNCH)
#define IOCTL_APPEX_SETUP_REAL_STATE      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x823, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_REAL_STATE        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x824, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5D: Guest CPUID smoke-test code + Guest Stack em pool nao paginavel
#define IOCTL_APPEX_ALLOC_GUEST_REGIONS   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x825, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5E: Primeiro VMLAUNCH controlado
#define IOCTL_APPEX_VMLAUNCH_TEST         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x828, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5E.1: Diagnostico de controles VMCS
#define IOCTL_APPEX_VMCS_DUMP_CONTROLS   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x829, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5F: VMLAUNCH seguro, captura um VMEXIT e retorna sem VMRESUME
#define IOCTL_APPEX_VMLAUNCH_TEST_SAFE    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82A, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5G: Stage0 CPUID smoke test, VMEXIT minimo absoluto sem C, sem VMREAD
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82B, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5H: HOST STATE audit only. No VMLAUNCH, no VMRESUME, no guest entry.
#define IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82C, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5I: guest code executable-source audit. No VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5J: read Stage0 breadcrumbs only. No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_STAGE0_READ_BREADCRUMBS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82E, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5K: Stage0A CPUID smoke test; VMXOFF runs in C after trampoline return.
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82F, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5L: Stage0B CPUID smoke test; VMXOFF + CR4.VMXE clear entirely in stub ASM.
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB CTL_CODE(FILE_DEVICE_UNKNOWN, 0x830, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5M: Stage0C CPUID smoke test; stub restores CR8/RFLAGS before returning to C.
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x831, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5N: Stage1 minimal CPUID exit reason capture; no VMRESUME.
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON CTL_CODE(FILE_DEVICE_UNKNOWN, 0x832, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5O: Stage2 advances GUEST_RIP after CPUID VMEXIT; no VMRESUME.
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x833, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6C: query VMX core/vCPU architecture state. No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x834, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6D: query VMCS build plan (no-launch). No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x835, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6E: query VM-exit path plan (no-launch audit). No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x836, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6F: clean Stage0 dry-run pre-launch validation. No VMLAUNCH, no VMRESUME, no runtime.
#define IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x837, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6G: query imported AEHD model status. No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x838, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6H: query AEHD-inspired CPUID and MSR model. No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x839, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6I: query AEHD-inspired guest memory and EPT model. No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x83A, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.6J: EPT page table builder dry-run. No VMXON, no VMLAUNCH, no VMRESUME, no INVEPT.
#define IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x83B, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.7A: controlled VMXON smoke test. No VMLAUNCH, no VMRESUME, no INVEPT.
#define IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x83C, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.7B: controlled VMCS smoke test (VMCLEAR/VMPTRLD/VMWRITE/VMREAD). No VMLAUNCH, no VMRESUME, no INVEPT.
#define IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x83D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.7C: full VMCS setup smoke test (controls + host state + guest state). No VMLAUNCH, no VMRESUME, no INVEPT.
#define IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x83E, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.7D: EPTP/INVEPT smoke test. No VMLAUNCH, no VMRESUME, no guest code.
#define IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x83F, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.7E: Final pre-launch VMCS with EPT enabled. No VMLAUNCH, no VMRESUME, no guest code execution.
#define IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x840, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8A: First clean VMLAUNCH with CPUID exit. No VMRESUME, no Stage0/Stage1/Stage2.
#define IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x841, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8A-DIAG: Guest state prelaunch audit (no-launch). Set up VMCS, read all fields, no VMLAUNCH.
#define IOCTL_APPEX_QUERY_48A_GUEST_STATE_PRELAUNCH_AUDIT_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x842, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8C: Open-source guided VMCS audit and first launch. No VMRESUME.
#define IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH CTL_CODE(FILE_DEVICE_UNKNOWN, 0x843, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x844, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8D: VMLAUNCH CPUID exit -> advance RIP -> one VMRESUME -> HLT exit.
#define IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT                 CTL_CODE(FILE_DEVICE_UNKNOWN, 0x845, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8E: limited VMEXIT loop over CPUID; CPUID; HLT, max 2 VMRESUMEs.
#define IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x846, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8F: CPUID emulation basic. One VMLAUNCH, one VMRESUME, CPUID leaf 0 emulation.
#define IOCTL_APPEX_48F_CPUID_EMULATION_BASIC                    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x847, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8G: CPUID multi-leaf emulation. Guest code: mov eax,0; cpuid; mov eax,1; cpuid; hlt. Max 2 VMRESUME.
#define IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION              CTL_CODE(FILE_DEVICE_UNKNOWN, 0x848, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8F-BSOD2: VMEXIT stub/context audit only. No VMXON, no VMLAUNCH, no VMRESUME.
#define IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x849, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8H: RDMSR emulation basic. One VMLAUNCH, one VMRESUME, RDMSR -> HLT.
#define IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x84A, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8I: WRMSR emulation basic. One VMLAUNCH, one VMRESUME, WRMSR -> HLT.
#define IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x84B, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8J: CR access emulation basic. One VMLAUNCH, one VMRESUME, MOV CR3,RAX -> HLT.
#define IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION              CTL_CODE(FILE_DEVICE_UNKNOWN, 0x84C, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8K: CR0/CR4 access emulation basic. One VMLAUNCH, one VMRESUME, MOV CR4/CR0,RAX -> HLT.
#define IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x84D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8L: Basic EPT violation handler. One VMLAUNCH, zero VMRESUME, read unmapped GPA -> EPT violation.
#define IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x84E, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8M: EPT map-on-demand resume. One VMLAUNCH, one VMRESUME, EPT violation -> map -> resume -> HLT.
#define IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x84F, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8M-BSOD1: EPT map-on-demand audit no-runtime. No VMXON/VMLAUNCH/VMRESUME.
#define IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x850, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8N: Basic I/O port serial COM1 handler. One VMLAUNCH, one VMRESUME, I/O instruction -> HLT.
#define IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x851, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8N-IOEXIT-CAPS-FIX1: I/O exit capabilities audit no-runtime.
#define IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x852, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8O: Basic COM1 UART IN OUT emulation. VMLAUNCH, I/O OUT 0x3F8, VMRESUME, I/O IN 0x3FD, VMRESUME, HLT.
#define IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT           CTL_CODE(FILE_DEVICE_UNKNOWN, 0x853, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8O-BSOD1: COM1 IN/OUT stub audit no-runtime. No VMXON/VMLAUNCH/VMRESUME.
#define IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x854, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8P: Basic exception page fault decode. One VMLAUNCH, #PF exception/NMI exit, zero VMRESUME.
#define IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x855, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8Q: Basic page fault injection to guest handler. One VMLAUNCH, one VMRESUME.
#define IOCTL_APPEX_48Q_BASIC_PF_INJECTION CTL_CODE(FILE_DEVICE_UNKNOWN, 0x856, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8R: Minimal guest kernel harness with COM1, CPUID, MSR, #PF injection and HLT.
#define IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x857, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8R-BSOD1-AUTOFORENSICS: no-runtime flight recorder and gate audit.
#define IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x858, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x859, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8R-TRACE1: subfases parciais do 4.8R split
#define IOCTL_APPEX_48R_PART1_SERIAL_CPUID             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x85A, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48R_PART2_SERIAL_MSR               CTL_CODE(FILE_DEVICE_UNKNOWN, 0x85B, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x85C, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x85D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8R-FIX1: full rebuild audit no-runtime
#define IOCTL_APPEX_48R_FULL_REBUILD_AUDIT_NO_RUNTIME  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x85E, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8S: external flat guest payload loader
#define IOCTL_APPEX_48S_EXTERNAL_FLAT_GUEST_PAYLOAD     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x860, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48S_PAYLOAD_LOADER_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x861, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8T: guest payload header loader
#define IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x862, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x863, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8U-BSOD1: toolchain payload forensics audit no-runtime
#define IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x864, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8V: sectioned guest payload
#define IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x865, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48V_SECTIONED_PAYLOAD_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x866, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.8W: sectioned payload with data section
#define IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x867, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_48W_SECTIONED_DATA_AUDIT_NO_RUNTIME    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x868, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9A: timer interrupt injection
#define IOCTL_APPEX_49A_TIMER_INTERRUPT_INJECTION          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x870, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49A_TIMER_INTERRUPT_AUDIT_NO_RUNTIME   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x871, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9B: VM-entry timer interrupt injection
#define IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x873, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49B_TIMER_INTR_AUDIT_NO_RUNTIME        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x872, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C: VM-entry interrupt injection diagnostics matrix
#define IOCTL_APPEX_49C_INTR_INJECTION_DIAG_AUDIT           CTL_CODE(FILE_DEVICE_UNKNOWN, 0x874, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x875, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C-BSOD1: crash forensics no-runtime audit (VMREAD after VMXOFF)
#define IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME              CTL_CODE(FILE_DEVICE_UNKNOWN, 0x876, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C-FIX1: pre-VMXOFF diagnostics capture audit no-runtime
#define IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x877, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C-FIX2: baseline payload launch audit no-runtime
#define IOCTL_APPEX_49C_FIX2_BASELINE_AUDIT_NO_RUNTIME        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x878, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C-FIX3: baseline diff 0x870 vs 0x875 audit no-runtime
#define IOCTL_APPEX_49C_FIX3_BASELINE_DIFF_AUDIT_NO_RUNTIME    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x879, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C-FIX4: early return diagnostics audit no-runtime
#define IOCTL_APPEX_49C_FIX4_EARLY_RETURN_AUDIT_NO_RUNTIME      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x87A, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9C-FIX5: stable result ABI audit no-runtime
#define IOCTL_APPEX_49C_FIX5_RESULT_ABI_AUDIT_NO_RUNTIME         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x87B, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9D: controlled timer single injection
#define IOCTL_APPEX_49D_TIMER_SINGLE_INJECT_AUDIT_NO_RUNTIME     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x87C, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49D_TIMER_SINGLE_INJECT                       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x87D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9D-BSOD1: forensic audit no-runtime (blocked: 0x87D, 0x875, 0x873)
#define IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME                    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x87E, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9E: guest self INT20 handler validation (no VM-entry injection)
#define IOCTL_APPEX_49E_SELF_INT20_AUDIT_NO_RUNTIME               CTL_CODE(FILE_DEVICE_UNKNOWN, 0x87F, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49E_SELF_INT20_HANDLER_VALIDATION             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x880, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9F: safe VM entry INT20 injection with proven handler
#define IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_AUDIT_NO_RUNTIME      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x881, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x882, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9G: STI-enabled safe VM entry INT20 injection
#define IOCTL_APPEX_49G_STI_INT20_AUDIT_NO_RUNTIME                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x883, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49G_STI_SAFE_INT20_INJECT                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x884, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9H: controlled periodic INT20 timer ticks
#define IOCTL_APPEX_49H_PERIODIC_INT20_AUDIT_NO_RUNTIME           CTL_CODE(FILE_DEVICE_UNKNOWN, 0x885, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49H_PERIODIC_INT20_TICKS                      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x886, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9I: tick driven guest loop
#define IOCTL_APPEX_49I_TICK_LOOP_AUDIT_NO_RUNTIME                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x887, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49I_TICK_LOOP_RUNTIME                         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x888, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9J: tick driven HLT wake loop
#define IOCTL_APPEX_49J_HLT_TICK_LOOP_AUDIT_NO_RUNTIME            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x889, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49J_HLT_TICK_LOOP_RUNTIME                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x88A, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9K: programmable virtual timer
#define IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_AUDIT_NO_RUNTIME       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x88B, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x88C, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9L: virtual IRQ controller abstraction
#define IOCTL_APPEX_49L_VIRQ_AUDIT_NO_RUNTIME                     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x88D, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49L_VIRQ_TIMER_RUNTIME                        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x88E, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9M: minimal local APIC timer skeleton
#define IOCTL_APPEX_49M_VLAPIC_TIMER_AUDIT_NO_RUNTIME             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x88F, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49M_VLAPIC_TIMER_RUNTIME                      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x890, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9N: PIT IRQ0 to vLAPIC timer bridge
#define IOCTL_APPEX_49N_VPIT_IRQ0_AUDIT_NO_RUNTIME                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x891, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49N_VPIT_IRQ0_RUNTIME                         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x892, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9O: PIT I/O ports programming skeleton
#define IOCTL_APPEX_49O_PIT_IO_AUDIT_NO_RUNTIME                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x893, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49O_PIT_IO_RUNTIME                            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x894, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9P: vPIC IRQ0 routing skeleton
#define IOCTL_APPEX_49P_VPIC_IRQ0_AUDIT_NO_RUNTIME                CTL_CODE(FILE_DEVICE_UNKNOWN, 0x895, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49P_VPIC_IRQ0_RUNTIME                         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x896, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9Q: PIC I/O ports programming skeleton
#define IOCTL_APPEX_49Q_PIC_IO_AUDIT_NO_RUNTIME                   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x897, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49Q_PIC_IO_RUNTIME                            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x898, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9Q-FIX7: I/O trace diagnostic
#define IOCTL_APPEX_49Q_IO_TRACE_READ                             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x899, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.9R: PIC mask + EOI
#define IOCTL_APPEX_49R_PIC_MASK_EOI_AUDIT_NO_RUNTIME             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x89A, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_49R_PIC_MASK_EOI_RUNTIME                      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x89B, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_FREE_GUEST_REGIONS    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x826, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_GUEST_REGIONS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x827, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Driver version
#define APPEX_DRIVER_VERSION_MAJOR 0
#define APPEX_DRIVER_VERSION_MINOR 1
#define APPEX_DRIVER_VERSION_PATCH 0

typedef struct _APPEX_DRIVER_VERSION {
    USHORT Major;
    USHORT Minor;
    USHORT Patch;
    USHORT Reserved;
    WCHAR  BuildDate[32];
    WCHAR  BuildTime[32];
} APPEX_DRIVER_VERSION;
typedef APPEX_DRIVER_VERSION *PAPPEX_DRIVER_VERSION;

// CPU capabilities (detected at driver load)
typedef struct _APPEX_CPU_CAPABILITIES {
    // Intel VMX
    BOOLEAN VmxSupported;
    BOOLEAN EptSupported;
    BOOLEAN UnrestrictedGuestSupported;
    BOOLEAN ApicvSupported;
    BOOLEAN Page1GSupported;
    BOOLEAN Page2MSupported;
    BOOLEAN MpxSupported;
    // AMD SVM
    BOOLEAN SvpSupported;
    BOOLEAN NptSupported;
    BOOLEAN NripSupported;
    // Common
    BOOLEAN NxSupported;
    BOOLEAN X2ApicSupported;
    BOOLEAN SmepSupported;
    BOOLEAN SmapSupported;
    BOOLEAN UmipSupported;
    // VMX feature control (IA32_FEATURE_CONTROL)
    BOOLEAN FeatureControlLocked;
    BOOLEAN FeatureControlVmxEnabled;
    // CPU identification
    UINT32  Stepping;
    UINT32  Model;
    UINT32  Family;
    UINT32  Type;
    UINT32  ExtendedFamily;
    UINT32  ExtendedModel;
    CHAR    VendorString[13];
    CHAR    BrandString[49];  // 48 chars + null terminator
    // Feature limits
    UINT32  MaxLeaf;
    UINT32  MaxExtendedLeaf;
    // Hypervisor detection
    BOOLEAN RunningUnderHypervisor;
    CHAR    HypervisorVendor[13];
} APPEX_CPU_CAPABILITIES;
typedef APPEX_CPU_CAPABILITIES *PAPPEX_CPU_CAPABILITIES;

// IOCTL structures
typedef struct _APPEX_PING_INPUT {
    ULONG  Magic;       // Must be 0x41505045 ("APPE")
    LARGE_INTEGER Timestamp;
} APPEX_PING_INPUT;
typedef APPEX_PING_INPUT *PAPPEX_PING_INPUT;

typedef struct _APPEX_PING_OUTPUT {
    ULONG   Magic;
    NTSTATUS DriverStatus;
    LARGE_INTEGER Timestamp;
    HANDLE  ProcessId;   // PsGetCurrentProcessId() returns HANDLE
    HANDLE  ThreadId;    // PsGetCurrentThreadId() returns HANDLE
} APPEX_PING_OUTPUT;
typedef APPEX_PING_OUTPUT *PAPPEX_PING_OUTPUT;

// VMX status (returned by IOCTL_APPEX_GET_VMX_STATE)
typedef struct _APPEX_VMX_STATUS {
    BOOLEAN VmxOn;              // VMXON active on current processor
    UINT32  ProcessorNumber;     // Logical processor number (group-relative)
    UINT64  VmxonRegionPa;       // Physical address of VMXON region (or 0)
    NTSTATUS LastError;          // Last VMX error (STATUS_SUCCESS = no error)
} APPEX_VMX_STATUS;
typedef APPEX_VMX_STATUS *PAPPEX_VMX_STATUS;

// VMCS status (returned by IOCTL_APPEX_GET_VMCS_STATE)
typedef struct _APPEX_VMCS_STATUS {
    BOOLEAN VmcsLoaded;         // VMCS loaded on current processor
    UINT32  ProcessorNumber;     // Logical processor number
    UINT64  VmcsRegionPa;        // Physical address of VMCS region (or 0)
    NTSTATUS LastError;          // Last VMCS error (STATUS_SUCCESS = no error)
} APPEX_VMCS_STATUS;
typedef APPEX_VMCS_STATUS *PAPPEX_VMCS_STATUS;

// Fase 4.2 safe: single VMCS field read/write
typedef struct _APPEX_VMCS_FIELD_RW {
    UINT64  Field;
    UINT64  Value;
    UINT64  Readback;
    NTSTATUS Status;
    UINT32  VmInstructionError;
} APPEX_VMCS_FIELD_RW;
typedef APPEX_VMCS_FIELD_RW *PAPPEX_VMCS_FIELD_RW;

// Fase 4.3: VMCS controls setup (minimal set, no VMLAUNCH)
typedef struct _APPEX_VMCS_CONTROLS {
    UINT64  PinBasedCtls;
    UINT64  CpuBasedCtls;
    UINT64  CpuBasedCtls2;   // secondary proc-based
    UINT64  ExitCtls;
    UINT64  EntryCtls;
    UINT64  LinkPointer;     // VMCS link ptr (must be 0xFFFFFFFFFFFFFFFF)
    NTSTATUS Status;
    UINT32  VmInstructionError;
    UINT32  Reserved;
} APPEX_VMCS_CONTROLS;
typedef APPEX_VMCS_CONTROLS *PAPPEX_VMCS_CONTROLS;

// Fase 4.4A: teste de estado Host/Guest VMCS (VMWRITE + VMREAD, sem VMLAUNCH)
typedef struct _APPEX_VMCS_STATE_SLOT {
    UINT32  FieldEncoding;
    UINT32  Reserved;      // padding
    UINT64  WriteValue;
    UINT64  ReadbackValue;
    NTSTATUS Status;        // STATUS_SUCCESS se write+read ok e match
    UINT32  VmInstructionError;
} APPEX_VMCS_STATE_SLOT;
typedef APPEX_VMCS_STATE_SLOT *PAPPEX_VMCS_STATE_SLOT;

#define APPEX_VMCS_STATE_TEST_MAX_SLOTS 40

typedef struct _APPEX_VMCS_STATE_TEST {
    UINT32  SlotCount;      // numero de slots preenchidos
    UINT32  Reserved;
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    APPEX_VMCS_STATE_SLOT Slots[APPEX_VMCS_STATE_TEST_MAX_SLOTS];
} APPEX_VMCS_STATE_TEST;
typedef APPEX_VMCS_STATE_TEST *PAPPEX_VMCS_STATE_TEST;

#pragma pack(push, 1)
// Fase 4.5A: Descriptor Table Register (GDTR / IDTR)
typedef struct _APPEX_DTR {
    USHORT  Limit;
    UINT64  Base;
} APPEX_DTR;
typedef APPEX_DTR *PAPPEX_DTR;
#pragma pack(pop)

// Fase 4.5A: CPU table state (retornado por IOCTL_APPEX_GET_CPU_TABLE_STATE)
typedef struct _APPEX_CPU_TABLE_STATE {
    APPEX_DTR   Gdtr;
    APPEX_DTR   Idtr;
    USHORT      TrSelector;
    USHORT      Reserved;
    NTSTATUS    DriverStatus;
} APPEX_CPU_TABLE_STATE;
typedef APPEX_CPU_TABLE_STATE *PAPPEX_CPU_TABLE_STATE;

// Fase 4.5C: Real Host/Guest State info (escrito e lido do VMCS)
typedef struct _APPEX_REAL_STATE_INFO {
    // Host state
    UINT64  HostCr0;
    UINT64  HostCr3;
    UINT64  HostCr4;
    USHORT  HostCsSelector;
    USHORT  HostSsSelector;
    USHORT  HostDsSelector;
    USHORT  HostEsSelector;
    USHORT  HostFsSelector;
    USHORT  HostGsSelector;
    USHORT  HostTrSelector;
    UINT64  HostFsBase;
    UINT64  HostGsBase;
    UINT64  HostTrBase;
    UINT64  HostGdtrBase;
    UINT32  HostGdtrLimit;
    UINT64  HostIdtrBase;
    UINT32  HostIdtrLimit;
    UINT64  HostSysenterCs;
    UINT64  HostSysenterEsp;
    UINT64  HostSysenterEip;
    UINT64  HostRsp;
    UINT64  HostRip;
    // Guest state
    UINT64  GuestCr0;
    UINT64  GuestCr3;
    UINT64  GuestCr4;
    UINT64  GuestRip;
    UINT64  GuestRsp;
    UINT64  GuestRflags;
    // Status
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT32  Reserved;
} APPEX_REAL_STATE_INFO;
typedef APPEX_REAL_STATE_INFO *PAPPEX_REAL_STATE_INFO;

// Fase 4.5H: HOST STATE audit without VMLAUNCH.
#define APPEX_HOST_AUDIT_VALID_HOST_GS_BASE      0x00000001ULL
#define APPEX_HOST_AUDIT_VALID_HOST_FS_BASE      0x00000002ULL
#define APPEX_HOST_AUDIT_VALID_HOST_TR_BASE      0x00000004ULL
#define APPEX_HOST_AUDIT_VALID_HOST_GDTR_BASE    0x00000008ULL
#define APPEX_HOST_AUDIT_VALID_HOST_IDTR_BASE    0x00000010ULL
#define APPEX_HOST_AUDIT_VALID_HOST_CR3          0x00000020ULL
#define APPEX_HOST_AUDIT_VALID_HOST_CR0          0x00000040ULL
#define APPEX_HOST_AUDIT_VALID_HOST_CR4          0x00000080ULL
#define APPEX_HOST_AUDIT_VALID_HOST_SELECTORS    0x00000100ULL
#define APPEX_HOST_AUDIT_VALID_HOST_EFER         0x00000200ULL
#define APPEX_HOST_AUDIT_VALID_HOST_RSP_RIP      0x00000400ULL
#define APPEX_HOST_AUDIT_VALID_NO_LAUNCH         0x80000000ULL

typedef struct _APPEX_HOST_STATE_AUDIT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT32  TargetProcessor;
    UINT32  DidVmxOn;
    UINT32  DidVmcsLoad;
    UINT32  DidSetupControls;
    UINT32  DidCleanupVmxOff;
    UINT32  Reserved0;

    UINT64  ValidationMask;
    UINT64  FailureMask;

    UINT64  PinBasedCtls;
    UINT64  CpuBasedCtls;
    UINT64  CpuBasedCtls2;
    UINT64  ExitCtls;
    UINT64  EntryCtls;

    UINT64  CpuCr0;
    UINT64  CpuCr3;
    UINT64  CpuCr4;
    UINT64  CpuIa32FsBase;
    UINT64  CpuIa32GsBase;
    UINT64  CpuIa32KernelGsBase;
    UINT64  CpuIa32Efer;
    UINT64  CpuSysenterCs;
    UINT64  CpuSysenterEsp;
    UINT64  CpuSysenterEip;
    APPEX_DTR CpuGdtr;
    APPEX_DTR CpuIdtr;
    USHORT  CpuCsSelector;
    USHORT  CpuSsSelector;
    USHORT  CpuDsSelector;
    USHORT  CpuEsSelector;
    USHORT  CpuFsSelector;
    USHORT  CpuGsSelector;
    USHORT  CpuTrSelector;
    USHORT  Reserved1;

    UINT64  TssDescriptorOffset;
    UINT64  TssDescriptorLow;
    UINT64  TssDescriptorHigh;
    UINT32  TssDescriptorLimit;
    UINT32  TssDescriptorAccessRights;
    UINT32  TssDescriptorValid;
    UINT32  Reserved2;

    UINT64  HostCr0Written;
    UINT64  HostCr3Written;
    UINT64  HostCr4Written;
    UINT64  HostFsBaseWritten;
    UINT64  HostGsBaseWritten;
    UINT64  HostTrBaseWritten;
    UINT64  HostGdtrBaseWritten;
    UINT64  HostIdtrBaseWritten;
    UINT64  HostSysenterCsWritten;
    UINT64  HostSysenterEspWritten;
    UINT64  HostSysenterEipWritten;
    UINT64  HostIa32EferWritten;
    UINT64  HostRspWritten;
    UINT64  HostRipWritten;
    USHORT  HostCsSelectorWritten;
    USHORT  HostSsSelectorWritten;
    USHORT  HostDsSelectorWritten;
    USHORT  HostEsSelectorWritten;
    USHORT  HostFsSelectorWritten;
    USHORT  HostGsSelectorWritten;
    USHORT  HostTrSelectorWritten;
    USHORT  Reserved3;

    UINT64  HostCr0Readback;
    UINT64  HostCr3Readback;
    UINT64  HostCr4Readback;
    UINT64  HostFsBaseReadback;
    UINT64  HostGsBaseReadback;
    UINT64  HostTrBaseReadback;
    UINT64  HostGdtrBaseReadback;
    UINT64  HostIdtrBaseReadback;
    UINT64  HostSysenterCsReadback;
    UINT64  HostSysenterEspReadback;
    UINT64  HostSysenterEipReadback;
    UINT64  HostIa32EferReadback;
    UINT64  HostRspReadback;
    UINT64  HostRipReadback;
    USHORT  HostCsSelectorReadback;
    USHORT  HostSsSelectorReadback;
    USHORT  HostDsSelectorReadback;
    USHORT  HostEsSelectorReadback;
    USHORT  HostFsSelectorReadback;
    USHORT  HostGsSelectorReadback;
    USHORT  HostTrSelectorReadback;
    USHORT  Reserved4;

    UINT64  FixedCr0Must1;
    UINT64  FixedCr0Allowed1;
    UINT64  FixedCr4Must1;
    UINT64  FixedCr4Allowed1;
} APPEX_HOST_STATE_AUDIT;
typedef APPEX_HOST_STATE_AUDIT *PAPPEX_HOST_STATE_AUDIT;

// Fase 4.5I: guest code executable audit without VMLAUNCH.
#define APPEX_GUEST_CODE_SOURCE_NONE        0U
#define APPEX_GUEST_CODE_SOURCE_POOL_NX     1U
#define APPEX_GUEST_CODE_SOURCE_DRIVER_TEXT 2U

typedef struct _APPEX_GUEST_CODE_EXEC_AUDIT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT32  TargetProcessor;
    UINT32  CurrentSource;
    UINT32  PreviousSource;
    UINT32  IsCurrentPoolNx;
    UINT32  IsCurrentDriverText;
    UINT32  IsExecutableForHostCr3;
    UINT32  Reserved0;

    UINT64  CurrentGuestCodeVa;
    UINT64  CurrentGuestCodePa;
    UINT64  CurrentGuestCodeSize;
    UINT64  CurrentGuestCodeAlignment;
    UINT64  CurrentGuestCodeBytes;

    UINT64  PreviousPoolCodeVa;
    UINT64  PreviousPoolCodePa;
    UINT64  PreviousPoolCodeSize;
    UINT64  PreviousPoolCodeAlignment;
    UINT64  PreviousPoolCodeBytes;

    UINT64  DriverTextStubVa;
    UINT64  DriverTextStubPa;
    UINT64  DriverTextStubBytes;
    UINT64  DriverImageBase;
    UINT64  DriverImageSize;
    UINT32  StubInsideDriverImage;
    UINT32  Reserved1;

    UINT64  ExceptionBitmap;
    UINT64  GuestCr3EqualsHostCr3Risk;
} APPEX_GUEST_CODE_EXEC_AUDIT;
typedef APPEX_GUEST_CODE_EXEC_AUDIT *PAPPEX_GUEST_CODE_EXEC_AUDIT;

// Fase 4.5J: persistent Stage0 breadcrumbs.
#define BC_STAGE0_BEGIN              0xB0000001ULL
#define BC_STAGE0_VMCS_READY         0xB0000002ULL
#define BC_STAGE0_HOST_READY         0xB0000003ULL
#define BC_STAGE0_GUEST_READY        0xB0000004ULL
#define BC_STAGE0_BEFORE_VMLAUNCH    0xB0000005ULL
#define BC_STAGE0_AFTER_VMEXIT_STUB  0xB0000006ULL
#define BC_STAGE0_AFTER_VMXOFF       0xB0000007ULL
#define BC_STAGE0_AFTER_TRAMPOLINE   0xB0000008ULL
#define BC_STAGE0_RETURN_TO_C        0xB0000009ULL
#define BC_STAGE0_VMXOFF_SKIPPED     0xB000000AULL
#define BC_STAGE0_CR8_SAVED          0xB000000BULL
#define BC_STAGE0_CR8_RESTORED       0xB000000CULL
#define BC_STAGE0_RFLAGS_RESTORED    0xB000000DULL
#define BC_STAGE0_SAFE_TO_COMPLETE_IRP 0xB000000EULL
#define BC_STAGE0_FAIL_BEFORE_ENTRY  0xB00000F1ULL

typedef struct _APPEX_STAGE0_BREADCRUMBS {
    UINT64 Breadcrumb;
    UINT64 LastCpu;
    UINT64 LaunchStatus;
    UINT64 VmxoffStatus;
    UINT64 HostRip;
    UINT64 HostRsp;
    UINT64 GuestRip;
    UINT64 GuestRsp;
} APPEX_STAGE0_BREADCRUMBS;
typedef APPEX_STAGE0_BREADCRUMBS *PAPPEX_STAGE0_BREADCRUMBS;

// Fase 4.5E.1: Diagnostico de controles VMCS
#define APPEX_DUMP_CONTROL_COUNT 5

typedef struct _APPEX_VMCS_CONTROL_DUMP {
    UINT64  CurrentValue;      // valor atual no VMCS
    UINT64  Allowed0;          // compat: guarda must-be-1 low32 do MSR
    UINT64  Allowed1;          // bits que podem ser 1 (MSR[63:32])
    UINT64  MustBeZero;        // bits que DEVEM ser 0 = ~Allowed1
    UINT64  MustBeOne;         // bits que DEVEM ser 1 = MSR[31:0]
    UINT64  InvalidZeroBits;   // bits que sao 0 mas deveriam ser 1
    UINT64  InvalidOneBits;    // bits que sao 1 mas deveriam ser 0
    UINT32  NameIndex;         // 0=Pin, 1=Proc, 2=Proc2, 3=Exit, 4=Entry
    UINT32  Valid;             // 1 se current respeita as mascaras
} APPEX_VMCS_CONTROL_DUMP;
typedef APPEX_VMCS_CONTROL_DUMP *PAPPEX_VMCS_CONTROL_DUMP;

typedef struct _APPEX_VMCS_DUMP_RESULT {
    NTSTATUS DriverStatus;
    UINT32   VmInstructionError;
    UINT32   TotalValid;       // quantos controles estao validos (0-5)
    APPEX_VMCS_CONTROL_DUMP Controls[APPEX_DUMP_CONTROL_COUNT];
} APPEX_VMCS_DUMP_RESULT;
typedef APPEX_VMCS_DUMP_RESULT *PAPPEX_VMCS_DUMP_RESULT;

// Fase 4.5E: Resultado do primeiro VMLAUNCH
typedef struct _APPEX_VMLAUNCH_RESULT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT64  VmlaunchStatus;       // 0=VMLAUNCH ok, !=0=VMLAUNCH failed
    UINT64  VmExitReason;         // VM_EXIT_REASON (se VMLAUNCH succeeded)
    UINT64  ExitQualification;    // EXIT_QUALIFICATION
    UINT64  VmExitInstructionLen; // VM_EXIT_INSTRUCTION_LEN
    UINT64  GuestRipBefore;       // GUEST_RIP antes do VMLAUNCH
    UINT64  GuestRipAfter;        // GUEST_RIP apos VMEXIT
    UINT64  GuestRspBefore;       // GUEST_RSP antes do VMLAUNCH
    UINT64  GuestRspAfter;        // GUEST_RSP apos VMEXIT
    UINT64  SafeGuestRflags;
    UINT32  DidVmlaunchEnter;
    UINT32  SafeExitSeen;
    UINT64  SafeExitReason;
    UINT64  SafeExitQualification;
    UINT64  SafeInstructionLen;
    UINT64  SafeGuestRip;
    UINT64  SafeGuestRsp;
    UINT64  VmxoffStatus;
    UINT32  Reserved;
    APPEX_STAGE0_BREADCRUMBS Stage0Breadcrumbs;
    UINT64  SavedCr8;
    UINT64  Cr8BeforeReturn;
    UINT64  Cr8AfterRestore;
    UINT64  CurrentCr8InC;
    UINT64  SavedRflags;
    UINT64  RflagsBeforeRestore;
    UINT64  RflagsAfterRestore;
    UINT64  Cr8GuardFixed;
    UINT64  Stage1ExitReason;
    UINT64  Stage1ExitQualification;
    UINT64  Stage1InstructionLen;
    UINT64  Stage1GuestRip;
    UINT64  Stage1GuestRsp;
    UINT64  VmreadStatusExitReason;
    UINT64  VmreadStatusInstructionLen;
    UINT64  VmreadStatusExitQualification;
    UINT64  VmreadStatusGuestRip;
    UINT64  VmreadStatusGuestRsp;
    UINT64  Stage2ExitReason;
    UINT64  Stage2ExitReasonBasic;
    UINT64  Stage2InstructionLen;
    UINT64  Stage2GuestRipBefore;
    UINT64  Stage2GuestRipExpected;
    UINT64  Stage2GuestRipAfterVmwrite;
    UINT64  VmreadStatusGuestRipBefore;
    UINT64  VmwriteStatusGuestRip;
    UINT64  VmreadStatusGuestRipAfter;
} APPEX_VMLAUNCH_RESULT;
typedef APPEX_VMLAUNCH_RESULT *PAPPEX_VMLAUNCH_RESULT;

// Fase 4.5G: Stage0 CPUID smoke-test result
typedef struct _APPEX_VMLAUNCH_STAGE0_RESULT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT64  VmlaunchStatus;         // 0=VMLAUNCH ok, !=0=VMfail
    UINT64  DidVmlaunchEnter;       // 1 se o guest executou
    UINT64  SafeStageMarker;        // g_SafeStageMarker (deve ser 0xE1000001)
    UINT64  SafeStageVmxoffStatus;  // g_SafeStageVmxoffStatus (deve ser 0)
    UINT64  GuestRipBefore;
    UINT64  GuestRspBefore;
    UINT32  Reserved;
} APPEX_VMLAUNCH_STAGE0_RESULT;
typedef APPEX_VMLAUNCH_STAGE0_RESULT *PAPPEX_VMLAUNCH_STAGE0_RESULT;

// Fase 4.5D: Guest code + stack regions em pool nao paginavel
typedef struct _APPEX_GUEST_REGION_STATE {
    UINT64  GuestCodeBase;
    UINT64  GuestCodeRip;
    UINT64  GuestStackBase;
    UINT64  GuestStackTop;
    UINT32  CodeSize;
    UINT32  StackSize;
    NTSTATUS Status;
} APPEX_GUEST_REGION_STATE;
typedef APPEX_GUEST_REGION_STATE *PAPPEX_GUEST_REGION_STATE;

// Fase 4.6C: public no-launch vCPU/core state snapshot.
#define APPEX_MAX_VCPU_SNAPSHOTS 64U

typedef struct _APPEX_VCPU_SNAPSHOT {
    UINT32  CpuIndex;
    UINT32  Reserved0;
    UINT32  VmxOn;
    UINT32  VmcsLoaded;
    UINT32  Launched;
    UINT32  Reserved1;
    UINT64  VmxonRegionVa;
    UINT64  VmxonRegionPa;
    UINT64  VmcsRegionVa;
    UINT64  VmcsRegionPa;
    UINT64  HostStackVa;
    UINT64  HostStackSize;
    UINT64  HostRsp;
    UINT64  HostRip;
    UINT64  GuestRip;
    UINT64  GuestRsp;
    UINT64  LastExitReason;
    UINT64  LastVmInstructionError;
} APPEX_VCPU_SNAPSHOT;
typedef APPEX_VCPU_SNAPSHOT *PAPPEX_VCPU_SNAPSHOT;

typedef struct _APPEX_VCPU_QUERY_STATE {
    NTSTATUS DriverStatus;
    UINT32  CpuCount;
    UINT32  VcpuStructSize;
    UINT32  VmxCoreInitialized;
    UINT32  AnyVmxOn;
    UINT32  AnyLaunched;
    UINT32  SnapshotCount;
    UINT64  Reserved0;
    APPEX_VCPU_SNAPSHOT Snapshots[APPEX_MAX_VCPU_SNAPSHOTS];
} APPEX_VCPU_QUERY_STATE;
typedef APPEX_VCPU_QUERY_STATE *PAPPEX_VCPU_QUERY_STATE;

// Fase 4.5B: Host stack state
typedef struct _APPEX_HOST_STACK_STATE {
    UINT64  StackBase;
    UINT64  StackTop;
    UINT32  StackSize;
    NTSTATUS Status;
} APPEX_HOST_STACK_STATE;
typedef APPEX_HOST_STACK_STATE *PAPPEX_HOST_STACK_STATE;

// Fase 4.6D: VMCS build plan — computed no-launch plan for VMCS fields.
typedef struct _APPEX_VMCS_BUILD_PLAN {
    // Control fields
    UINT64  PinBasedControls;
    UINT64  PrimaryProcessorControls;
    UINT64  SecondaryProcessorControls;
    UINT64  VmExitControls;
    UINT64  VmEntryControls;
    UINT64  ExceptionBitmap;

    // Host state
    UINT64  HostCr0;
    UINT64  HostCr3;
    UINT64  HostCr4;
    UINT64  HostRsp;
    UINT64  HostRip;
    UINT64  HostFsBase;
    UINT64  HostGsBase;
    UINT64  HostTrBase;
    UINT64  HostGdtrBase;
    UINT64  HostIdtrBase;
    UINT64  HostEfer;
    USHORT  HostCsSelector;
    USHORT  HostSsSelector;
    USHORT  HostDsSelector;
    USHORT  HostEsSelector;
    USHORT  HostFsSelector;
    USHORT  HostGsSelector;
    USHORT  HostTrSelector;
    USHORT  Reserved0;

    // Guest state
    UINT64  GuestCr0;
    UINT64  GuestCr3;
    UINT64  GuestCr4;
    UINT64  GuestRip;
    UINT64  GuestRsp;
    UINT64  GuestRflags;
    UINT64  GuestEfer;
    UINT64  GuestDr7;
    UINT64  GuestIa32Debugctl;
    UINT64  GuestIa32Pat;
    UINT64  GuestCodePa;
    UINT64  GuestCodeBytes;

    // Validation masks
    UINT64  ValidationMask;
    UINT64  FailureMask;

    // Flags
    UINT32  HostStatePass;
    UINT32  GuestStatePass;
    UINT32  ControlsPass;
    UINT32  GuestCodeExecutablePass;
    UINT32  NoLaunchExecuted;
    UINT32  AvailableProcessorCount;
    UINT32  TargetProcessor;
    UINT32  Reserved1;

    // CR fixed masks
    UINT64  FixedCr0Must1;
    UINT64  FixedCr0Allowed1;
    UINT64  FixedCr4Must1;
    UINT64  FixedCr4Allowed1;
} APPEX_VMCS_BUILD_PLAN;
typedef APPEX_VMCS_BUILD_PLAN *PAPPEX_VMCS_BUILD_PLAN;

typedef struct _APPEX_VMCS_PLAN_QUERY {
    NTSTATUS DriverStatus;
    UINT32   VmInstructionError;
    UINT32   Reserved0;
    APPEX_VMCS_BUILD_PLAN Plan;
} APPEX_VMCS_PLAN_QUERY;
typedef APPEX_VMCS_PLAN_QUERY *PAPPEX_VMCS_PLAN_QUERY;

// Fase 4.6F: clean Stage0 dry-run pre-launch validation result.
// Executa validação completa do estado sem VMLAUNCH, VMRESUME ou runtime.
typedef struct _APPEX_STAGE0_CLEAN_DRY_RUN_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 Flags;
    UINT64 ValidationMask;
    UINT64 FailureMask;

    UINT64 VcpuCount;
    UINT64 TargetCpu;
    UINT64 VmxCoreInitialized;

    UINT64 HostStackVa;
    UINT64 HostStackSize;
    UINT64 GuestCodeVa;
    UINT64 GuestCodePa;

    UINT64 VmcsPlanControlsPass;
    UINT64 VmcsPlanHostStatePass;
    UINT64 VmcsPlanGuestStatePass;
    UINT64 VmcsPlanFailureMask;

    UINT64 VmexitContextSize;
    UINT64 VmexitStubVa;
    UINT64 LaunchEnterStubVa;
    UINT64 LaunchReturnStubVa;

    UINT64 WouldExecuteVmxon;
    UINT64 WouldExecuteVmlaunch;
    UINT64 RuntimeExecuted;
} APPEX_STAGE0_CLEAN_DRY_RUN_RESULT;
typedef APPEX_STAGE0_CLEAN_DRY_RUN_RESULT *PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT;

#define APPEX_STAGE0_DRY_RUN_FLAG_VCPU_READY             0x00000001ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_VMCS_PLAN_READY        0x00000002ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_VMEXIT_PATH_READY      0x00000004ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_HOST_STACK_READY       0x00000008ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_GUEST_CODE_READY       0x00000010ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_LEGACY_BLOCKED         0x00000020ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_NO_LAUNCH_EXECUTED     0x00000040ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_WOULD_EXECUTE_VMXON    0x00000080ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_WOULD_EXECUTE_VMLAUNCH 0x00000100ULL
#define APPEX_STAGE0_DRY_RUN_FLAG_DRY_RUN_PASS           0x00000200ULL

// Fase 4.6G: AEHD import model query result
// Adapted from: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e, License: GPL v2
typedef struct _APPEX_AEHD_IMPORT_QUERY {
    UINT32 Size;
    UINT32 Version;
    UINT64 Flags;
    UINT64 AehdMaxVcpus;
    UINT64 AehdMaxMemorySlots;
    UINT64 AehdMaxVcpuId;
    UINT64 AehdMemSlotGranularity;
    UINT64 AppexVcpuCount;
    UINT64 AppexMaxProcessors;
    UINT64 AppexMemSlotCount;
    UINT64 VmModelExists;
    UINT64 VcpuModelExists;
    UINT64 MemorySlotModelExists;
    UINT64 RunModelExists;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmlaunchExecuted;
    CHAR   ReferenceCommit[64];
    CHAR   License[32];
} APPEX_AEHD_IMPORT_QUERY;
typedef APPEX_AEHD_IMPORT_QUERY *PAPPEX_AEHD_IMPORT_QUERY;

#define APPEX_AEHD_IMPORT_FLAG_VM_MODEL_READY        0x00000001ULL
#define APPEX_AEHD_IMPORT_FLAG_VCPU_MODEL_READY       0x00000002ULL
#define APPEX_AEHD_IMPORT_FLAG_MEM_SLOT_MODEL_READY   0x00000004ULL
#define APPEX_AEHD_IMPORT_FLAG_RUN_MODEL_READY        0x00000008ULL
#define APPEX_AEHD_IMPORT_FLAG_NO_RUNTIME_EXECUTED    0x00000010ULL
#define APPEX_AEHD_IMPORT_FLAG_NO_VMXON_EXECUTED      0x00000020ULL
#define APPEX_AEHD_IMPORT_FLAG_NO_VMLAUNCH_EXECUTED   0x00000040ULL
#define APPEX_AEHD_IMPORT_FLAG_APPEX_IS_PRIMARY       0x00000080ULL
#define APPEX_AEHD_IMPORT_FLAG_ATTRIBUTION_PRESERVED  0x00000100ULL

// Fase 4.6H: CPUID + MSR model query (AEHD-inspired, APPEX-native)
// Reference: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e, License: GPL v2 (inspiration only)
typedef struct _APPEX_CPUID_MSR_QUERY {
    UINT32 Size;
    UINT32 Version;
    UINT64 Flags;
    UINT32 CpuidLeafCount;
    UINT32 CpuidFeaturePolicyVersion;
    UINT32 CpuidFeatureWordCount;
    UINT32 MsrModelCount;
    UINT32 MsrPassThroughCount;
    UINT32 MsrInterceptCount;
    UINT32 MsrBitmapPlanReady;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmlaunchExecuted;
    CHAR   ReferenceCommit[64];
    CHAR   License[32];
    CHAR   Origin[80];
} APPEX_CPUID_MSR_QUERY;
typedef APPEX_CPUID_MSR_QUERY *PAPPEX_CPUID_MSR_QUERY;

#define APPEX_CPUID_MSR_FLAG_AEHD_INSPIRED_CPUID_MODEL   0x00000001ULL
#define APPEX_CPUID_MSR_FLAG_AEHD_INSPIRED_MSR_MODEL     0x00000002ULL
#define APPEX_CPUID_MSR_FLAG_MSR_BITMAP_PLAN_READY       0x00000004ULL
#define APPEX_CPUID_MSR_FLAG_NO_RUNTIME_EXECUTED         0x00000008ULL
#define APPEX_CPUID_MSR_FLAG_NO_VMXON_EXECUTED           0x00000010ULL
#define APPEX_CPUID_MSR_FLAG_NO_VMLAUNCH_EXECUTED        0x00000020ULL
#define APPEX_CPUID_MSR_FLAG_APPEX_IS_PRIMARY            0x00000040ULL
#define APPEX_CPUID_MSR_FLAG_ATTRIBUTION_PRESERVED       0x00000080ULL
#define APPEX_CPUID_MSR_FLAG_REIMPLEMENTED_NOT_COPIED    0x00000100ULL
#define APPEX_CPUID_MSR_FLAG_CPUID_MODEL_READY           0x00000200ULL
#define APPEX_CPUID_MSR_FLAG_MSR_MODEL_READY             0x00000400ULL

// Fase 4.6I: guest memory and EPT model query (AEHD-inspired, APPEX-native)
// Reference: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e, License: GPL v2 (inspiration only)
typedef struct _APPEX_GUEST_MEMORY_EPT_QUERY {
    UINT32 Size;
    UINT32 Version;
    UINT64 Flags;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmlaunchExecuted;
    UINT32 GuestMemorySlotCount;
    UINT32 GuestMemorySlotCapacity;
    UINT32 EptRegionCount;
    UINT32 EptPlanReady;
    UINT32 EptActive;
    UINT32 GuestMemoryModelReady;
    UINT64 TotalPlannedGuestMemory;
    UINT64 ValidationMask;
    UINT64 FailureMask;
    CHAR   ReferenceCommit[64];
    CHAR   License[32];
    CHAR   Origin[80];
} APPEX_GUEST_MEMORY_EPT_QUERY;
typedef APPEX_GUEST_MEMORY_EPT_QUERY *PAPPEX_GUEST_MEMORY_EPT_QUERY;

#define APPEX_GUEST_MEMORY_EPT_FLAG_NO_RUNTIME_EXECUTED      0x00000001ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_NO_VMXON_EXECUTED        0x00000002ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_NO_VMLAUNCH_EXECUTED     0x00000004ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_APPEX_IS_PRIMARY         0x00000008ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_ATTRIBUTION_PRESERVED    0x00000010ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_REIMPLEMENTED_NOT_COPIED 0x00000020ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_AEHD_INSPIRED_GUEST_MEM  0x00000040ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_AEHD_INSPIRED_EPT_MODEL  0x00000080ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_GUEST_MEMORY_MODEL_READY 0x00000100ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_EPT_PLAN_READY           0x00000200ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_EPT_ACTIVE               0x00000400ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_4KB_PAGE_SUPPORTED       0x00000800ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_2MB_PAGE_SUPPORTED       0x00001000ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_1GB_PAGE_SUPPORTED       0x00002000ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_AD_BITS_SUPPORTED        0x00004000ULL
#define APPEX_GUEST_MEMORY_EPT_FLAG_EXECUTE_ONLY_SUPPORTED   0x00008000ULL

// Fase 4.6J: EPT page table builder dry-run (AEHD-inspired, APPEX-native)
// No VMXON, VMLAUNCH, VMRESUME, or INVEPT executed.
typedef struct _APPEX_EPT_BUILD_DRY_RUN {
    UINT32 Size;
    UINT32 Version;
    UINT64 Flags;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmlaunchExecuted;
    UINT64 InveptExecuted;
    UINT64 EptpLoadedInVmcs;
    UINT64 EptTablesAllocated;
    UINT64 EptTablesFreed;
    UINT64 EptBuildPass;
    UINT64 EptValidatePass;
    UINT64 EptTableCount;
    UINT64 MappedPages;
    UINT64 MappedBytes;
    UINT64 Pml4Pa;
    UINT64 Eptp;
    UINT64 FailureMask;
    CHAR   ReferenceCommit[64];
    CHAR   License[32];
    CHAR   Origin[80];
} APPEX_EPT_BUILD_DRY_RUN;
typedef APPEX_EPT_BUILD_DRY_RUN *PAPPEX_EPT_BUILD_DRY_RUN;

#define APPEX_EPT_BUILD_FLAG_NO_RUNTIME_EXECUTED      0x00000001ULL
#define APPEX_EPT_BUILD_FLAG_NO_VMXON_EXECUTED        0x00000002ULL
#define APPEX_EPT_BUILD_FLAG_NO_VMLAUNCH_EXECUTED     0x00000004ULL
#define APPEX_EPT_BUILD_FLAG_NO_INVEPT_EXECUTED        0x00000008ULL
#define APPEX_EPT_BUILD_FLAG_EPTP_NOT_LOADED           0x00000010ULL
#define APPEX_EPT_BUILD_FLAG_EPT_BUILDER_READY         0x00000020ULL
#define APPEX_EPT_BUILD_FLAG_EPT_IDENTITY_MAP_BUILT    0x00000040ULL
#define APPEX_EPT_BUILD_FLAG_EPT_VALIDATED              0x00000080ULL
#define APPEX_EPT_BUILD_FLAG_EPT_FREED_AFTER_TEST       0x00000100ULL
#define APPEX_EPT_BUILD_FLAG_REIMPLEMENTED_NOT_COPIED   0x00000200ULL
#define APPEX_EPT_BUILD_FLAG_APPEX_IS_PRIMARY           0x00000400ULL
#define APPEX_EPT_BUILD_FLAG_ATTRIBUTION_PRESERVED      0x00000800ULL

// Fase 4.7A: VMXON smoke test result structure.
typedef struct _APPEX_VMXON_SMOKE_TEST_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 InveptExecuted;

    UINT64 TargetCpu;
    UINT64 Cr4Original;
    UINT64 Cr4WithVmxe;
    UINT64 Cr4Restored;
    UINT64 Ia32VmxBasic;
    UINT64 VmxRevisionId;

    UINT64 VmxonRegionVa;
    UINT64 VmxonRegionPa;
    UINT64 VmxonStatus;

    UINT64 AnyVmxOnAfter;
    UINT64 AnyLaunchedAfter;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_VMXON_SMOKE_TEST_RESULT;
typedef APPEX_VMXON_SMOKE_TEST_RESULT *PAPPEX_VMXON_SMOKE_TEST_RESULT;

#define APPEX_VMXON_SMOKE_FAIL_CR4_INVALID         0x00000001ULL
#define APPEX_VMXON_SMOKE_FAIL_SET_VMXE            0x00000002ULL
#define APPEX_VMXON_SMOKE_FAIL_ALLOCATE            0x00000004ULL
#define APPEX_VMXON_SMOKE_FAIL_PA_INVALID          0x00000008ULL
#define APPEX_VMXON_SMOKE_FAIL_REVISION_ID         0x00000010ULL
#define APPEX_VMXON_SMOKE_FAIL_VMXON_FAILED        0x00000020ULL
#define APPEX_VMXON_SMOKE_FAIL_VMXOFF_FAILED       0x00000040ULL
#define APPEX_VMXON_SMOKE_FAIL_CR4_NOT_RESTORED    0x00000080ULL
#define APPEX_VMXON_SMOKE_FAIL_VMXON_AFTER         0x00000100ULL
#define APPEX_VMXON_SMOKE_FAIL_LAUNCHED_AFTER      0x00000200ULL
#define APPEX_VMXON_SMOKE_FAIL_ACCIDENTAL_LAUNCH   0x00000400ULL
#define APPEX_VMXON_SMOKE_FAIL_EXCEPTION           0x00000800ULL

#define APPEX_VMXON_SMOKE_FLAG_NO_RUNTIME          0x00000001ULL
#define APPEX_VMXON_SMOKE_FLAG_NO_LAUNCH           0x00000002ULL
#define APPEX_VMXON_SMOKE_FLAG_NO_RESUME           0x00000004ULL
#define APPEX_VMXON_SMOKE_FLAG_NO_INVEPT           0x00000008ULL
#define APPEX_VMXON_SMOKE_FLAG_VMXON_PASS          0x00000010ULL

// Fase 4.7B: VMCS smoke test result
typedef struct _APPEX_VMCS_SMOKE_TEST_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 InveptExecuted;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 VmwriteExecuted;
    UINT64 VmwriteSucceeded;
    UINT64 VmreadExecuted;
    UINT64 VmreadSucceeded;
    UINT64 FinalVmclearExecuted;
    UINT64 FinalVmclearSucceeded;

    UINT64 TargetCpu;
    UINT64 Cr4Original;
    UINT64 Cr4WithVmxe;
    UINT64 Cr4Restored;
    UINT64 Ia32VmxBasic;
    UINT64 VmcsRevisionId;

    UINT64 VmxonRegionPa;
    UINT64 VmcsRegionPa;
    UINT64 VmInstructionError;

    UINT64 TestField;
    UINT64 TestValueWritten;
    UINT64 TestValueRead;

    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_VMCS_SMOKE_TEST_RESULT;
typedef APPEX_VMCS_SMOKE_TEST_RESULT *PAPPEX_VMCS_SMOKE_TEST_RESULT;

#define APPEX_VMCS_SMOKE_FAIL_SET_VMXE            0x00000001ULL
#define APPEX_VMCS_SMOKE_FAIL_ALLOCATE_VMXON      0x00000002ULL
#define APPEX_VMCS_SMOKE_FAIL_ALLOCATE_VMCS       0x00000004ULL
#define APPEX_VMCS_SMOKE_FAIL_PA_INVALID          0x00000008ULL
#define APPEX_VMCS_SMOKE_FAIL_VMXON_FAILED        0x00000010ULL
#define APPEX_VMCS_SMOKE_FAIL_INITIAL_VMCLEAR     0x00000020ULL
#define APPEX_VMCS_SMOKE_FAIL_VMPTRLD             0x00000040ULL
#define APPEX_VMCS_SMOKE_FAIL_VMWRITE             0x00000080ULL
#define APPEX_VMCS_SMOKE_FAIL_VMREAD              0x00000100ULL
#define APPEX_VMCS_SMOKE_FAIL_VALUE_MISMATCH      0x00000200ULL
#define APPEX_VMCS_SMOKE_FAIL_FINAL_VMCLEAR       0x00000400ULL
#define APPEX_VMCS_SMOKE_FAIL_VMXOFF              0x00000800ULL
#define APPEX_VMCS_SMOKE_FAIL_CR4_NOT_RESTORED    0x00001000ULL
#define APPEX_VMCS_SMOKE_FAIL_VMXON_AFTER         0x00002000ULL
#define APPEX_VMCS_SMOKE_FAIL_VMCS_LOADED_AFTER   0x00004000ULL
#define APPEX_VMCS_SMOKE_FAIL_ACCIDENTAL_LAUNCH   0x00008000ULL
#define APPEX_VMCS_SMOKE_FAIL_EXCEPTION           0x00010000ULL

#define APPEX_VMCS_SMOKE_FLAG_NO_RUNTIME          0x00000001ULL
#define APPEX_VMCS_SMOKE_FLAG_NO_LAUNCH           0x00000002ULL
#define APPEX_VMCS_SMOKE_FLAG_NO_RESUME           0x00000004ULL
#define APPEX_VMCS_SMOKE_FLAG_NO_INVEPT           0x00000008ULL
#define APPEX_VMCS_SMOKE_FLAG_VMCS_PASS           0x00000010ULL

// Fase 4.7C: full VMCS setup smoke test result
typedef struct _APPEX_FULL_VMCS_SETUP_SMOKE_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 InveptExecuted;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 FinalVmclearExecuted;
    UINT64 FinalVmclearSucceeded;

    UINT64 VmwriteCount;
    UINT64 VmwriteSucceededCount;
    UINT64 VmreadCount;
    UINT64 VmreadSucceededCount;

    UINT64 FullControlsWritten;
    UINT64 FullHostStateWritten;
    UINT64 FullGuestStateWritten;
    UINT64 FullControlsValidated;
    UINT64 FullHostStateValidated;
    UINT64 FullGuestStateValidated;

    UINT64 TargetCpu;
    UINT64 Cr4Original;
    UINT64 Cr4WithVmxe;
    UINT64 Cr4Restored;
    UINT64 Ia32VmxBasic;
    UINT64 VmcsRevisionId;
    UINT64 VmxonRegionPa;
    UINT64 VmcsRegionPa;
    UINT64 VmInstructionError;

    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_FULL_VMCS_SETUP_SMOKE_RESULT;
typedef APPEX_FULL_VMCS_SETUP_SMOKE_RESULT *PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT;

#define APPEX_FULL_VMCS_SMOKE_FAIL_VMXON              0x00000001ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMCLEAR            0x00000002ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMPTRLD            0x00000004ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMWRITE_CTRL       0x00000008ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMWRITE_HOST       0x00000010ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMWRITE_GUEST      0x00000020ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMREAD_CTRL        0x00000040ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMREAD_HOST        0x00000080ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMREAD_GUEST       0x00000100ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VALUE_MISMATCH     0x00000200ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMERROR            0x00000400ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_FINAL_VMCLEAR      0x00000800ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMXOFF             0x00001000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_CR4_NOT_RESTORED   0x00002000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_RESIDUAL_VMXON     0x00004000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_RESIDUAL_VMCS      0x00008000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_RESIDUAL_LAUNCHED  0x00010000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMXON_ALLOC        0x00020000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_VMCS_ALLOC         0x00040000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_PA_INVALID         0x00080000ULL
#define APPEX_FULL_VMCS_SMOKE_FAIL_EXCEPTION          0x00100000ULL

#define APPEX_FULL_VMCS_SMOKE_FLAG_NO_RUNTIME          0x00000001ULL
#define APPEX_FULL_VMCS_SMOKE_FLAG_NO_LAUNCH           0x00000002ULL
#define APPEX_FULL_VMCS_SMOKE_FLAG_NO_RESUME           0x00000004ULL
#define APPEX_FULL_VMCS_SMOKE_FLAG_NO_INVEPT           0x00000008ULL
#define APPEX_FULL_VMCS_SMOKE_FLAG_FULL_SETUP_PASS     0x00000010ULL

// Fase 4.7D: EPTP/INVEPT smoke test result
typedef struct _APPEX_EPTP_INVEPT_SMOKE_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 FinalVmclearExecuted;
    UINT64 FinalVmclearSucceeded;
    UINT64 EptpWritten;
    UINT64 EptpReadback;
    UINT64 InveptExecuted;
    UINT64 InveptSucceeded;

    UINT64 EptSupported;
    UINT64 InveptSupported;
    UINT64 Ia32VmxEptVpidCap;
    UINT64 VmcsRevisionId;
    UINT64 VmxonRegionPa;
    UINT64 VmcsRegionPa;
    UINT64 EptpValue;
    UINT64 TargetCpu;
    UINT64 Cr4Original;
    UINT64 Cr4WithVmxe;
    UINT64 Cr4Restored;
    UINT64 VmInstructionError;

    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_EPTP_INVEPT_SMOKE_RESULT;
typedef APPEX_EPTP_INVEPT_SMOKE_RESULT *PAPPEX_EPTP_INVEPT_SMOKE_RESULT;

#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXON              0x00000001ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMCLEAR            0x00000002ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMPTRLD            0x00000004ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_VMWRITE       0x00000008ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_VMREAD        0x00000010ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_MISMATCH      0x00000020ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_INVEPT             0x00000040ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_FINAL_VMCLEAR      0x00000080ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXOFF             0x00000100ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_CR4_NOT_RESTORED   0x00000200ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_RESIDUAL_VMXON     0x00000400ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_RESIDUAL_VMCS      0x00000800ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMERROR            0x00001000ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXON_ALLOC        0x00002000ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_VMCS_ALLOC         0x00004000ULL
#define APPEX_EPTP_INVEPT_SMOKE_FAIL_EXCEPTION          0x00008000ULL

#define APPEX_EPTP_INVEPT_SMOKE_FLAG_NO_RUNTIME         0x00000001ULL
#define APPEX_EPTP_INVEPT_SMOKE_FLAG_NO_LAUNCH          0x00000002ULL
#define APPEX_EPTP_INVEPT_SMOKE_FLAG_EPTP_LOAD_PASS     0x00000004ULL
#define APPEX_EPTP_INVEPT_SMOKE_FLAG_INVEPT_PASS        0x00000008ULL

// Fase 4.7E: Final pre-launch VMCS with EPT enabled result
typedef struct _APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 RuntimeExecuted;             // Must be 0
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 FinalVmclearExecuted;
    UINT64 FinalVmclearSucceeded;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 FullVmcsWritten;
    UINT64 FullVmcsValidated;
    UINT64 EptSupported;
    UINT64 EptEnabledInControls;
    UINT64 ActivateSecondaryControls;
    UINT64 EptpWritten;
    UINT64 EptpReadback;
    UINT64 EptpValue;
    UINT64 GuestBackingAllocated;
    UINT64 GuestCodePrepared;
    UINT64 GuestRip;
    UINT64 GuestPhysicalAddress;        // GPA
    UINT64 GuestHostBackingPa;          // HPA of backing page
    UINT64 EptMapsGuestCode;            // EPT GPA->backing HPA verified
    UINT64 GuestCodeIsNotEptTable;      // backing != any EPT table page
    UINT64 VmwriteCount;
    UINT64 VmreadCount;
    UINT64 VmInstructionError;
    UINT64 VmlaunchExecuted;            // Must be 0
    UINT64 VmresumeExecuted;            // Must be 0
    UINT64 TargetCpu;
    UINT64 Cr4Original;
    UINT64 Cr4WithVmxe;
    UINT64 Cr4Restored;
    UINT64 VmcsRevisionId;
    UINT64 VmxonRegionPa;
    UINT64 VmcsRegionPa;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT;
typedef APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT *PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT;

#define APPEX_PRELAUNCH_FAIL_VMXON              0x00000001ULL
#define APPEX_PRELAUNCH_FAIL_VMCLEAR            0x00000002ULL
#define APPEX_PRELAUNCH_FAIL_VMPTRLD            0x00000004ULL
#define APPEX_PRELAUNCH_FAIL_VMWRITE_CTRL       0x00000008ULL
#define APPEX_PRELAUNCH_FAIL_VMWRITE_HOST       0x00000010ULL
#define APPEX_PRELAUNCH_FAIL_VMWRITE_GUEST      0x00000020ULL
#define APPEX_PRELAUNCH_FAIL_VMREAD_CTRL        0x00000040ULL
#define APPEX_PRELAUNCH_FAIL_VMREAD_HOST        0x00000080ULL
#define APPEX_PRELAUNCH_FAIL_VMREAD_GUEST       0x00000100ULL
#define APPEX_PRELAUNCH_FAIL_VALUE_MISMATCH     0x00000200ULL
#define APPEX_PRELAUNCH_FAIL_EPTP_VMWRITE       0x00000400ULL
#define APPEX_PRELAUNCH_FAIL_EPTP_VMREAD        0x00000800ULL
#define APPEX_PRELAUNCH_FAIL_EPTP_MISMATCH      0x00001000ULL
#define APPEX_PRELAUNCH_FAIL_EPT_ALLOC          0x00002000ULL
#define APPEX_PRELAUNCH_FAIL_GUEST_BACKING      0x00004000ULL
#define APPEX_PRELAUNCH_FAIL_GUEST_CODE         0x00008000ULL
#define APPEX_PRELAUNCH_FAIL_VMERROR            0x00010000ULL
#define APPEX_PRELAUNCH_FAIL_FINAL_VMCLEAR      0x00020000ULL
#define APPEX_PRELAUNCH_FAIL_VMXOFF             0x00040000ULL
#define APPEX_PRELAUNCH_FAIL_CR4_NOT_RESTORED   0x00080000ULL
#define APPEX_PRELAUNCH_FAIL_RESIDUAL_VMXON     0x00100000ULL
#define APPEX_PRELAUNCH_FAIL_RESIDUAL_LAUNCHED  0x00200000ULL
#define APPEX_PRELAUNCH_FAIL_VMXON_ALLOC        0x00400000ULL
#define APPEX_PRELAUNCH_FAIL_VMCS_ALLOC         0x00800000ULL
#define APPEX_PRELAUNCH_FAIL_EXCEPTION          0x01000000ULL
#define APPEX_PRELAUNCH_FAIL_EPT_NOT_SUPPORTED  0x02000000ULL

#define APPEX_PRELAUNCH_FLAG_NO_RUNTIME          0x00000001ULL
#define APPEX_PRELAUNCH_FLAG_NO_LAUNCH           0x00000002ULL
#define APPEX_PRELAUNCH_FLAG_NO_RESUME           0x00000004ULL
#define APPEX_PRELAUNCH_FLAG_EPT_ENABLED         0x00000010ULL
#define APPEX_PRELAUNCH_FLAG_PRELAUNCH_PASS      0x00000020ULL

// Fase 4.8A: First clean VMLAUNCH CPUID exit result
typedef struct _APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 TargetCpu;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 FullVmcsWritten;
    UINT64 FullVmcsValidated;
    UINT64 EptEnabledInControls;
    UINT64 Eptp;
    UINT64 GuestBackingPa;
    UINT64 GuestRip;
    UINT64 GuestCodeBytes;
    UINT64 GuestDr7;
    UINT64 GuestIa32Debugctl;
    UINT64 GuestIa32Pat;
    UINT64 GuestIa32Efer;
    UINT64 VmEntryControls;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 VmexitReached;
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRipAfterExit;
    UINT64 GuestRspAfterExit;
    UINT64 GuestRflagsAfterExit;
    UINT64 InstructionLength;
    UINT64 VmInstructionError;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 AnyVmxOnAfter;
    UINT64 AnyVmcsLoadedAfter;
    UINT64 AnyLaunchedAfter;
    UINT64 VmxonRegionPa;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT;
typedef APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT *PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT;

#define APPEX_FIRST_LAUNCH_FAIL_VMXON            0x00000001ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMCLEAR          0x00000002ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMPTRLD          0x00000004ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMCS_SETUP       0x00000008ULL
#define APPEX_FIRST_LAUNCH_FAIL_EPT_SETUP        0x00000010ULL
#define APPEX_FIRST_LAUNCH_FAIL_EPT_ALLOC        0x00000020ULL
#define APPEX_FIRST_LAUNCH_FAIL_HSTACK_ALLOC     0x00000040ULL
#define APPEX_FIRST_LAUNCH_FAIL_GUEST_BACKING    0x00000080ULL
#define APPEX_FIRST_LAUNCH_FAIL_HOST_RIP_INVALID 0x00000100ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMLAUNCH         0x00000200ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMERROR          0x00000400ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMEXIT_NOT_SEEN  0x00000800ULL
#define APPEX_FIRST_LAUNCH_FAIL_EXIT_REASON      0x00001000ULL
#define APPEX_FIRST_LAUNCH_FAIL_EXIT_NOT_CPUID   0x00002000ULL
#define APPEX_FIRST_LAUNCH_FAIL_INSLEN_INVALID   0x00004000ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMXOFF           0x00008000ULL
#define APPEX_FIRST_LAUNCH_FAIL_CR4_NOT_RESTORED 0x00010000ULL
#define APPEX_FIRST_LAUNCH_FAIL_RESIDUAL_VMXON   0x00020000ULL
#define APPEX_FIRST_LAUNCH_FAIL_RESIDUAL_VMCS    0x00040000ULL
#define APPEX_FIRST_LAUNCH_FAIL_RESIDUAL_LAUNCHED 0x00080000ULL
#define APPEX_FIRST_LAUNCH_FAIL_EXCEPTION        0x00100000ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMXON_ALLOC      0x00200000ULL
#define APPEX_FIRST_LAUNCH_FAIL_VMCS_ALLOC       0x00400000ULL

#define APPEX_FIRST_LAUNCH_FLAG_VMLAUNCH_OK      0x00000001ULL
#define APPEX_FIRST_LAUNCH_FLAG_VMEXIT_OK        0x00000002ULL
#define APPEX_FIRST_LAUNCH_FLAG_CPUID_EXIT       0x00000004ULL
#define APPEX_FIRST_LAUNCH_FLAG_NO_RESUME        0x00000008ULL
#define APPEX_FIRST_LAUNCH_FLAG_FIRST_LAUNCH_PASS 0x00000010ULL

// Fase 4.8A-DIAG: Guest state prelaunch audit (no-launch)
typedef struct _APPEX_48A_GUEST_STATE_AUDIT {
    UINT32 Size;
    UINT32 Version;

    // Written values vs readback values for every guest field
    UINT64 w_Cr0;     UINT64 r_Cr0;
    UINT64 w_Cr3;     UINT64 r_Cr3;
    UINT64 w_Cr4;     UINT64 r_Cr4;
    UINT64 w_Efer;    UINT64 r_Efer;
    UINT64 w_Rip;     UINT64 r_Rip;
    UINT64 w_Rsp;     UINT64 r_Rsp;
    UINT64 w_Rflags;  UINT64 r_Rflags;
    UINT64 w_Activity; UINT64 r_Activity;
    UINT64 w_IntState; UINT64 r_IntState;
    UINT64 w_PendingDbg; UINT64 r_PendingDbg;
    UINT64 GuestDr7Write; UINT64 GuestDr7Read;
    UINT64 GuestIa32DebugctlWrite; UINT64 GuestIa32DebugctlRead;
    UINT64 GuestIa32PatWrite; UINT64 GuestIa32PatRead;
    UINT64 GuestIa32EferWrite; UINT64 GuestIa32EferRead;
    UINT64 VmEntryControlsWrite; UINT64 VmEntryControlsRead;

    // Segment: CS
    UINT64 w_CsSel;   UINT64 r_CsSel;
    UINT64 w_CsBase;  UINT64 r_CsBase;
    UINT64 w_CsLimit; UINT64 r_CsLimit;
    UINT64 w_CsAr;    UINT64 r_CsAr;

    // Segment: SS
    UINT64 w_SsSel;   UINT64 r_SsSel;
    UINT64 w_SsBase;  UINT64 r_SsBase;
    UINT64 w_SsLimit; UINT64 r_SsLimit;
    UINT64 w_SsAr;    UINT64 r_SsAr;

    // Segment: DS
    UINT64 w_DsSel;   UINT64 r_DsSel;
    UINT64 w_DsBase;  UINT64 r_DsBase;
    UINT64 w_DsLimit; UINT64 r_DsLimit;
    UINT64 w_DsAr;    UINT64 r_DsAr;

    // Segment: ES
    UINT64 w_EsSel;   UINT64 r_EsSel;
    UINT64 w_EsBase;  UINT64 r_EsBase;
    UINT64 w_EsLimit; UINT64 r_EsLimit;
    UINT64 w_EsAr;    UINT64 r_EsAr;

    // Segment: FS
    UINT64 w_FsSel;   UINT64 r_FsSel;
    UINT64 w_FsBase;  UINT64 r_FsBase;
    UINT64 w_FsLimit; UINT64 r_FsLimit;
    UINT64 w_FsAr;    UINT64 r_FsAr;

    // Segment: GS
    UINT64 w_GsSel;   UINT64 r_GsSel;
    UINT64 w_GsBase;  UINT64 r_GsBase;
    UINT64 w_GsLimit; UINT64 r_GsLimit;
    UINT64 w_GsAr;    UINT64 r_GsAr;

    // Segment: TR
    UINT64 w_TrSel;   UINT64 r_TrSel;
    UINT64 w_TrBase;  UINT64 r_TrBase;
    UINT64 w_TrLimit; UINT64 r_TrLimit;
    UINT64 w_TrAr;    UINT64 r_TrAr;

    // Segment: LDTR
    UINT64 w_LdtrSel;   UINT64 r_LdtrSel;
    UINT64 w_LdtrBase;  UINT64 r_LdtrBase;
    UINT64 w_LdtrLimit; UINT64 r_LdtrLimit;
    UINT64 w_LdtrAr;    UINT64 r_LdtrAr;

    // Descriptor tables
    UINT64 w_GdtrBase;  UINT64 r_GdtrBase;
    UINT64 w_GdtrLimit; UINT64 r_GdtrLimit;
    UINT64 w_IdtrBase;  UINT64 r_IdtrBase;
    UINT64 w_IdtrLimit; UINT64 r_IdtrLimit;

    // SYSENTER
    UINT64 w_SysenterCs;   UINT64 r_SysenterCs;
    UINT64 w_SysenterEsp;  UINT64 r_SysenterEsp;
    UINT64 w_SysenterEip;  UINT64 r_SysenterEip;

    // Host state (written values for context)
    UINT64 hostCr0;
    UINT64 hostCr3;
    UINT64 hostCr4;
    UINT64 hostEfer;
    UINT64 hostRip;
    UINT64 hostRsp;
    USHORT hostCsSel;
    USHORT hostSsSel;
    USHORT hostDsSel;
    USHORT hostEsSel;
    USHORT hostFsSel;
    USHORT hostGsSel;
    USHORT hostTrSel;

    // Controls
    UINT64 pinCtls;
    UINT64 procCtls;
    UINT64 procCtls2;
    UINT64 exitCtls;
    UINT64 entryCtls;
    UINT64 exceptionBitmap;
    UINT64 linkPtr;

    // Config summary
    UINT64 eptEnabled;
    UINT64 eptp;
    UINT64 noLaunchExecuted;
    UINT64 vmInstructionError;
    UINT64 targetCpu;
    UINT64 failureMask;
    UINT64 flags;
    UINT64 guestCodePa;
    UINT64 guestCodeBytes;
    UINT64 GuestDr7Valid;
    UINT64 GuestDebugctlValid;
    UINT64 GuestPatValid;
    UINT64 GuestEferValid;
    UINT64 EntryControlsDependenciesValid;
    UINT64 EntryLoadDebugControls;
    UINT64 EntryLoadIa32Pat;
    UINT64 EntryLoadIa32Efer;
    UINT64 EntryIa32eModeGuest;
} APPEX_48A_GUEST_STATE_AUDIT;
typedef APPEX_48A_GUEST_STATE_AUDIT *PAPPEX_48A_GUEST_STATE_AUDIT;

// Fase 4.8C: open-source guided VMCS audit/launch result.
typedef struct _APPEX_48C_VMCS_SEGMENT {
    UINT64 Selector;
    UINT64 Base;
    UINT64 Limit;
    UINT64 AccessRights;
} APPEX_48C_VMCS_SEGMENT;
typedef APPEX_48C_VMCS_SEGMENT *PAPPEX_48C_VMCS_SEGMENT;

typedef struct _APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT {
    UINT32 Size;
    UINT32 Version;

    UINT64 TargetCpu;
    UINT64 NoLaunchExecuted;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 FullVmcsWritten;
    UINT64 FullVmcsValidated;
    UINT64 OpenSourceGuidedValidationPass;
    UINT64 SegmentValidationPass;
    UINT64 ControlsValidationPass;
    UINT64 EptTranslationPlanValid;
    UINT64 EptPointerEncodingValid;

    UINT64 PinBasedControls;
    UINT64 CpuBasedControls;
    UINT64 SecondaryControls;
    UINT64 ExitControls;
    UINT64 EntryControls;
    UINT64 ExceptionBitmap;
    UINT64 LinkPointer;
    UINT64 EptPointerEncoding;
    UINT64 Eptp;
    UINT64 EptpReadback;
    UINT64 EptEnabledInControls;
    UINT64 ActivateSecondaryControls;
    UINT64 CpuidExiting;
    UINT64 HltExiting;
    UINT64 VmEntryIa32eMode;
    UINT64 VmEntryLoadEfer;
    UINT64 VmExitHost64;
    UINT64 VmExitLoadEfer;

    UINT64 GuestCr0;
    UINT64 GuestCr3;
    UINT64 GuestCr4;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestRflags;
    UINT64 GuestIa32Efer;
    UINT64 GuestDr7;
    UINT64 GuestIa32Debugctl;
    UINT64 GuestIa32Pat;
    UINT64 GuestBackingPa;
    UINT64 GuestStackBackingPa;
    UINT64 GuestCodeBytes;
    UINT64 GuestPml4Gpa;
    UINT64 GuestPdptGpa;
    UINT64 GuestPdGpa;
    UINT64 GuestPtGpa;

    UINT64 HostCr0;
    UINT64 HostCr3;
    UINT64 HostCr4;
    UINT64 HostIa32Efer;
    UINT64 HostRsp;
    UINT64 HostRip;
    UINT64 HostFsBase;
    UINT64 HostGsBase;
    UINT64 HostTrBase;
    UINT64 HostGdtrBase;
    UINT64 HostIdtrBase;

    APPEX_48C_VMCS_SEGMENT GuestCs;
    APPEX_48C_VMCS_SEGMENT GuestSs;
    APPEX_48C_VMCS_SEGMENT GuestDs;
    APPEX_48C_VMCS_SEGMENT GuestEs;
    APPEX_48C_VMCS_SEGMENT GuestFs;
    APPEX_48C_VMCS_SEGMENT GuestGs;
    APPEX_48C_VMCS_SEGMENT GuestLdtr;
    APPEX_48C_VMCS_SEGMENT GuestTr;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 VmresumeExecuted;
    UINT64 VmexitReached;
    UINT64 ExitReason;
    UINT64 ExitReasonBasic;
    UINT64 ExitQualification;
    UINT64 InstructionLength;
    UINT64 GuestRipAfterExit;
    UINT64 GuestRspAfterExit;
    UINT64 GuestRflagsAfterExit;
    UINT64 VmInstructionError;
    UINT64 FirstLaunchVmreadStatus;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 AnyVmxOnAfter;
    UINT64 AnyVmcsLoadedAfter;
    UINT64 AnyLaunchedAfter;
    UINT64 VmxonRegionPa;
    UINT64 VmcsRegionPa;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT;
typedef APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT *PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT;

#define APPEX_48C_FAIL_VMXON                 0x00000001ULL
#define APPEX_48C_FAIL_VMCLEAR               0x00000002ULL
#define APPEX_48C_FAIL_VMPTRLD               0x00000004ULL
#define APPEX_48C_FAIL_VMCS_SETUP            0x00000008ULL
#define APPEX_48C_FAIL_ALLOC                 0x00000010ULL
#define APPEX_48C_FAIL_EPT_SETUP             0x00000020ULL
#define APPEX_48C_FAIL_SEGMENT_MODEL         0x00000040ULL
#define APPEX_48C_FAIL_CONTROL_MODEL         0x00000080ULL
#define APPEX_48C_FAIL_EPTP_ENCODING         0x00000100ULL
#define APPEX_48C_FAIL_VMREAD_VALIDATE       0x00000200ULL
#define APPEX_48C_FAIL_VMLAUNCH              0x00000400ULL
#define APPEX_48C_FAIL_VMERROR               0x00000800ULL
#define APPEX_48C_FAIL_VMEXIT_NOT_SEEN       0x00001000ULL
#define APPEX_48C_FAIL_EXIT_NOT_CPUID        0x00002000ULL
#define APPEX_48C_FAIL_INSLEN_INVALID        0x00004000ULL
#define APPEX_48C_FAIL_VMXOFF                0x00008000ULL
#define APPEX_48C_FAIL_CR4_NOT_RESTORED      0x00010000ULL
#define APPEX_48C_FAIL_EXCEPTION             0x00020000ULL

#define APPEX_48C_FLAG_NO_RESUME             0x00000001ULL
#define APPEX_48C_FLAG_AUDIT_PASS            0x00000002ULL
#define APPEX_48C_FLAG_VMLAUNCH_OK           0x00000004ULL
#define APPEX_48C_FLAG_VMEXIT_OK             0x00000008ULL
#define APPEX_48C_FLAG_CPUID_EXIT            0x00000010ULL
#define APPEX_48C_FLAG_FIRST_LAUNCH_PASS     0x00000020ULL

// Fase 4.8D: first controlled VMRESUME result.
typedef struct _APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 VmcsBuilt;
    UINT64 VmcsValidated;

    UINT64 PinBasedControls;
    UINT64 CpuBasedControls;
    UINT64 SecondaryControls;
    UINT64 ExitControls;
    UINT64 EntryControls;
    UINT64 Eptp;
    UINT64 EptpReadback;
    UINT64 GuestCr0;
    UINT64 GuestCr3;
    UINT64 GuestCr4;
    UINT64 GuestIa32Efer;
    UINT64 HostRip;
    UINT64 HostRsp;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 FirstVmexitReached;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitInstructionLength;
    UINT64 GuestRipBeforeAdvance;
    UINT64 GuestRipAfterAdvance;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadbackAfterWrite;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmreadGuestRipAfterWriteStatus;
    UINT64 VmwriteGuestRipStatus;

    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 VmresumeCount;
    UINT64 SecondVmexitReached;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 SecondExitInstructionLength;
    UINT64 FinalGuestRip;
    UINT64 FinalGuestRsp;
    UINT64 FinalGuestRflags;

    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 FinalVmclearExecuted;
    UINT64 FinalVmclearSucceeded;
    UINT64 FinalVmclearStatus;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 VmxoffStatus;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 AnyVmxOnAfter;
    UINT64 AnyVmcsLoadedAfter;
    UINT64 AnyLaunchedAfter;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT;
typedef APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT *PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT;

#define APPEX_48D_FAIL_VMXON                 0x00000001ULL
#define APPEX_48D_FAIL_VMCLEAR               0x00000002ULL
#define APPEX_48D_FAIL_VMPTRLD               0x00000004ULL
#define APPEX_48D_FAIL_VMCS_BUILD            0x00000008ULL
#define APPEX_48D_FAIL_VMLAUNCH              0x00000010ULL
#define APPEX_48D_FAIL_FIRST_EXIT            0x00000020ULL
#define APPEX_48D_FAIL_FIRST_NOT_CPUID       0x00000040ULL
#define APPEX_48D_FAIL_FIRST_INSLEN          0x00000080ULL
#define APPEX_48D_FAIL_RIP_ADVANCE           0x00000100ULL
#define APPEX_48D_FAIL_VMRESUME              0x00000200ULL
#define APPEX_48D_FAIL_SECOND_EXIT           0x00000400ULL
#define APPEX_48D_FAIL_SECOND_NOT_HLT        0x00000800ULL
#define APPEX_48D_FAIL_VMXOFF                0x00001000ULL
#define APPEX_48D_FAIL_CR4_NOT_RESTORED      0x00002000ULL
#define APPEX_48D_FAIL_EXCEPTION             0x00004000ULL
#define APPEX_48D_FAIL_TOO_MANY_RESUMES      0x00008000ULL
#define APPEX_48D_FAIL_FINAL_VMCLEAR         0x00010000ULL
#define APPEX_48D_FAIL_GUEST_RIP_VMWRITE     0x00020000ULL
#define APPEX_48D_FAIL_GUEST_RIP_READBACK    0x00040000ULL
#define APPEX_48D_FAIL_VMRESUME_SKIPPED_RIP  0x00080000ULL

#define APPEX_48D_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48D_FLAG_FIRST_CPUID_EXIT      0x00000002ULL
#define APPEX_48D_FLAG_RIP_ADVANCED          0x00000004ULL
#define APPEX_48D_FLAG_VMRESUME_OK           0x00000008ULL
#define APPEX_48D_FLAG_SECOND_HLT_EXIT       0x00000010ULL
#define APPEX_48D_FLAG_FINAL_PASS            0x00000020ULL

// Fase 4.8E: limited VMEXIT loop CPUID; CPUID; HLT.
typedef struct _APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 VmcsBuilt;
    UINT64 VmcsValidated;

    UINT64 GuestCodeBytes;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 ExitReason[4];
    UINT64 ExitReasonBasic[4];
    UINT64 ExitRipBeforeAdvance[4];
    UINT64 ExitInstructionLength[4];
    UINT64 ExitRipTarget[4];
    UINT64 ExitRipReadbackAfterWrite[4];
    UINT64 ExitRipReadbackMatchesTarget[4];
    UINT64 VmwriteGuestRipStatus[4];
    UINT64 VmreadGuestRipAfterWriteStatus[4];
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 FinalVmclearExecuted;
    UINT64 FinalVmclearSucceeded;
    UINT64 FinalVmclearStatus;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 VmxoffStatus;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 AnyVmxOnAfter;
    UINT64 AnyVmcsLoadedAfter;
    UINT64 AnyLaunchedAfter;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT;
typedef APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT *PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT;

#define APPEX_48E_FAIL_VMXON                 0x00000001ULL
#define APPEX_48E_FAIL_VMCLEAR               0x00000002ULL
#define APPEX_48E_FAIL_VMPTRLD               0x00000004ULL
#define APPEX_48E_FAIL_VMCS_BUILD            0x00000008ULL
#define APPEX_48E_FAIL_VMLAUNCH              0x00000010ULL
#define APPEX_48E_FAIL_EXIT_COUNT            0x00000020ULL
#define APPEX_48E_FAIL_EXIT0_NOT_CPUID       0x00000040ULL
#define APPEX_48E_FAIL_EXIT1_NOT_CPUID       0x00000080ULL
#define APPEX_48E_FAIL_EXIT2_NOT_HLT         0x00000100ULL
#define APPEX_48E_FAIL_INSTRUCTION_LENGTH    0x00000200ULL
#define APPEX_48E_FAIL_RIP_ADVANCE           0x00000400ULL
#define APPEX_48E_FAIL_GUEST_RIP_VMWRITE     0x00000800ULL
#define APPEX_48E_FAIL_GUEST_RIP_READBACK    0x00001000ULL
#define APPEX_48E_FAIL_VMRESUME              0x00002000ULL
#define APPEX_48E_FAIL_TOO_MANY_RESUMES      0x00004000ULL
#define APPEX_48E_FAIL_VMXOFF                0x00008000ULL
#define APPEX_48E_FAIL_FINAL_VMCLEAR         0x00010000ULL
#define APPEX_48E_FAIL_CR4_NOT_RESTORED      0x00020000ULL
#define APPEX_48E_FAIL_EXCEPTION             0x00040000ULL

#define APPEX_48E_FLAG_EXIT0_CPUID           0x00000001ULL
#define APPEX_48E_FLAG_EXIT1_CPUID           0x00000002ULL
#define APPEX_48E_FLAG_EXIT2_HLT             0x00000004ULL
#define APPEX_48E_FLAG_RIP_0_2_4             0x00000008ULL
#define APPEX_48E_FLAG_TWO_VMRESUMES         0x00000010ULL
#define APPEX_48E_FLAG_FINAL_PASS            0x00000020ULL

// Fase 4.8F: CPUID emulation basic result
typedef struct _APPEX_48F_CPUID_EMULATION_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmxonExecuted;
    UINT64 VmxonSucceeded;
    UINT64 VmclearExecuted;
    UINT64 VmclearSucceeded;
    UINT64 VmptrldExecuted;
    UINT64 VmptrldSucceeded;
    UINT64 VmcsBuilt;
    UINT64 VmcsValidated;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 FirstVmexitReached;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitInstructionLength;
    UINT64 CpuidInputEax;
    UINT64 CpuidInputEcx;
    UINT64 CpuidOutputEax;
    UINT64 CpuidOutputEbx;
    UINT64 CpuidOutputEcx;
    UINT64 CpuidOutputEdx;
    UINT64 GuestRipBeforeAdvance;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadbackAfterWrite;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 VmresumeCount;
    UINT64 SecondVmexitReached;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 SecondExitInstructionLength;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48F_CPUID_EMULATION_RESULT;
typedef APPEX_48F_CPUID_EMULATION_RESULT *PAPPEX_48F_CPUID_EMULATION_RESULT;

typedef struct _APPEX_48F_VMEXIT_CONTEXT {
    UINT64 Rax;
    UINT64 Rcx;
    UINT64 Rdx;
    UINT64 Rbx;
    UINT64 Rsp;
    UINT64 Rbp;
    UINT64 Rsi;
    UINT64 Rdi;
    UINT64 R8;
    UINT64 R9;
    UINT64 R10;
    UINT64 R11;
    UINT64 R12;
    UINT64 R13;
    UINT64 R14;
    UINT64 R15;
    UINT64 Rflags;
} APPEX_48F_VMEXIT_CONTEXT;
typedef APPEX_48F_VMEXIT_CONTEXT *PAPPEX_48F_VMEXIT_CONTEXT;

typedef struct _APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT {
    UINT32 Size;
    UINT32 Version;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 ContextSize;
    UINT64 OffsetRax;
    UINT64 OffsetRcx;
    UINT64 OffsetRdx;
    UINT64 OffsetRbx;
    UINT64 OffsetRsp;
    UINT64 OffsetRbp;
    UINT64 OffsetRsi;
    UINT64 OffsetRdi;
    UINT64 OffsetR8;
    UINT64 OffsetR9;
    UINT64 OffsetR10;
    UINT64 OffsetR11;
    UINT64 OffsetR12;
    UINT64 OffsetR13;
    UINT64 OffsetR14;
    UINT64 OffsetR15;
    UINT64 OffsetRflags;
    UINT64 StubAddress;
    UINT64 LaunchTrampolineAddress;
    UINT64 SavesAllGuestGprs;
    UINT64 RestoresGuestNonCpuidGprsBeforeVmresume;
    UINT64 UsesSeparateGuestContext;
    UINT64 CallsCFromStub;
    UINT64 ShadowSpaceRequired;
    UINT64 HostNonvolatileRestoredByTrampoline;
    UINT64 CleanupRestoresRspFromTrampoline;
    UINT64 CleanupRestoresCr8;
    UINT64 CleanupRestoresRflagsAndCld;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT;
typedef APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT *PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT;

#define APPEX_48F_CONTEXT_AUDIT_FAIL_SIZE             0x00000001ULL
#define APPEX_48F_CONTEXT_AUDIT_FAIL_OFFSETS          0x00000002ULL
#define APPEX_48F_CONTEXT_AUDIT_FAIL_NO_CONTEXT       0x00000004ULL
#define APPEX_48F_CONTEXT_AUDIT_FAIL_GPR_SAVE         0x00000008ULL
#define APPEX_48F_CONTEXT_AUDIT_FAIL_GPR_RESTORE      0x00000010ULL
#define APPEX_48F_CONTEXT_AUDIT_FAIL_CALLS_C          0x00000020ULL
#define APPEX_48F_CONTEXT_AUDIT_FAIL_CLEANUP_STATE    0x00000040ULL

#define APPEX_48F_CONTEXT_AUDIT_FLAG_PASS             0x00000001ULL
#define APPEX_48F_CONTEXT_AUDIT_FLAG_NO_RUNTIME       0x00000002ULL
#define APPEX_48F_CONTEXT_AUDIT_FLAG_CONTEXT_EXPLICIT 0x00000004ULL

#define APPEX_48F_FAIL_VMXON                 0x00000001ULL
#define APPEX_48F_FAIL_VMCLEAR               0x00000002ULL
#define APPEX_48F_FAIL_VMPTRLD               0x00000004ULL
#define APPEX_48F_FAIL_VMCS_BUILD            0x00000008ULL
#define APPEX_48F_FAIL_VMLAUNCH              0x00000010ULL
#define APPEX_48F_FAIL_FIRST_EXIT            0x00000020ULL
#define APPEX_48F_FAIL_FIRST_NOT_CPUID       0x00000040ULL
#define APPEX_48F_FAIL_FIRST_INSLEN          0x00000080ULL
#define APPEX_48F_FAIL_RIP_ADVANCE           0x00000100ULL
#define APPEX_48F_FAIL_GUEST_RIP_VMWRITE     0x00000200ULL
#define APPEX_48F_FAIL_GUEST_RIP_READBACK    0x00000400ULL
#define APPEX_48F_FAIL_VMRESUME              0x00000800ULL
#define APPEX_48F_FAIL_TOO_MANY_RESUMES      0x00001000ULL
#define APPEX_48F_FAIL_SECOND_EXIT           0x00002000ULL
#define APPEX_48F_FAIL_SECOND_NOT_HLT        0x00004000ULL
#define APPEX_48F_FAIL_VMXOFF                0x00008000ULL
#define APPEX_48F_FAIL_CR4_NOT_RESTORED      0x00010000ULL
#define APPEX_48F_FAIL_EXCEPTION             0x00020000ULL
#define APPEX_48F_FAIL_CPUID_OUTPUT          0x00040000ULL

#define APPEX_48F_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48F_FLAG_FIRST_CPUID_EXIT      0x00000002ULL
#define APPEX_48F_FLAG_RIP_ADVANCED          0x00000004ULL
#define APPEX_48F_FLAG_VMRESUME_OK           0x00000008ULL
#define APPEX_48F_FLAG_SECOND_HLT_EXIT       0x00000010ULL
#define APPEX_48F_FLAG_FINAL_PASS            0x00000020ULL

// Fase 4.8G: CPUID multi-leaf emulation result
#define APPEX_48G_MAX_EXITS 4

typedef struct _APPEX_48G_CPUID_MULTI_LEAF_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 CpuidExitCount;
    UINT64 VmresumeCount;

    UINT64 ExitReason[APPEX_48G_MAX_EXITS];
    UINT64 ExitReasonBasic[APPEX_48G_MAX_EXITS];
    UINT64 ExitRip[APPEX_48G_MAX_EXITS];
    UINT64 ExitInstructionLength[APPEX_48G_MAX_EXITS];
    UINT64 CpuidInputEax[APPEX_48G_MAX_EXITS];
    UINT64 CpuidInputEcx[APPEX_48G_MAX_EXITS];
    UINT64 CpuidOutputEax[APPEX_48G_MAX_EXITS];
    UINT64 CpuidOutputEbx[APPEX_48G_MAX_EXITS];
    UINT64 CpuidOutputEcx[APPEX_48G_MAX_EXITS];
    UINT64 CpuidOutputEdx[APPEX_48G_MAX_EXITS];
    UINT64 RipTarget[APPEX_48G_MAX_EXITS];
    UINT64 RipReadback[APPEX_48G_MAX_EXITS];
    UINT64 RipReadbackMatchesTarget[APPEX_48G_MAX_EXITS];

    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48G_CPUID_MULTI_LEAF_RESULT;
typedef APPEX_48G_CPUID_MULTI_LEAF_RESULT *PAPPEX_48G_CPUID_MULTI_LEAF_RESULT;

#define APPEX_48G_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48G_FAIL_EXIT_LIMIT            0x00000002ULL
#define APPEX_48G_FAIL_CPUID_EXIT            0x00000004ULL
#define APPEX_48G_FAIL_HLT_EXIT              0x00000008ULL
#define APPEX_48G_FAIL_RIP                   0x00000010ULL
#define APPEX_48G_FAIL_VMRESUME              0x00000020ULL
#define APPEX_48G_FAIL_TOO_MANY_RESUMES      0x00000040ULL
#define APPEX_48G_FAIL_CPUID_OUTPUT          0x00000080ULL
#define APPEX_48G_FAIL_VMXOFF                0x00000100ULL
#define APPEX_48G_FAIL_CR4                   0x00000200ULL
#define APPEX_48G_FAIL_EXCEPTION             0x00000400ULL

#define APPEX_48G_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48G_FLAG_TWO_CPUID             0x00000002ULL
#define APPEX_48G_FLAG_TWO_VMRESUME          0x00000004ULL
#define APPEX_48G_FLAG_HLT_EXIT              0x00000008ULL
#define APPEX_48G_FLAG_FINAL_PASS            0x00000010ULL

// Fase 4.8H: basic RDMSR emulation result
typedef struct _APPEX_48H_BASIC_RDMSR_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitInstructionLength;
    UINT64 MsrIndex;
    UINT64 MsrValue;
    UINT64 MsrOutputEax;
    UINT64 MsrOutputEdx;
    UINT64 GuestRipBeforeAdvance;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadback;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48H_BASIC_RDMSR_RESULT;
typedef APPEX_48H_BASIC_RDMSR_RESULT *PAPPEX_48H_BASIC_RDMSR_RESULT;

#define APPEX_48H_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48H_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48H_FAIL_FIRST_NOT_RDMSR       0x00000004ULL
#define APPEX_48H_FAIL_INSTRUCTION_LENGTH    0x00000008ULL
#define APPEX_48H_FAIL_MSR_INDEX             0x00000010ULL
#define APPEX_48H_FAIL_MSR_OUTPUT            0x00000020ULL
#define APPEX_48H_FAIL_RIP                   0x00000040ULL
#define APPEX_48H_FAIL_VMRESUME              0x00000080ULL
#define APPEX_48H_FAIL_TOO_MANY_RESUMES      0x00000100ULL
#define APPEX_48H_FAIL_SECOND_EXIT           0x00000200ULL
#define APPEX_48H_FAIL_SECOND_NOT_HLT        0x00000400ULL
#define APPEX_48H_FAIL_VMXOFF                0x00000800ULL
#define APPEX_48H_FAIL_CR4                   0x00001000ULL
#define APPEX_48H_FAIL_EXCEPTION             0x00002000ULL

#define APPEX_48H_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48H_FLAG_RDMSR_EXIT            0x00000002ULL
#define APPEX_48H_FLAG_RIP_ADVANCED          0x00000004ULL
#define APPEX_48H_FLAG_VMRESUME_OK           0x00000008ULL
#define APPEX_48H_FLAG_HLT_EXIT              0x00000010ULL
#define APPEX_48H_FLAG_FINAL_PASS            0x00000020ULL

// Fase 4.8I: basic WRMSR emulation result
typedef struct _APPEX_48I_BASIC_WRMSR_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitInstructionLength;
    UINT64 MsrIndex;
    UINT64 MsrInputEax;
    UINT64 MsrInputEdx;
    UINT64 MsrWrittenValue;
    UINT64 GuestRipBeforeAdvance;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadback;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48I_BASIC_WRMSR_RESULT;
typedef APPEX_48I_BASIC_WRMSR_RESULT *PAPPEX_48I_BASIC_WRMSR_RESULT;

#define APPEX_48I_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48I_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48I_FAIL_FIRST_NOT_WRMSR       0x00000004ULL
#define APPEX_48I_FAIL_INSTRUCTION_LENGTH    0x00000008ULL
#define APPEX_48I_FAIL_MSR_INDEX             0x00000010ULL
#define APPEX_48I_FAIL_MSR_VALUE             0x00000020ULL
#define APPEX_48I_FAIL_RIP                   0x00000040ULL
#define APPEX_48I_FAIL_VMRESUME              0x00000080ULL
#define APPEX_48I_FAIL_TOO_MANY_RESUMES      0x00000100ULL
#define APPEX_48I_FAIL_SECOND_EXIT           0x00000200ULL
#define APPEX_48I_FAIL_SECOND_NOT_HLT        0x00000400ULL
#define APPEX_48I_FAIL_VMXOFF                0x00000800ULL
#define APPEX_48I_FAIL_CR4                   0x00001000ULL
#define APPEX_48I_FAIL_EXCEPTION             0x00002000ULL

#define APPEX_48I_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48I_FLAG_WRMSR_EXIT            0x00000002ULL
#define APPEX_48I_FLAG_RIP_ADVANCED          0x00000004ULL
#define APPEX_48I_FLAG_VMRESUME_OK           0x00000008ULL
#define APPEX_48I_FLAG_HLT_EXIT              0x00000010ULL
#define APPEX_48I_FLAG_FINAL_PASS            0x00000020ULL

// Fase 4.8J: basic CR3 access emulation result
typedef struct _APPEX_48J_BASIC_CR3_ACCESS_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitQualification;
    UINT64 CrNumber;
    UINT64 CrAccessType;
    UINT64 CrAccessGpr;
    UINT64 Cr3InputValue;
    UINT64 EmulatedGuestCr3;
    UINT64 FirstExitInstructionLength;
    UINT64 GuestRipBeforeAdvance;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadback;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48J_BASIC_CR3_ACCESS_RESULT;
typedef APPEX_48J_BASIC_CR3_ACCESS_RESULT *PAPPEX_48J_BASIC_CR3_ACCESS_RESULT;

#define APPEX_48J_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48J_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48J_FAIL_FIRST_NOT_CR_ACCESS   0x00000004ULL
#define APPEX_48J_FAIL_INSTRUCTION_LENGTH    0x00000008ULL
#define APPEX_48J_FAIL_EXIT_QUALIFICATION    0x00000010ULL
#define APPEX_48J_FAIL_CR3_VALUE             0x00000020ULL
#define APPEX_48J_FAIL_RIP                   0x00000040ULL
#define APPEX_48J_FAIL_VMRESUME              0x00000080ULL
#define APPEX_48J_FAIL_TOO_MANY_RESUMES      0x00000100ULL
#define APPEX_48J_FAIL_SECOND_EXIT           0x00000200ULL
#define APPEX_48J_FAIL_SECOND_NOT_HLT        0x00000400ULL
#define APPEX_48J_FAIL_VMXOFF                0x00000800ULL
#define APPEX_48J_FAIL_CR4                   0x00001000ULL
#define APPEX_48J_FAIL_EXCEPTION             0x00002000ULL

#define APPEX_48J_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48J_FLAG_CR_ACCESS_EXIT        0x00000002ULL
#define APPEX_48J_FLAG_QUAL_DECODED          0x00000004ULL
#define APPEX_48J_FLAG_RIP_ADVANCED          0x00000008ULL
#define APPEX_48J_FLAG_VMRESUME_OK           0x00000010ULL
#define APPEX_48J_FLAG_HLT_EXIT              0x00000020ULL
#define APPEX_48J_FLAG_FINAL_PASS            0x00000040ULL

// Fase 4.8K: basic CR0/CR4 access emulation result
typedef struct _APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitQualification;
    UINT64 CrNumber;
    UINT64 CrAccessType;
    UINT64 CrAccessGpr;
    UINT64 CrInputValue;
    UINT64 EmulatedGuestCr0;
    UINT64 EmulatedGuestCr4;
    UINT64 FirstExitInstructionLength;
    UINT64 GuestRipBeforeAdvance;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadback;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT;
typedef APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT *PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT;

#define APPEX_48K_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48K_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48K_FAIL_FIRST_NOT_CR_ACCESS   0x00000004ULL
#define APPEX_48K_FAIL_INSTRUCTION_LENGTH    0x00000008ULL
#define APPEX_48K_FAIL_EXIT_QUALIFICATION    0x00000010ULL
#define APPEX_48K_FAIL_CR_VALUE              0x00000020ULL
#define APPEX_48K_FAIL_RIP                   0x00000040ULL
#define APPEX_48K_FAIL_VMRESUME              0x00000080ULL
#define APPEX_48K_FAIL_TOO_MANY_RESUMES      0x00000100ULL
#define APPEX_48K_FAIL_SECOND_EXIT           0x00000200ULL
#define APPEX_48K_FAIL_SECOND_NOT_HLT        0x00000400ULL
#define APPEX_48K_FAIL_VMXOFF                0x00000800ULL
#define APPEX_48K_FAIL_CR4                   0x00001000ULL
#define APPEX_48K_FAIL_EXCEPTION             0x00002000ULL

#define APPEX_48K_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48K_FLAG_CR_ACCESS_EXIT        0x00000002ULL
#define APPEX_48K_FLAG_QUAL_DECODED          0x00000004ULL
#define APPEX_48K_FLAG_RIP_ADVANCED          0x00000008ULL
#define APPEX_48K_FLAG_VMRESUME_OK           0x00000010ULL
#define APPEX_48K_FLAG_HLT_EXIT              0x00000020ULL
#define APPEX_48K_FLAG_FINAL_PASS            0x00000040ULL

// Fase 4.8L: basic EPT violation handler result
typedef struct _APPEX_48L_BASIC_EPT_VIOLATION_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitQualification;
    UINT64 EptViolationRead;
    UINT64 EptViolationWrite;
    UINT64 EptViolationExecute;
    UINT64 EptReadable;
    UINT64 EptWritable;
    UINT64 EptExecutable;
    UINT64 GuestPhysicalAddress;
    UINT64 GuestLinearAddress;
    UINT64 GuestLinearAddressValid;
    UINT64 GuestRip;
    UINT64 FirstExitInstructionLength;
    UINT64 ExpectedViolation;
    UINT64 ControlledStop;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48L_BASIC_EPT_VIOLATION_RESULT;
typedef APPEX_48L_BASIC_EPT_VIOLATION_RESULT *PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT;

#define APPEX_48L_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48L_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48L_FAIL_FIRST_NOT_EPT_VIOL    0x00000004ULL
#define APPEX_48L_FAIL_EXIT_QUALIFICATION    0x00000008ULL
#define APPEX_48L_FAIL_GPA                  0x00000010ULL
#define APPEX_48L_FAIL_GLA                  0x00000020ULL
#define APPEX_48L_FAIL_ACCESS_TYPE          0x00000040ULL
#define APPEX_48L_FAIL_RIP                   0x00000080ULL
#define APPEX_48L_FAIL_UNEXPECTED_RESUME    0x00000100ULL
#define APPEX_48L_FAIL_VMXOFF               0x00000200ULL
#define APPEX_48L_FAIL_CR4                  0x00000400ULL
#define APPEX_48L_FAIL_EXCEPTION            0x00000800ULL

#define APPEX_48L_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48L_FLAG_EPT_VIOLATION_EXIT    0x00000002ULL
#define APPEX_48L_FLAG_QUAL_DECODED          0x00000004ULL
#define APPEX_48L_FLAG_GPA_MATCHES           0x00000008ULL
#define APPEX_48L_FLAG_GLA_VALID             0x00000010ULL
#define APPEX_48L_FLAG_CONTROLLED_STOP       0x00000020ULL
#define APPEX_48L_FLAG_FINAL_PASS            0x00000040ULL

// Fase 4.8M: EPT map-on-demand resume result
typedef struct _APPEX_48M_EPT_MAP_ON_DEMAND_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitQualification;
    UINT64 EptViolationRead;
    UINT64 EptViolationWrite;
    UINT64 EptViolationExecute;
    UINT64 GuestPhysicalAddress;
    UINT64 GuestLinearAddress;
    UINT64 GuestLinearAddressValid;
    UINT64 GuestRipAtViolation;
    UINT64 EptEntryBefore;
    UINT64 EptEntryAfter;
    UINT64 EptMappedOnDemand;
    UINT64 InveptAttempted;
    UINT64 InveptSucceeded;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 GuestRaxAfterResume;
    UINT64 ExpectedLoadedValue;
    UINT64 LoadedValueMatches;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 BlockedByInveptPolicy;
    UINT64 RuntimeAllowedAfterInveptPolicy;
    UINT64 InveptSupported;
    UINT64 InveptSingleContextSupported;
    UINT64 InveptAllContextSupported;
    UINT64 SelectedInveptType;
    UINT64 WouldRequireInvept;
    UINT64 VmlaunchSkippedDueToInvept;
    UINT64 VmresumeAttempted;
    UINT64 VmresumeVmfailValid;
    UINT64 VmresumeVmfailInvalid;
    UINT64 VmInstructionErrorRawAfterResume;
    UINT64 GuestRipBeforeResume;
    UINT64 GuestRspBeforeResume;
    UINT64 GuestCr0BeforeResume;
    UINT64 GuestCr3BeforeResume;
    UINT64 GuestCr4BeforeResume;
    UINT64 GuestRflagsBeforeResume;
    UINT64 GuestInterruptibilityBeforeResume;
    UINT64 GuestActivityStateBeforeResume;
    UINT64 EptPointerBeforeResume;
    UINT64 EptPointerReadbackBeforeResume;
    UINT64 InveptTypeUsed;
    UINT64 InveptVmfailValid;
    UINT64 InveptVmfailInvalid;
    UINT64 FailurePoint;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48M_EPT_MAP_ON_DEMAND_RESULT;
typedef APPEX_48M_EPT_MAP_ON_DEMAND_RESULT *PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT;

#define APPEX_48M_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48M_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48M_FAIL_FIRST_NOT_EPT         0x00000004ULL
#define APPEX_48M_FAIL_EXIT_QUAL             0x00000008ULL
#define APPEX_48M_FAIL_GPA                   0x00000010ULL
#define APPEX_48M_FAIL_EPT_MAP               0x00000020ULL
#define APPEX_48M_FAIL_INVEPT                0x00000040ULL
#define APPEX_48M_FAIL_VMRESUME              0x00000080ULL
#define APPEX_48M_FAIL_TOO_MANY_RESUMES      0x00000100ULL
#define APPEX_48M_FAIL_SECOND_EXIT           0x00000200ULL
#define APPEX_48M_FAIL_SECOND_NOT_HLT        0x00000400ULL
#define APPEX_48M_FAIL_RAX_VALUE             0x00000800ULL
#define APPEX_48M_FAIL_VMXOFF                0x00001000ULL
#define APPEX_48M_FAIL_CR4                   0x00002000ULL
#define APPEX_48M_FAIL_EXCEPTION             0x00004000ULL
#define APPEX_48M_FAIL_INVEPT_UNAVAILABLE    0x00008000ULL

#define APPEX_48M_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48M_FLAG_EPT_VIOLATION         0x00000002ULL
#define APPEX_48M_FLAG_GPA_MATCHES           0x00000004ULL
#define APPEX_48M_FLAG_EPT_MAPPED            0x00000008ULL
#define APPEX_48M_FLAG_VMRESUME_OK           0x00000010ULL
#define APPEX_48M_FLAG_HLT_EXIT              0x00000020ULL
#define APPEX_48M_FLAG_RAX_MATCHES           0x00000040ULL
#define APPEX_48M_FLAG_FINAL_PASS            0x00000080ULL

// Fase 4.8N: Basic I/O port serial COM1 result
typedef struct _APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;

    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstExitQualification;
    UINT64 IoPort;
    UINT64 IoSize;
    UINT64 IoDirection;
    UINT64 IoStringInstruction;
    UINT64 IoRepPrefixed;
    UINT64 IoOperandEncoding;
    UINT64 SerialByte;
    UINT64 SerialBufferLength;
    UINT64 SerialBufferFirstByte;
    UINT64 GuestRipBeforeAdvance;
    UINT64 FirstExitInstructionLength;
    UINT64 GuestRipTarget;
    UINT64 GuestRipReadback;
    UINT64 GuestRipReadbackMatchesTarget;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT;
typedef APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT *PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT;

#define APPEX_48N_FAIL_VMLAUNCH              0x00000001ULL
#define APPEX_48N_FAIL_FIRST_EXIT            0x00000002ULL
#define APPEX_48N_FAIL_FIRST_NOT_IO          0x00000004ULL
#define APPEX_48N_FAIL_EXIT_QUAL             0x00000008ULL
#define APPEX_48N_FAIL_PORT                  0x00000010ULL
#define APPEX_48N_FAIL_DIRECTION             0x00000020ULL
#define APPEX_48N_FAIL_SIZE                  0x00000040ULL
#define APPEX_48N_FAIL_SERIAL                0x00000080ULL
#define APPEX_48N_FAIL_RIP_ADVANCE           0x00000100ULL
#define APPEX_48N_FAIL_VMRESUME              0x00000200ULL
#define APPEX_48N_FAIL_TOO_MANY_RESUMES      0x00000400ULL
#define APPEX_48N_FAIL_SECOND_EXIT           0x00000800ULL
#define APPEX_48N_FAIL_SECOND_NOT_HLT        0x00001000ULL
#define APPEX_48N_FAIL_VMXOFF                0x00002000ULL
#define APPEX_48N_FAIL_CR4                   0x00004000ULL
#define APPEX_48N_FAIL_EXCEPTION             0x00008000ULL

#define APPEX_48N_FLAG_VMLAUNCH_OK           0x00000001ULL
#define APPEX_48N_FLAG_IO_EXIT               0x00000002ULL
#define APPEX_48N_FLAG_PORT_MATCHES          0x00000004ULL
#define APPEX_48N_FLAG_OUT_DIRECTION         0x00000008ULL
#define APPEX_48N_FLAG_SIZE_1                0x00000010ULL
#define APPEX_48N_FLAG_SERIAL_BYTE_OK        0x00000020ULL
#define APPEX_48N_FLAG_RIP_ADVANCED          0x00000040ULL
#define APPEX_48N_FLAG_VMRESUME_OK           0x00000080ULL
#define APPEX_48N_FLAG_HLT_EXIT              0x00000100ULL
#define APPEX_48N_FLAG_FINAL_PASS            0x00000200ULL

// Fase 4.8N-IOEXIT-CAPS-FIX1: I/O exit capabilities audit no-runtime result
typedef struct _APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TrueProcBasedCtlsRaw;
    UINT64 Allowed0;
    UINT64 Allowed1;
    UINT64 RequestedPrimaryControls;
    UINT64 AdjustedPrimaryControls;
    UINT64 UnconditionalIoExitingRequested;
    UINT64 IoBitmapRequested;
    UINT64 UnconditionalIoExitingAllowed;
    UINT64 IoBitmapAllowed;
    UINT64 UnconditionalIoExitingEnabledAfterAdjust;
    UINT64 IoBitmapEnabledAfterAdjust;
    UINT64 HltExitingEnabledAfterAdjust;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT;
typedef APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT *PAPPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT;

#define APPEX_48N_IOEXIT_AUDIT_FLAG_UNCOND_REQUESTED  0x00000001ULL
#define APPEX_48N_IOEXIT_AUDIT_FLAG_IOBM_REQUESTED    0x00000002ULL
#define APPEX_48N_IOEXIT_AUDIT_FLAG_UNCOND_ALLOWED    0x00000004ULL
#define APPEX_48N_IOEXIT_AUDIT_FLAG_IOBM_ALLOWED      0x00000008ULL
#define APPEX_48N_IOEXIT_AUDIT_FLAG_UNCOND_ENABLED    0x00000010ULL
#define APPEX_48N_IOEXIT_AUDIT_FLAG_IOBM_ENABLED      0x00000020ULL
#define APPEX_48N_IOEXIT_AUDIT_FLAG_FINAL_PASS        0x80000000ULL

// Fase 4.8M-BSOD1: EPT map-on-demand audit no-runtime result
typedef struct _APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 BackingPageVa;
    UINT64 BackingPagePa;
    UINT64 EptPtVa;
    UINT64 EptEntryBefore;
    UINT64 EptEntryAfter;
    UINT64 EptEntryHasReservedBits;
    UINT64 EptMemoryTypeValid;
    UINT64 BackingPageIsNonPaged;
    UINT64 HpaEqualsGpa;
    UINT64 HpaEqualsVa;
    UINT64 EptVpidCapRaw;
    UINT64 DecodeUsesArchitecturalBitPositions;
    UINT64 InveptBit20;
    UINT64 InveptSingleContextBit25;
    UINT64 InveptAllContextBit26;
    UINT64 OldSingleCtxBit1;
    UINT64 OldAllCtxBit2;
    UINT64 SelectedInveptType;
    UINT64 SelectedInveptTypeValid;
    UINT64 RuntimeAllowedAfterInveptPolicy;
    UINT64 WouldBlockRuntimeWithoutFlush;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT;
typedef APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT *PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT;

#define APPEX_48M_AUDIT_FAIL_BACKING_NULL          0x00000001ULL
#define APPEX_48M_AUDIT_FAIL_BACKING_PA_ZERO       0x00000002ULL
#define APPEX_48M_AUDIT_FAIL_EPT_PT_VA_NULL        0x00000004ULL
#define APPEX_48M_AUDIT_FAIL_EPT_ENTRY_BEFORE      0x00000008ULL
#define APPEX_48M_AUDIT_FAIL_RESERVED_BITS         0x00000010ULL
#define APPEX_48M_AUDIT_FAIL_MEMORY_TYPE           0x00000020ULL
#define APPEX_48M_AUDIT_FAIL_NOT_NONPAGED          0x00000040ULL
#define APPEX_48M_AUDIT_FAIL_HPA_IS_GPA            0x00000080ULL
#define APPEX_48M_AUDIT_FAIL_HPA_IS_VA             0x00000100ULL
#define APPEX_48M_AUDIT_FAIL_INVEPT_NOT_SUPPORTED  0x00000200ULL
#define APPEX_48M_AUDIT_FAIL_NO_VALID_INVEPT_TYPE  0x00000400ULL

#define APPEX_48M_AUDIT_FLAG_BACKING_VA_VALID      0x00000001ULL
#define APPEX_48M_AUDIT_FLAG_BACKING_HPA_VALID     0x00000002ULL
#define APPEX_48M_AUDIT_FLAG_EPT_PT_VA_VALID       0x00000004ULL
#define APPEX_48M_AUDIT_FLAG_EPT_BEFORE_ZERO       0x00000008ULL
#define APPEX_48M_AUDIT_FLAG_EPT_AFTER_VALID       0x00000010ULL
#define APPEX_48M_AUDIT_FLAG_NO_RESERVED_BITS      0x00000020ULL
#define APPEX_48M_AUDIT_FLAG_MEMORY_TYPE_WB        0x00000040ULL
#define APPEX_48M_AUDIT_FLAG_NONPAGED              0x00000080ULL
#define APPEX_48M_AUDIT_FLAG_HPA_NOT_GPA           0x00000100ULL
#define APPEX_48M_AUDIT_FLAG_HPA_NOT_VA            0x00000200ULL
#define APPEX_48M_AUDIT_FLAG_INVEPT_CAPABLE        0x00000400ULL
#define APPEX_48M_AUDIT_FLAG_INVEPT_TYPE_SELECTED  0x00000800ULL
#define APPEX_48M_AUDIT_FLAG_RUNTIME_ALLOWED       0x00001000ULL
#define APPEX_48M_AUDIT_FLAG_FINAL_PASS            0x80000000ULL

// INVEPT type constants
#define APPEX_INVEPT_SINGLE_CONTEXT  0ULL
#define APPEX_INVEPT_ALL_CONTEXT     1ULL

// Fase 4.8O: Basic COM1 UART IN OUT emulation result
typedef struct _APPEX_48O_BASIC_COM1_UART_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 IoExitCount;
    UINT64 ExitReason[4];
    UINT64 ExitQualification[4];
    UINT64 IoPort[4];
    UINT64 IoDirection[4];
    UINT64 IoSizeBytes[4];
    UINT64 IoStringInstruction[4];
    UINT64 IoRepPrefixed[4];
    UINT64 IoOperandEncoding[4];
    UINT64 OutSerialByte;
    UINT64 SerialBufferLength;
    UINT64 SerialBufferFirstByte;
    UINT64 InPort;
    UINT64 InReturnedValue;
    UINT64 GuestAlAfterIn;
    UINT64 RipBefore[4];
    UINT64 InstructionLength[4];
    UINT64 RipTarget[4];
    UINT64 RipReadback[4];
    UINT64 RipReadbackMatchesTarget[4];
    UINT64 FinalExitReason;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 StubBasedOnKnownGood48N;
    UINT64 GuestRaxBeforeIn;
    UINT64 GuestRaxAfterInWrite;
    UINT64 HostContextRestoredMarker;
    UINT64 CleanupPathId;
    UINT64 VmresumeFailPathUsed;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48O_BASIC_COM1_UART_RESULT;
typedef APPEX_48O_BASIC_COM1_UART_RESULT *PAPPEX_48O_BASIC_COM1_UART_RESULT;

#define APPEX_48O_FAIL_RUNTIME_BLOCKED       0x80000000ULL

// Fase 4.8O-BSOD1: COM1 IN/OUT stub audit no-runtime result
typedef struct _APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 SavesAllGuestGprs;
    UINT64 SeparateGuestContext;
    UINT64 InPathWritesGuestAlOnly;
    UINT64 DoesNotTouchHostRaxOnIn;
    UINT64 NonvolatilePreserved;
    UINT64 CleanupSafe;
    UINT64 ResultStructSizeOk;
    UINT64 StubAddress;
    UINT64 LaunchTrampolineAddress;
    UINT64 RuntimeBlocked;
    UINT64 StubBasedOnKnownGood48N;
    UINT64 OnlyDeltaFrom48NIsInAlWriteback;
    UINT64 NoGuestRestoreOnHostCleanup;
    UINT64 AllCleanupPathsRestoreHostNonvolatile;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT;
typedef APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT *PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT;

#define APPEX_48O_STUB_AUDIT_FAIL_RUNTIME             0x00000001ULL
#define APPEX_48O_STUB_AUDIT_FAIL_GPR_SAVE            0x00000002ULL
#define APPEX_48O_STUB_AUDIT_FAIL_CONTEXT_SPLIT       0x00000004ULL
#define APPEX_48O_STUB_AUDIT_FAIL_IN_WRITES_HOST      0x00000008ULL
#define APPEX_48O_STUB_AUDIT_FAIL_NONVOLATILE         0x00000010ULL
#define APPEX_48O_STUB_AUDIT_FAIL_CLEANUP             0x00000020ULL
#define APPEX_48O_STUB_AUDIT_FAIL_RESULT_SIZE         0x00000040ULL
#define APPEX_48O_STUB_AUDIT_FAIL_RUNTIME_UNBLOCKED   0x00000080ULL
#define APPEX_48O_STUB_AUDIT_FAIL_NOT_48N_BASED       0x00000100ULL
#define APPEX_48O_STUB_AUDIT_FAIL_EXTRA_DELTA         0x00000200ULL
#define APPEX_48O_STUB_AUDIT_FAIL_GUEST_RESTORE_HOST  0x00000400ULL
#define APPEX_48O_STUB_AUDIT_FAIL_CLEANUP_NONVOL      0x00000800ULL

#define APPEX_48O_STUB_AUDIT_FLAG_PASS                0x00000001ULL
#define APPEX_48O_STUB_AUDIT_FLAG_NO_RUNTIME          0x00000002ULL
#define APPEX_48O_STUB_AUDIT_FLAG_RUNTIME_BLOCKED     0x00000004ULL
#define APPEX_48O_STUB_AUDIT_FLAG_48N_BASED           0x00000008ULL

#define APPEX_48O_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48O_FAIL_FIRST_EXIT           0x00000002ULL
#define APPEX_48O_FAIL_EXIT_REASON          0x00000004ULL
#define APPEX_48O_FAIL_EXIT_QUAL            0x00000008ULL
#define APPEX_48O_FAIL_PORT                 0x00000010ULL
#define APPEX_48O_FAIL_DIRECTION            0x00000020ULL
#define APPEX_48O_FAIL_SIZE                 0x00000040ULL
#define APPEX_48O_FAIL_SERIAL               0x00000080ULL
#define APPEX_48O_FAIL_RIP_ADVANCE          0x00000100ULL
#define APPEX_48O_FAIL_VMRESUME             0x00000200ULL
#define APPEX_48O_FAIL_TOO_MANY_RESUMES     0x00000400ULL
#define APPEX_48O_FAIL_FINAL_EXIT           0x00000800ULL
#define APPEX_48O_FAIL_FINAL_NOT_HLT        0x00001000ULL
#define APPEX_48O_FAIL_IN_VALUE             0x00002000ULL
#define APPEX_48O_FAIL_VMXOFF               0x00004000ULL
#define APPEX_48O_FAIL_CR4                  0x00008000ULL
#define APPEX_48O_FAIL_EXCEPTION            0x00010000ULL

#define APPEX_48O_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48O_FLAG_IO_EXIT              0x00000002ULL
#define APPEX_48O_FLAG_PORT_OUT_MATCHES     0x00000004ULL
#define APPEX_48O_FLAG_PORT_IN_MATCHES      0x00000008ULL
#define APPEX_48O_FLAG_OUT_DIRECTION        0x00000010ULL
#define APPEX_48O_FLAG_IN_DIRECTION         0x00000020ULL
#define APPEX_48O_FLAG_SERIAL_OK            0x00000040ULL
#define APPEX_48O_FLAG_IN_VALUE_OK          0x00000080ULL
#define APPEX_48O_FLAG_RIP_ADVANCED         0x00000100ULL
#define APPEX_48O_FLAG_VMRESUME_OK          0x00000200ULL
#define APPEX_48O_FLAG_HLT_EXIT             0x00000400ULL
#define APPEX_48O_FLAG_FINAL_PASS           0x00000800ULL

// Fase 4.8P: Basic exception Page Fault decode result
typedef struct _APPEX_48P_BASIC_EXCEPTION_PF_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 ExitQualification;
    UINT64 VmExitIntrInfo;
    UINT64 VmExitIntrErrorCode;
    UINT64 VmExitIntrErrorCodeValid;
    UINT64 IntrInfoValid;
    UINT64 IntrInfoVector;
    UINT64 IntrInfoType;
    UINT64 IntrInfoDeliverErrorCode;
    UINT64 IsPageFault;
    UINT64 PageFaultErrorCode;
    UINT64 GuestRip;
    UINT64 GuestLinearAddressExpected;
    UINT64 GuestLinearAddress;
    UINT64 GuestLinearAddressCaptured;
    UINT64 GuestCr2Value;
    UINT64 GuestCr2Captured;
    UINT64 IdtVectoringInfo;
    UINT64 IdtVectoringValid;
    UINT64 ExpectedException;
    UINT64 ControlledStop;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmxoffExecuted;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48P_BASIC_EXCEPTION_PF_RESULT;
typedef APPEX_48P_BASIC_EXCEPTION_PF_RESULT *PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT;

#define APPEX_48P_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48P_FAIL_FIRST_EXIT           0x00000002ULL
#define APPEX_48P_FAIL_NOT_EXCEPTION        0x00000004ULL
#define APPEX_48P_FAIL_INTR_INFO            0x00000008ULL
#define APPEX_48P_FAIL_VECTOR               0x00000010ULL
#define APPEX_48P_FAIL_TYPE                 0x00000020ULL
#define APPEX_48P_FAIL_ERROR_CODE           0x00000040ULL
#define APPEX_48P_FAIL_RIP                  0x00000080ULL
#define APPEX_48P_FAIL_LINEAR_ADDRESS       0x00000100ULL
#define APPEX_48P_FAIL_UNEXPECTED_EPT       0x00000200ULL
#define APPEX_48P_FAIL_UNEXPECTED_HLT       0x00000400ULL
#define APPEX_48P_FAIL_UNEXPECTED_RESUME    0x00000800ULL
#define APPEX_48P_FAIL_VMXOFF               0x00001000ULL
#define APPEX_48P_FAIL_CR4                  0x00002000ULL
#define APPEX_48P_FAIL_EXCEPTION            0x00004000ULL

#define APPEX_48P_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48P_FLAG_EXCEPTION_EXIT       0x00000002ULL
#define APPEX_48P_FLAG_PF_VECTOR            0x00000004ULL
#define APPEX_48P_FLAG_ERROR_CODE           0x00000008ULL
#define APPEX_48P_FLAG_CR2_CAPTURED         0x00000010ULL
#define APPEX_48P_FLAG_LINEAR_CAPTURED      0x00000020ULL
#define APPEX_48P_FLAG_CONTROLLED_STOP      0x00000040ULL
#define APPEX_48P_FLAG_FINAL_PASS           0x00000080ULL

// Fase 4.8Q: Basic Page Fault injection to guest handler result
typedef struct _APPEX_48Q_BASIC_PF_INJECTION_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FirstExitReason;
    UINT64 FirstExitReasonBasic;
    UINT64 FirstVmExitIntrInfo;
    UINT64 FirstVector;
    UINT64 FirstType;
    UINT64 FirstErrorCode;
    UINT64 FirstExitQualification;
    UINT64 PfLinearAddress;
    UINT64 GuestRipAtPf;
    UINT64 PfExpected;
    UINT64 InjectionPrepared;
    UINT64 VmEntryIntrInfo;
    UINT64 VmEntryExceptionErrorCode;
    UINT64 VmEntryControlsValid;
    UINT64 VmresumeExecuted;
    UINT64 VmresumeSucceeded;
    UINT64 SecondExitReason;
    UINT64 SecondExitReasonBasic;
    UINT64 SecondVmExitIntrInfo;
    UINT64 SecondVector;
    UINT64 SecondType;
    UINT64 SecondErrorCode;
    UINT64 SecondExitQualification;
    UINT64 HandlerReached;
    UINT64 HandlerMagicRax;
    UINT64 ExpectedMagicRax;
    UINT64 MagicMatches;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48Q_BASIC_PF_INJECTION_RESULT;
typedef APPEX_48Q_BASIC_PF_INJECTION_RESULT *PAPPEX_48Q_BASIC_PF_INJECTION_RESULT;

#define APPEX_48Q_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48Q_FAIL_FIRST_EXIT           0x00000002ULL
#define APPEX_48Q_FAIL_NOT_EXCEPTION        0x00000004ULL
#define APPEX_48Q_FAIL_VECTOR               0x00000008ULL
#define APPEX_48Q_FAIL_ERROR_CODE           0x00000010ULL
#define APPEX_48Q_FAIL_LINEAR_ADDRESS       0x00000020ULL
#define APPEX_48Q_FAIL_RIP                  0x00000040ULL
#define APPEX_48Q_FAIL_INJECTION            0x00000080ULL
#define APPEX_48Q_FAIL_VMRESUME             0x00000100ULL
#define APPEX_48Q_FAIL_TOO_MANY_RESUMES     0x00000200ULL
#define APPEX_48Q_FAIL_SECOND_EXIT          0x00000400ULL
#define APPEX_48Q_FAIL_SECOND_NOT_HLT       0x00000800ULL
#define APPEX_48Q_FAIL_HANDLER              0x00001000ULL
#define APPEX_48Q_FAIL_MAGIC                0x00002000ULL
#define APPEX_48Q_FAIL_UNEXPECTED_EPT       0x00004000ULL
#define APPEX_48Q_FAIL_VMXOFF               0x00008000ULL
#define APPEX_48Q_FAIL_CR4                  0x00010000ULL
#define APPEX_48Q_FAIL_EXCEPTION            0x00020000ULL

#define APPEX_48Q_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48Q_FLAG_PF_EXIT              0x00000002ULL
#define APPEX_48Q_FLAG_INJECTION_READY      0x00000004ULL
#define APPEX_48Q_FLAG_VMRESUME_OK          0x00000008ULL
#define APPEX_48Q_FLAG_HLT_EXIT             0x00000010ULL
#define APPEX_48Q_FLAG_HANDLER_REACHED      0x00000020ULL
#define APPEX_48Q_FLAG_MAGIC_MATCH          0x00000040ULL
#define APPEX_48Q_FLAG_FINAL_PASS           0x00000080ULL

#define APPEX_48R_MAX_EXITS                 16

// Fase 4.8R: Minimal guest kernel harness result
typedef struct _APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 CpuidExitSeen;
    UINT64 CpuidLeaf0Seen;
    UINT64 RdmsrExitSeen;
    UINT64 RdmsrIndex;
    UINT64 RdmsrValue;
    UINT64 WrmsrExitSeen;
    UINT64 WrmsrIndex;
    UINT64 WrmsrValue;
    UINT64 PageFaultSeen;
    UINT64 PageFaultInjected;
    UINT64 PfLinearAddress;
    UINT64 PfHandlerReached;
    UINT64 HandlerMagicRax;
    UINT64 ExpectedMagicRax;
    UINT64 MagicMatches;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 ExitReason[APPEX_48R_MAX_EXITS];
    UINT64 ExitReasonBasic[APPEX_48R_MAX_EXITS];
    UINT64 ExitQualification[APPEX_48R_MAX_EXITS];
    UINT64 GuestRip[APPEX_48R_MAX_EXITS];
    UINT64 ExitInstructionLength[APPEX_48R_MAX_EXITS];
    UINT64 VmExitIntrInfo;
    UINT64 VmExitIntrErrorCode;
    UINT64 VmEntryIntrInfo;
    UINT64 VmEntryExceptionErrorCode;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT;
typedef APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT *PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT;

#define APPEX_48R_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48R_FAIL_EXIT_COUNT           0x00000002ULL
#define APPEX_48R_FAIL_SERIAL               0x00000004ULL
#define APPEX_48R_FAIL_CPUID                0x00000008ULL
#define APPEX_48R_FAIL_RDMSR                0x00000010ULL
#define APPEX_48R_FAIL_WRMSR                0x00000020ULL
#define APPEX_48R_FAIL_PF                   0x00000040ULL
#define APPEX_48R_FAIL_INJECTION            0x00000080ULL
#define APPEX_48R_FAIL_HANDLER              0x00000100ULL
#define APPEX_48R_FAIL_MAGIC                0x00000200ULL
#define APPEX_48R_FAIL_FINAL_HLT            0x00000400ULL
#define APPEX_48R_FAIL_VMRESUME_LIMIT       0x00000800ULL
#define APPEX_48R_FAIL_VMRESUME             0x00001000ULL
#define APPEX_48R_FAIL_VMXOFF               0x00002000ULL
#define APPEX_48R_FAIL_CR4                  0x00004000ULL
#define APPEX_48R_FAIL_EXCEPTION            0x00008000ULL
#define APPEX_48R_FAIL_AUTOFORENSICS_BLOCKED 0x00010000ULL

#define APPEX_48R_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48R_FLAG_SERIAL_BPH           0x00000002ULL
#define APPEX_48R_FLAG_CPUID_OK             0x00000004ULL
#define APPEX_48R_FLAG_MSR_OK               0x00000008ULL
#define APPEX_48R_FLAG_PF_INJECTED          0x00000010ULL
#define APPEX_48R_FLAG_HANDLER_REACHED      0x00000020ULL
#define APPEX_48R_FLAG_HLT_EXIT             0x00000040ULL
#define APPEX_48R_FLAG_FINAL_PASS           0x00000080ULL
#define APPEX_48R_FLAG_AUTOFORENSICS_BLOCKED 0x00000100ULL

#define APPEX_RUNTIME_STEP_NONE             0ULL
#define APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH  1ULL
#define APPEX_RUNTIME_STEP_AFTER_VMLAUNCH   2ULL
#define APPEX_RUNTIME_STEP_BEFORE_VMRESUME  3ULL
#define APPEX_RUNTIME_STEP_AFTER_VMRESUME   4ULL
#define APPEX_RUNTIME_STEP_BEFORE_INJECTION 5ULL
#define APPEX_RUNTIME_STEP_AFTER_INJECTION  6ULL
#define APPEX_RUNTIME_STEP_BEFORE_CLEANUP   7ULL
#define APPEX_RUNTIME_STEP_AFTER_CLEANUP    8ULL
#define APPEX_RUNTIME_STEP_BEFORE_VMXOFF    9ULL
#define APPEX_RUNTIME_STEP_AFTER_VMXOFF     10ULL
#define APPEX_RUNTIME_STEP_RUNTIME_BLOCKED  11ULL

// Subphase markers for granular handler tracking in CurrentSubPhase
#define APPEX_SUBPHASE_NONE                   0ULL
#define APPEX_SUBPHASE_BEFORE_CPUID_HANDLER  12ULL
#define APPEX_SUBPHASE_AFTER_CPUID_HANDLER   13ULL
#define APPEX_SUBPHASE_BEFORE_RDMSR_HANDLER  14ULL
#define APPEX_SUBPHASE_AFTER_RDMSR_HANDLER   15ULL
#define APPEX_SUBPHASE_BEFORE_WRMSR_HANDLER  16ULL
#define APPEX_SUBPHASE_AFTER_WRMSR_HANDLER   17ULL
#define APPEX_SUBPHASE_BEFORE_IO_OUT_HANDLER 18ULL
#define APPEX_SUBPHASE_AFTER_IO_OUT_HANDLER  19ULL
#define APPEX_SUBPHASE_BEFORE_IO_IN_HANDLER  20ULL
#define APPEX_SUBPHASE_AFTER_IO_IN_HANDLER   21ULL
#define APPEX_SUBPHASE_BEFORE_PF_DECODE      22ULL
#define APPEX_SUBPHASE_AFTER_PF_DECODE       23ULL
#define APPEX_SUBPHASE_BEFORE_PF_INJECTION   24ULL
#define APPEX_SUBPHASE_AFTER_PF_INJECTION    25ULL
#define APPEX_SUBPHASE_BEFORE_VMRESUME       26ULL
#define APPEX_SUBPHASE_AFTER_VMRESUME        27ULL
#define APPEX_SUBPHASE_BEFORE_CLEANUP        28ULL
#define APPEX_SUBPHASE_AFTER_CLEANUP         29ULL

typedef struct _APPEX_RUNTIME_FLIGHT_RECORDER {
    UINT32 Size;
    UINT32 Version;
    UINT64 LastIoctl;
    CHAR LastPhase[32];
    CHAR LastRuntimeName[64];
    UINT64 LastStep;
    UINT64 LastExitCount;
    UINT64 LastExitReason;
    UINT64 LastGuestRip;
    UINT64 LastVmresumeCount;
    UINT64 LastVmresumeAttempted;
    UINT64 LastVmresumeSucceeded;
    UINT64 LastFailurePoint;
    UINT64 LastFailureMask;
    UINT64 LastVmInstructionError;
    UINT64 LastCleanupPath;
    UINT64 LastVmxoffAttempted;
    UINT64 LastVmxoffSucceeded;
    // v2 fields: subphase/handler-level tracking (added in 4.8R-TRACE1)
    UINT64 CurrentSubPhase;
    CHAR LastHandlerName[32];
    UINT64 LastHandlerId;
    UINT64 LastExitIndex;
    UINT64 LastExitQualification;
    UINT64 LastGuestRipBefore;
    UINT64 LastGuestRipAfter;
    UINT64 LastRipAdvanceAttempted;
    UINT64 LastRipAdvanceSucceeded;
    UINT64 LastVmEntryInjectionPrepared;
    UINT64 LastVmEntryIntrInfo;
    UINT64 LastVmEntryErrorCode;
    UINT64 LastSerialBufferLength;
    UINT64 LastSerialByte;
    UINT64 LastCpuidLeaf;
    UINT64 LastMsrIndex;
    UINT64 LastMsrValue;
    UINT64 LastPfLinearAddress;
    UINT64 LastHandlerMagic;
    UINT64 LastHostCleanupStarted;
    UINT64 LastHostCleanupFinished;
} APPEX_RUNTIME_FLIGHT_RECORDER;
typedef APPEX_RUNTIME_FLIGHT_RECORDER *PAPPEX_RUNTIME_FLIGHT_RECORDER;

typedef struct _APPEX_48R_AUTOFORENSICS_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 TargetIoctl;
    UINT64 RuntimeGateBlocked;
    UINT64 ControlledBlockBeforeVmx;
    UINT64 FlightRecorderPresent;
    UINT64 FlightRecorderSizeOk;
    UINT64 LastIoctl;
    UINT64 LastStep;
    UINT64 LastFailureMask;
    UINT64 LastVmInstructionError;
    UINT64 AutopilotScriptExpected;
    UINT64 LastRuntimeJsonExpected;
    UINT64 RequiredAuditBeforeUnblock;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_AUTOFORENSICS_AUDIT_RESULT;
typedef APPEX_48R_AUTOFORENSICS_AUDIT_RESULT *PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT;

#define APPEX_48R_AUTOFORENSICS_FAIL_RUNTIME       0x00000001ULL
#define APPEX_48R_AUTOFORENSICS_FAIL_GATE          0x00000002ULL
#define APPEX_48R_AUTOFORENSICS_FAIL_RECORDER      0x00000004ULL
#define APPEX_48R_AUTOFORENSICS_FAIL_SIZE          0x00000008ULL

#define APPEX_48R_AUTOFORENSICS_FLAG_NO_RUNTIME    0x00000001ULL
#define APPEX_48R_AUTOFORENSICS_FLAG_GATE_BLOCKED  0x00000002ULL
#define APPEX_48R_AUTOFORENSICS_FLAG_RECORDER_OK   0x00000004ULL
#define APPEX_48R_AUTOFORENSICS_FLAG_FINAL_PASS    0x00000008ULL

// Fase 4.8R-TRACE1: PART1 serial + CPUID result
typedef struct _APPEX_48R_PART1_SERIAL_CPUID_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 CpuidExitSeen;
    UINT64 CpuidLeaf0Seen;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_PART1_SERIAL_CPUID_RESULT;
typedef APPEX_48R_PART1_SERIAL_CPUID_RESULT *PAPPEX_48R_PART1_SERIAL_CPUID_RESULT;

#define APPEX_48R_PART1_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48R_PART1_FAIL_EXIT_COUNT           0x00000002ULL
#define APPEX_48R_PART1_FAIL_SERIAL               0x00000004ULL
#define APPEX_48R_PART1_FAIL_CPUID                0x00000008ULL
#define APPEX_48R_PART1_FAIL_FINAL_HLT            0x00000010ULL
#define APPEX_48R_PART1_FAIL_VMRESUME             0x00000020ULL
#define APPEX_48R_PART1_FAIL_VMXOFF               0x00000040ULL
#define APPEX_48R_PART1_FAIL_CR4                  0x00000080ULL
#define APPEX_48R_PART1_FAIL_EXCEPTION            0x00000100ULL

#define APPEX_48R_PART1_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48R_PART1_FLAG_SERIAL_BC            0x00000002ULL
#define APPEX_48R_PART1_FLAG_CPUID_OK             0x00000004ULL
#define APPEX_48R_PART1_FLAG_HLT_EXIT             0x00000008ULL
#define APPEX_48R_PART1_FLAG_FINAL_PASS           0x00000010ULL

// Fase 4.8R-TRACE1: PART2 serial + MSR result
typedef struct _APPEX_48R_PART2_SERIAL_MSR_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 RdmsrExitSeen;
    UINT64 RdmsrIndex;
    UINT64 RdmsrValue;
    UINT64 WrmsrExitSeen;
    UINT64 WrmsrIndex;
    UINT64 WrmsrValue;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_PART2_SERIAL_MSR_RESULT;
typedef APPEX_48R_PART2_SERIAL_MSR_RESULT *PAPPEX_48R_PART2_SERIAL_MSR_RESULT;

#define APPEX_48R_PART2_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48R_PART2_FAIL_EXIT_COUNT           0x00000002ULL
#define APPEX_48R_PART2_FAIL_SERIAL               0x00000004ULL
#define APPEX_48R_PART2_FAIL_RDMSR                0x00000008ULL
#define APPEX_48R_PART2_FAIL_WRMSR                0x00000010ULL
#define APPEX_48R_PART2_FAIL_FINAL_HLT            0x00000020ULL
#define APPEX_48R_PART2_FAIL_VMRESUME             0x00000040ULL
#define APPEX_48R_PART2_FAIL_VMXOFF               0x00000080ULL
#define APPEX_48R_PART2_FAIL_CR4                  0x00000100ULL
#define APPEX_48R_PART2_FAIL_EXCEPTION            0x00000200ULL

#define APPEX_48R_PART2_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48R_PART2_FLAG_SERIAL_MS            0x00000002ULL
#define APPEX_48R_PART2_FLAG_MSR_OK               0x00000004ULL
#define APPEX_48R_PART2_FLAG_HLT_EXIT             0x00000008ULL
#define APPEX_48R_PART2_FLAG_FINAL_PASS           0x00000010ULL

// Fase 4.8R-TRACE1: PART3 serial + PF injection result
typedef struct _APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 PageFaultSeen;
    UINT64 PageFaultInjected;
    UINT64 PfLinearAddress;
    UINT64 PfHandlerReached;
    UINT64 HandlerMagicRax;
    UINT64 ExpectedMagicRax;
    UINT64 MagicMatches;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmEntryIntrInfo;
    UINT64 VmEntryExceptionErrorCode;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT;
typedef APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT *PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT;

#define APPEX_48R_PART3_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48R_PART3_FAIL_EXIT_COUNT           0x00000002ULL
#define APPEX_48R_PART3_FAIL_SERIAL               0x00000004ULL
#define APPEX_48R_PART3_FAIL_PF                   0x00000008ULL
#define APPEX_48R_PART3_FAIL_INJECTION            0x00000010ULL
#define APPEX_48R_PART3_FAIL_HANDLER              0x00000020ULL
#define APPEX_48R_PART3_FAIL_MAGIC                0x00000040ULL
#define APPEX_48R_PART3_FAIL_FINAL_HLT            0x00000080ULL
#define APPEX_48R_PART3_FAIL_VMRESUME             0x00000100ULL
#define APPEX_48R_PART3_FAIL_VMXOFF               0x00000200ULL
#define APPEX_48R_PART3_FAIL_CR4                  0x00000400ULL
#define APPEX_48R_PART3_FAIL_EXCEPTION            0x00000800ULL

#define APPEX_48R_PART3_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48R_PART3_FLAG_SERIAL_PH            0x00000002ULL
#define APPEX_48R_PART3_FLAG_PF_INJECTED          0x00000004ULL
#define APPEX_48R_PART3_FLAG_HANDLER_REACHED      0x00000008ULL
#define APPEX_48R_PART3_FLAG_HLT_EXIT             0x00000010ULL
#define APPEX_48R_PART3_FLAG_FINAL_PASS           0x00000020ULL

// Fase 4.8R-TRACE1: split audit no-runtime result
typedef struct _APPEX_48R_SPLIT_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 Gate0x857Blocked;
    UINT64 Part1Available;
    UINT64 Part2Available;
    UINT64 Part3Available;
    UINT64 FlightRecorderEnabled;
    UINT64 PersistentStateEnabled;
    UINT64 AutopilotScriptExists;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_SPLIT_AUDIT_RESULT;
typedef APPEX_48R_SPLIT_AUDIT_RESULT *PAPPEX_48R_SPLIT_AUDIT_RESULT;

#define APPEX_48R_SPLIT_FAIL_RUNTIME           0x00000001ULL
#define APPEX_48R_SPLIT_FAIL_GATE              0x00000002ULL
#define APPEX_48R_SPLIT_FAIL_PART1             0x00000004ULL
#define APPEX_48R_SPLIT_FAIL_PART2             0x00000008ULL
#define APPEX_48R_SPLIT_FAIL_PART3             0x00000010ULL
#define APPEX_48R_SPLIT_FAIL_RECORDER          0x00000020ULL
#define APPEX_48R_SPLIT_FAIL_STATE             0x00000040ULL
#define APPEX_48R_SPLIT_FAIL_SCRIPT            0x00000080ULL

#define APPEX_48R_SPLIT_FLAG_NO_RUNTIME        0x00000001ULL
#define APPEX_48R_SPLIT_FLAG_GATE_BLOCKED      0x00000002ULL
#define APPEX_48R_SPLIT_FLAG_PARTS_READY       0x00000004ULL
#define APPEX_48R_SPLIT_FLAG_RECORDER_OK       0x00000008ULL
#define APPEX_48R_SPLIT_FLAG_FINAL_PASS        0x00000010ULL

// Fase 4.8R-FIX1: full rebuild audit no-runtime result
typedef struct _APPEX_48R_FULL_REBUILD_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 FullHarnessRebuiltFromSplitParts;
    UINT64 OldFullHarnessPathDisabled;
    UINT64 Gate0x857CanBeReleasedOnlyAfterAudit;
    UINT64 FlightRecorderV2Enabled;
    UINT64 MaxExitLimitConfigured;
    UINT64 MaxExitLimit;
    UINT64 MaxVmresumeLimitConfigured;
    UINT64 MaxVmresumeLimit;
    UINT64 AutopilotEnabled;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48R_FULL_REBUILD_AUDIT_RESULT;
typedef APPEX_48R_FULL_REBUILD_AUDIT_RESULT *PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT;

#define APPEX_48R_REBUILD_FAIL_RUNTIME            0x00000001ULL
#define APPEX_48R_REBUILD_FAIL_OLD_PATH           0x00000002ULL
#define APPEX_48R_REBUILD_FAIL_GATE               0x00000004ULL
#define APPEX_48R_REBUILD_FAIL_RECORDER           0x00000008ULL
#define APPEX_48R_REBUILD_FAIL_EXIT_LIMIT         0x00000010ULL
#define APPEX_48R_REBUILD_FAIL_RESUME_LIMIT       0x00000020ULL
#define APPEX_48R_REBUILD_FAIL_AUTOPILOT          0x00000040ULL

#define APPEX_48R_REBUILD_FLAG_NO_RUNTIME         0x00000001ULL
#define APPEX_48R_REBUILD_FLAG_OLD_PATH_OFF       0x00000002ULL
#define APPEX_48R_REBUILD_FLAG_GATE_READY         0x00000004ULL
#define APPEX_48R_REBUILD_FLAG_RECORDER_V2        0x00000008ULL
#define APPEX_48R_REBUILD_FLAG_FINAL_PASS         0x00000010ULL

#define APPEX_48S_MAX_PAYLOAD_SIZE      4096
#define APPEX_48S_LAYOUT_HANDLER_GPA    0x100ULL
#define APPEX_48S_LAYOUT_GDT_BASE       0x700ULL
#define APPEX_48S_LAYOUT_IDT_BASE       0x800ULL
#define APPEX_48S_LAYOUT_PT_BASE        0x1000ULL
#define APPEX_48S_LAYOUT_STACK_GPA      0x6000ULL
#define APPEX_48S_LAYOUT_PF_GLA         0x7000ULL

typedef struct _APPEX_48S_EXTERNAL_PAYLOAD_INPUT {
    UINT32 Size;
    UINT32 Version;
    UINT64 PayloadSize;
    UINT64 EntryGpa;
    UINT64 StackGpa;
    UINT64 Flags;
    UCHAR PayloadBytes[APPEX_48S_MAX_PAYLOAD_SIZE];
} APPEX_48S_EXTERNAL_PAYLOAD_INPUT;
typedef APPEX_48S_EXTERNAL_PAYLOAD_INPUT *PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT;

typedef struct _APPEX_48S_EXTERNAL_PAYLOAD_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 PayloadLoaded;
    UINT64 PayloadSize;
    UINT64 EntryGpa;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 CpuidExitSeen;
    UINT64 CpuidLeaf0Seen;
    UINT64 RdmsrExitSeen;
    UINT64 RdmsrIndex;
    UINT64 RdmsrValue;
    UINT64 WrmsrExitSeen;
    UINT64 WrmsrIndex;
    UINT64 WrmsrValue;
    UINT64 PageFaultSeen;
    UINT64 PageFaultInjected;
    UINT64 PfLinearAddress;
    UINT64 PfHandlerReached;
    UINT64 HandlerMagicRax;
    UINT64 ExpectedMagicRax;
    UINT64 MagicMatches;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmEntryIntrInfo;
    UINT64 VmEntryExceptionErrorCode;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48S_EXTERNAL_PAYLOAD_RESULT;
typedef APPEX_48S_EXTERNAL_PAYLOAD_RESULT *PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT;

#define APPEX_48S_FAIL_VMLAUNCH             0x00000001ULL
#define APPEX_48S_FAIL_PAYLOAD              0x00000002ULL
#define APPEX_48S_FAIL_LAYOUT               0x00000004ULL
#define APPEX_48S_FAIL_BOUNDS               0x00000008ULL
#define APPEX_48S_FAIL_EXIT_COUNT           0x00000010ULL
#define APPEX_48S_FAIL_SERIAL               0x00000020ULL
#define APPEX_48S_FAIL_CPUID                0x00000040ULL
#define APPEX_48S_FAIL_RDMSR                0x00000080ULL
#define APPEX_48S_FAIL_WRMSR                0x00000100ULL
#define APPEX_48S_FAIL_PF                   0x00000200ULL
#define APPEX_48S_FAIL_INJECTION            0x00000400ULL
#define APPEX_48S_FAIL_HANDLER              0x00000800ULL
#define APPEX_48S_FAIL_MAGIC                0x00001000ULL
#define APPEX_48S_FAIL_FINAL_HLT            0x00002000ULL
#define APPEX_48S_FAIL_VMRESUME             0x00004000ULL
#define APPEX_48S_FAIL_VMXOFF               0x00008000ULL
#define APPEX_48S_FAIL_CR4                  0x00010000ULL
#define APPEX_48S_FAIL_EXCEPTION            0x00020000ULL
#define APPEX_48S_FAIL_GATE                 0x00040000ULL

#define APPEX_48S_FLAG_VMLAUNCH_OK          0x00000001ULL
#define APPEX_48S_FLAG_PAYLOAD_LOADED       0x00000002ULL
#define APPEX_48S_FLAG_SERIAL_LCMH          0x00000004ULL
#define APPEX_48S_FLAG_CPUID_OK             0x00000008ULL
#define APPEX_48S_FLAG_MSR_OK               0x00000010ULL
#define APPEX_48S_FLAG_PF_INJECTED          0x00000020ULL
#define APPEX_48S_FLAG_HANDLER_REACHED      0x00000040ULL
#define APPEX_48S_FLAG_HLT_EXIT             0x00000080ULL
#define APPEX_48S_FLAG_FINAL_PASS           0x00000100ULL

typedef struct _APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 PayloadLoaderAvailable;
    UINT64 PayloadMaxSizeConfigured;
    UINT64 PayloadBoundsCheck;
    UINT64 LayoutConflictCheck;
    UINT64 FlightRecorderV2Enabled;
    UINT64 AutopilotEnabled;
    UINT64 GateFor48SAvailable;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT;
typedef APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT *PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT;

#define APPEX_48S_AUDIT_FAIL_RUNTIME        0x00000001ULL
#define APPEX_48S_AUDIT_FAIL_LOADER         0x00000002ULL
#define APPEX_48S_AUDIT_FAIL_SIZE           0x00000004ULL
#define APPEX_48S_AUDIT_FAIL_BOUNDS         0x00000008ULL
#define APPEX_48S_AUDIT_FAIL_LAYOUT         0x00000010ULL
#define APPEX_48S_AUDIT_FAIL_RECORDER       0x00000020ULL
#define APPEX_48S_AUDIT_FAIL_AUTOPILOT      0x00000040ULL
#define APPEX_48S_AUDIT_FAIL_GATE           0x00000080ULL

#define APPEX_48S_AUDIT_FLAG_NO_RUNTIME     0x00000001ULL
#define APPEX_48S_AUDIT_FLAG_LOADER_READY   0x00000002ULL
#define APPEX_48S_AUDIT_FLAG_RECORDER_OK    0x00000004ULL
#define APPEX_48S_AUDIT_FLAG_GATE_READY     0x00000008ULL
#define APPEX_48S_AUDIT_FLAG_FINAL_PASS     0x00000010ULL

#define APPEX_48T_HEADER_MAGIC              0x50585041  // 'APXP'
#define APPEX_48T_HEADER_VERSION            1
#define APPEX_48T_HEADER_VERSION_2          2
#define APPEX_48T_HEADER_FLAG_SERIAL_UCMH   0x00000001ULL
#define APPEX_48T_MAX_PAYLOAD_SIZE          4096

// Fase 4.8V: sectioned payload
#define APPEX_48V_HEADER_VERSION            3
#define APPEX_48V_HEADER_SIZE_V3            104
#define APPEX_48V_MAX_SECTIONS              8

#define APPEX_48V_SECTION_NAME_TEXT         0x54584554  // 'TEXT'
#define APPEX_48V_SECTION_NAME_HANDLER      0x444E4148  // 'HAND'
#define APPEX_48V_SECTION_NAME_DATA         0x41544144  // 'DATA'

#define APPEX_48V_SECTION_FLAG_EXEC         0x00000001
#define APPEX_48V_SECTION_FLAG_READ         0x00000002
#define APPEX_48V_SECTION_FLAG_WRITE        0x00000004

#pragma pack(push, 1)
typedef struct _APPEX_PAYLOAD_SECTION {
    UINT32 Name;
    UINT32 Flags;
    UINT64 Gpa;
    UINT32 FileOffset;
    UINT32 Size;
    UINT32 Checksum32;
    UINT32 Reserved;
} APPEX_PAYLOAD_SECTION;
typedef APPEX_PAYLOAD_SECTION *PAPPEX_PAYLOAD_SECTION;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct _APPEX_GUEST_PAYLOAD_HEADER_V3 {
    UINT32 Magic;
    UINT16 Version;
    UINT16 HeaderSize;
    UINT32 SectionCount;
    UINT32 SectionTableOffset;
    UINT32 TotalSize;
    UINT64 EntryGpa;
    UINT64 StackGpa;
    UINT64 GdtGpa;
    UINT64 IdtGpa;
    UINT64 PageTablesGpa;
    UINT64 PfTestGla;
    UINT64 ExpectedMagic;
    UINT32 ExpectedSerialLength;
    UINT8  ExpectedSerial[16];
    UINT32 Flags;
    UINT32 HeaderChecksum;
} APPEX_GUEST_PAYLOAD_HEADER_V3;
typedef APPEX_GUEST_PAYLOAD_HEADER_V3 *PAPPEX_GUEST_PAYLOAD_HEADER_V3;
#pragma pack(pop)

typedef struct _APPEX_48V_SECTIONED_PAYLOAD_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 SectionCount;
    UINT64 TextLoaded;
    UINT64 HandlerLoaded;
    UINT64 DataLoaded;
    UINT64 EntryGpa;
    UINT64 HandlerGpa;
    UINT64 StackGpa;
    UINT64 ChecksumMatches;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 ExpectedSerialLength;
    UCHAR ExpectedSerial[16];
    UINT64 SerialMatches;
    // 4.8W: data section validation
    UINT64 DataSectionGpa;
    UINT64 DataSectionSize;
    UINT64 DataSectionChecksum;
    UINT64 DataByteRead;
    UINT64 DataValidationPass;
    UINT64 CpuidExitSeen;
    UINT64 CpuidLeaf0Seen;
    UINT64 RdmsrExitSeen;
    UINT64 RdmsrIndex;
    UINT64 RdmsrValue;
    UINT64 WrmsrExitSeen;
    UINT64 WrmsrIndex;
    UINT64 WrmsrValue;
    UINT64 PageFaultSeen;
    UINT64 PageFaultInjected;
    UINT64 PfLinearAddress;
    UINT64 PfHandlerReached;
    UINT64 HandlerMagicRax;
    UINT64 ExpectedMagicRax;
    UINT64 MagicMatches;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmEntryIntrInfo;
    UINT64 VmEntryExceptionErrorCode;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48V_SECTIONED_PAYLOAD_RESULT;
typedef APPEX_48V_SECTIONED_PAYLOAD_RESULT *PAPPEX_48V_SECTIONED_PAYLOAD_RESULT;

#define APPEX_48V_FAIL_HEADER_MAGIC         0x00000001ULL
#define APPEX_48V_FAIL_HEADER_VERSION       0x00000002ULL
#define APPEX_48V_FAIL_HEADER_SIZE          0x00000004ULL
#define APPEX_48V_FAIL_SECTION_COUNT        0x00000008ULL
#define APPEX_48V_FAIL_SECTION_TABLE        0x00000010ULL
#define APPEX_48V_FAIL_SECTION_BOUNDS       0x00000020ULL
#define APPEX_48V_FAIL_SECTION_GPA          0x00000040ULL
#define APPEX_48V_FAIL_SECTION_OVERLAP      0x00000080ULL
#define APPEX_48V_FAIL_TEXT_MISSING         0x00000100ULL
#define APPEX_48V_FAIL_HANDLER_MISSING      0x00000200ULL
#define APPEX_48V_FAIL_ENTRY_GPA            0x00000400ULL
#define APPEX_48V_FAIL_HANDLER_GPA          0x00000800ULL
#define APPEX_48V_FAIL_CHECKSUM             0x00001000ULL
#define APPEX_48V_FAIL_LAYOUT               0x00002000ULL
#define APPEX_48V_FAIL_VMLAUNCH             0x00004000ULL
#define APPEX_48V_FAIL_EXIT_COUNT           0x00008000ULL
#define APPEX_48V_FAIL_SERIAL               0x00010000ULL
#define APPEX_48V_FAIL_CPUID                0x00020000ULL
#define APPEX_48V_FAIL_RDMSR                0x00040000ULL
#define APPEX_48V_FAIL_WRMSR                0x00080000ULL
#define APPEX_48V_FAIL_PF                   0x00100000ULL
#define APPEX_48V_FAIL_INJECTION            0x00200000ULL
#define APPEX_48V_FAIL_HANDLER              0x00400000ULL
#define APPEX_48V_FAIL_MAGIC                0x00800000ULL
#define APPEX_48V_FAIL_FINAL_HLT            0x01000000ULL
#define APPEX_48V_FAIL_VMRESUME             0x02000000ULL
#define APPEX_48V_FAIL_VMXOFF               0x04000000ULL
#define APPEX_48V_FAIL_CR4                  0x08000000ULL
// Fase 4.9C-FIX4: silent early-return diagnostics
#define APPEX_48V_FAIL_BEFORE_TRY           0x10000000ULL
#define APPEX_48V_FAIL_TRY_NOT_ENTERED      0x20000000ULL
#define APPEX_48V_FAIL_SILENT_RETURN        0x40000000ULL

#define APPEX_48V_FLAG_HEADER_VALID         0x00000001ULL
#define APPEX_48V_FLAG_SECTION_TABLE_OK     0x00000002ULL
#define APPEX_48V_FLAG_TEXT_LOADED          0x00000004ULL
#define APPEX_48V_FLAG_HANDLER_LOADED       0x00000008ULL
#define APPEX_48V_FLAG_CHECKSUM_OK          0x00000010ULL
#define APPEX_48V_FLAG_VMLAUNCH_OK          0x00000020ULL
#define APPEX_48V_FLAG_SERIAL_OK            0x00000040ULL
#define APPEX_48V_FLAG_CPUID_OK             0x00000080ULL
#define APPEX_48V_FLAG_MSR_OK               0x00000100ULL
#define APPEX_48V_FLAG_PF_INJECTED          0x00000200ULL
#define APPEX_48V_FLAG_HANDLER_REACHED      0x00000400ULL
#define APPEX_48V_FLAG_HLT_EXIT             0x00000800ULL
#define APPEX_48V_FLAG_FINAL_PASS           0x00001000ULL

typedef struct _APPEX_48V_SECTIONED_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 TextPresent;
    UINT64 HandlerPresent;
    UINT64 LayoutNoConflict;
    UINT64 ChecksumValidationWorking;
    UINT64 SerialValidationDynamic;
    UINT64 Gate0x865NotCrashed;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48V_SECTIONED_AUDIT_RESULT;
typedef APPEX_48V_SECTIONED_AUDIT_RESULT *PAPPEX_48V_SECTIONED_AUDIT_RESULT;

#define APPEX_48V_AUDIT_FAIL_RUNTIME        0x00000001ULL
#define APPEX_48V_AUDIT_FAIL_HEADER         0x00000002ULL
#define APPEX_48V_AUDIT_FAIL_SECTIONS       0x00000004ULL
#define APPEX_48V_AUDIT_FAIL_LAYOUT         0x00000008ULL
#define APPEX_48V_AUDIT_FAIL_CHECKSUM       0x00000010ULL
#define APPEX_48V_AUDIT_FAIL_SERIAL         0x00000020ULL

#define APPEX_48V_AUDIT_FLAG_NO_RUNTIME     0x00000001ULL
#define APPEX_48V_AUDIT_FLAG_SECTIONS_OK    0x00000002ULL
#define APPEX_48V_AUDIT_FLAG_FINAL_PASS     0x00000004ULL

// Fase 4.8W: sectioned data payload audit
typedef struct _APPEX_48W_SECTIONED_DATA_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 DataSectionPresent;
    UINT64 DataNoOverlap;
    UINT64 DataChecksumValid;
    UINT64 SerialValidationDynamic;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48W_SECTIONED_DATA_AUDIT_RESULT;
typedef APPEX_48W_SECTIONED_DATA_AUDIT_RESULT *PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT;

#define APPEX_48W_AUDIT_FAIL_RUNTIME        0x00000001ULL
#define APPEX_48W_AUDIT_FAIL_HEADER         0x00000002ULL
#define APPEX_48W_AUDIT_FAIL_DATA           0x00000004ULL
#define APPEX_48W_AUDIT_FAIL_LAYOUT         0x00000008ULL
#define APPEX_48W_AUDIT_FAIL_CHECKSUM       0x00000010ULL

#define APPEX_48W_AUDIT_FLAG_NO_RUNTIME     0x00000001ULL
#define APPEX_48W_AUDIT_FLAG_DATA_OK        0x00000002ULL
#define APPEX_48W_AUDIT_FLAG_FINAL_PASS     0x00000004ULL

// Fase 4.9A: timer interrupt injection
#define APPEX_49A_TIMER_VECTOR               0x20
#define APPEX_49A_VMENTRY_INTR_INFO_TIMER    0x80000020ULL  // valid=1 type=ext vector=0x20

typedef struct _APPEX_49A_TIMER_INTERRUPT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 TextLoaded;
    UINT64 TimerHandlerLoaded;
    UINT64 TimerVector;
    UINT64 TimerInterruptInjected;
    UINT64 TimerHandlerReached;
    UINT64 ReturnedAfterInterrupt;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmEntryIntrInfo;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 FirstExitReason;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49A_TIMER_INTERRUPT_RESULT;
typedef APPEX_49A_TIMER_INTERRUPT_RESULT *PAPPEX_49A_TIMER_INTERRUPT_RESULT;

#define APPEX_49A_FAIL_HEADER_MAGIC         0x00000001ULL
#define APPEX_49A_FAIL_HEADER_VERSION       0x00000002ULL
#define APPEX_49A_FAIL_HEADER_SIZE          0x00000004ULL
#define APPEX_49A_FAIL_SECTION_COUNT        0x00000008ULL
#define APPEX_49A_FAIL_SECTION_TABLE        0x00000010ULL
#define APPEX_49A_FAIL_TEXT_MISSING         0x00000020ULL
#define APPEX_49A_FAIL_TIMER_MISSING        0x00000040ULL
#define APPEX_49A_FAIL_VMLAUNCH             0x00000080ULL
#define APPEX_49A_FAIL_INJECTION            0x00000100ULL
#define APPEX_49A_FAIL_EXIT_COUNT           0x00000200ULL
#define APPEX_49A_FAIL_SERIAL               0x00000400ULL
#define APPEX_49A_FAIL_TIMER_HANDLER        0x00000800ULL
#define APPEX_49A_FAIL_EXCEPTION            0x00001000ULL
#define APPEX_49A_FAIL_VMRESUME             0x00002000ULL
#define APPEX_49A_FAIL_VMXOFF               0x00004000ULL
#define APPEX_49A_FAIL_CR4                  0x00008000ULL

#define APPEX_49A_FLAG_HEADER_VALID         0x00000001ULL
#define APPEX_49A_FLAG_SECTION_TABLE_OK     0x00000002ULL
#define APPEX_49A_FLAG_TIMER_INJECTED       0x00000004ULL
#define APPEX_49A_FLAG_TIMER_HANDLER_OK     0x00000008ULL
#define APPEX_49A_FLAG_VMLAUNCH_OK          0x00000010ULL
#define APPEX_49A_FLAG_HLT_EXIT             0x00000020ULL
#define APPEX_49A_FLAG_FINAL_PASS           0x00000040ULL

typedef struct _APPEX_49A_TIMER_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 TimerVectorReady;
    UINT64 VmEntryIntrInfoValid;
    UINT64 TimerHandlerGpaValid;
    UINT64 IdtVector0x20Present;
    UINT64 GdtSelectorValid;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49A_TIMER_AUDIT_RESULT;
typedef APPEX_49A_TIMER_AUDIT_RESULT *PAPPEX_49A_TIMER_AUDIT_RESULT;

#define APPEX_49A_AUDIT_FAIL_RUNTIME        0x00000001ULL
#define APPEX_49A_AUDIT_FAIL_HEADER         0x00000002ULL
#define APPEX_49A_AUDIT_FAIL_TIMER          0x00000004ULL
#define APPEX_49A_AUDIT_FAIL_IDT            0x00000008ULL

#define APPEX_49A_AUDIT_FLAG_NO_RUNTIME     0x00000001ULL
#define APPEX_49A_AUDIT_FLAG_TIMER_OK       0x00000002ULL
#define APPEX_49A_AUDIT_FLAG_FINAL_PASS     0x00000004ULL

// Fase 4.9B: VM-entry timer interrupt injection audit
typedef struct _APPEX_49B_TIMER_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 Stub49bAvailable; UINT64 VmEntryIntrInfoWritePath;
    UINT64 TimerVector; UINT64 TimerTypeExternalInterrupt; UINT64 NoErrorCodeForTimer;
    UINT64 IdtVector20Present; UINT64 GdtSelector10Valid; UINT64 TimerHandlerUsesIretq;
    UINT64 FlightRecorderEnabled; UINT64 AutopilotEnabled;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49B_TIMER_AUDIT_RESULT;
typedef APPEX_49B_TIMER_AUDIT_RESULT *PAPPEX_49B_TIMER_AUDIT_RESULT;

#define APPEX_49B_AUDIT_FAIL_RUNTIME  0x00000001ULL
#define APPEX_49B_AUDIT_FAIL_STUB     0x00000002ULL
#define APPEX_49B_AUDIT_FAIL_VECTOR   0x00000004ULL
#define APPEX_49B_AUDIT_FAIL_GATE     0x00000008ULL

#define APPEX_49B_AUDIT_FLAG_NO_RUNTIME    0x00000001ULL
#define APPEX_49B_AUDIT_FLAG_STUB_OK       0x00000002ULL
#define APPEX_49B_AUDIT_FLAG_HANDLER_OK    0x00000004ULL
#define APPEX_49B_AUDIT_FLAG_FINAL_PASS    0x00000008ULL

// Fase 4.9C: interrupt injection diagnostics
typedef struct _APPEX_49C_INTR_DIAG_RESULT {
    UINT32 Size; UINT32 Version; UINT64 TargetCpu;
    UINT64 HeaderValid; UINT64 SectionTableValid; UINT64 SectionCount;
    UINT64 TextLoaded; UINT64 HandlerLoaded;
    // Guest state before injection
    UINT64 GuestRflagsBefore; UINT64 GuestInterruptibilityState;
    UINT64 GuestActivityState; UINT64 VmEntryControls;
    UINT64 VmExitControls; UINT64 PinBasedControls;
    UINT64 PrimaryProcControls; UINT64 SecondaryProcControls;
    UINT64 IdtBase; UINT64 IdtLimit; UINT64 GdtBase; UINT64 GdtLimit;
    UINT64 TimerGateRaw; UINT64 TimerGateRawHi;
    UINT64 TimerGateSelector; UINT64 TimerGateType; UINT64 TimerGatePresent;
    UINT64 CsSelector; UINT64 CsAccessRights;
    // After guest run (no injection)
    UINT64 VmlaunchExecuted; UINT64 VmlaunchSucceeded;
    UINT64 ExitCount; UINT64 VmresumeCount;
    UINT64 SerialBufferLength; UCHAR SerialBuffer[16];
    UINT64 FinalExitReason; UINT64 FinalGuestRip;
    UINT64 VmxoffSucceeded; UINT64 Cr4Original; UINT64 Cr4Restored;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_INTR_DIAG_RESULT;
typedef APPEX_49C_INTR_DIAG_RESULT *PAPPEX_49C_INTR_DIAG_RESULT;

#define APPEX_49C_DIAG_FAIL_MAGIC       0x00000001ULL
#define APPEX_49C_DIAG_FAIL_VERSION     0x00000002ULL
#define APPEX_49C_DIAG_FAIL_SECTION     0x00000004ULL
#define APPEX_49C_DIAG_FAIL_VMLAUNCH    0x00000008ULL

#define APPEX_49C_DIAG_FLAG_VALID       0x00000001ULL
#define APPEX_49C_DIAG_FLAG_GUEST_RAN   0x00000002ULL

typedef struct _APPEX_49C_INTR_DIAG_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 DiagMatrixAvailable; UINT64 CapturesAllFields;
    UINT64 CasesDefined; UINT64 AutopilotEnabled; UINT64 FlightRecorderEnabled;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_INTR_DIAG_AUDIT_RESULT;
typedef APPEX_49C_INTR_DIAG_AUDIT_RESULT *PAPPEX_49C_INTR_DIAG_AUDIT_RESULT;

#define APPEX_49C_AUDIT_FLAG_NO_RUNTIME  0x00000001ULL
#define APPEX_49C_AUDIT_FLAG_FINAL_PASS  0x00000002ULL

typedef struct _APPEX_49C_BSOD1_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 OutputStructSizeExpected; UINT64 OutputStructSizeUser;
    UINT64 MatrixCaseCount; UINT64 MatrixCaseMax;
    UINT64 CaseArrayBoundsOk; UINT64 ResultBufferBoundsOk;
    UINT64 FlightRecorderBoundsOk; UINT64 NoUserPointerDereference;
    UINT64 Gate0x875Blocked; UINT64 Gate0x873Blocked;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_BSOD1_AUDIT_RESULT;
typedef APPEX_49C_BSOD1_AUDIT_RESULT *PAPPEX_49C_BSOD1_AUDIT_RESULT;

#define APPEX_49C_BSOD1_AUDIT_FLAG_NO_RUNTIME      0x00000001ULL
#define APPEX_49C_BSOD1_AUDIT_FLAG_GATES_BLOCKED   0x00000002ULL
#define APPEX_49C_BSOD1_AUDIT_FLAG_NO_USER_PTR     0x00000004ULL
#define APPEX_49C_BSOD1_AUDIT_FLAG_BOUNDS_OK       0x00000008ULL
#define APPEX_49C_BSOD1_AUDIT_FLAG_FINAL_PASS      0x00000010ULL

typedef struct _APPEX_49C_FIX1_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 NoVmreadAfterVmxoff; UINT64 PreVmxoffCapturePath;
    UINT64 CapturesGuestRflags; UINT64 CapturesInterruptibility;
    UINT64 CapturesVmEntryControls; UINT64 CapturesIdtGdt;
    UINT64 Gate0x875StillBlocked; UINT64 Gate0x873StillBlocked;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_FIX1_AUDIT_RESULT;
typedef APPEX_49C_FIX1_AUDIT_RESULT *PAPPEX_49C_FIX1_AUDIT_RESULT;

#define APPEX_49C_FIX1_AUDIT_FLAG_NO_RUNTIME            0x00000001ULL
#define APPEX_49C_FIX1_AUDIT_FLAG_NO_VMREAD_AFTER_VMXOFF 0x00000002ULL
#define APPEX_49C_FIX1_AUDIT_FLAG_PRE_VMXOFF_CAPTURE    0x00000004ULL
#define APPEX_49C_FIX1_AUDIT_FLAG_CAPTURES_ALL           0x00000008ULL
#define APPEX_49C_FIX1_AUDIT_FLAG_GATES_STILL_BLOCKED    0x00000010ULL
#define APPEX_49C_FIX1_AUDIT_FLAG_FINAL_PASS             0x00000020ULL

typedef struct _APPEX_49C_FIX2_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 Audit876FailureMaskFixed; UINT64 NoVmreadAfterVmxoff;
    UINT64 Uses49aCompatiblePayload; UINT64 BaselineExpectedSerialAR;
    UINT64 TimerHandlerPresent; UINT64 TimerVector20Present;
    UINT64 GdtSelector10Valid; UINT64 PreVmxoffCapturePath;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_FIX2_AUDIT_RESULT;
typedef APPEX_49C_FIX2_AUDIT_RESULT *PAPPEX_49C_FIX2_AUDIT_RESULT;

#define APPEX_49C_FIX2_AUDIT_FLAG_NO_RUNTIME            0x00000001ULL
#define APPEX_49C_FIX2_AUDIT_FLAG_AUDIT876_FIXED        0x00000002ULL
#define APPEX_49C_FIX2_AUDIT_FLAG_NO_VMREAD_AFTER_VMXOFF 0x00000004ULL
#define APPEX_49C_FIX2_AUDIT_FLAG_USES_49A_BASELINE     0x00000008ULL
#define APPEX_49C_FIX2_AUDIT_FLAG_TIMER_INFRA_OK         0x00000010ULL
#define APPEX_49C_FIX2_AUDIT_FLAG_PRE_VMXOFF_CAPTURE     0x00000020ULL
#define APPEX_49C_FIX2_AUDIT_FLAG_FINAL_PASS             0x00000040ULL

typedef struct _APPEX_49C_FIX3_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 Path870KnownGoodAvailable; UINT64 Path875BaselineOnlyAvailable;
    UINT64 NoInjectionInBaseline; UINT64 NoVmreadAfterVmxoff;
    UINT64 SamePayloadSelected; UINT64 SameVmcsBuilderSelected;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_FIX3_AUDIT_RESULT;
typedef APPEX_49C_FIX3_AUDIT_RESULT *PAPPEX_49C_FIX3_AUDIT_RESULT;

#define APPEX_49C_FIX3_AUDIT_FLAG_NO_RUNTIME              0x00000001ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_PATH870_AVAILABLE        0x00000002ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_PATH875_BASELINE_ONLY    0x00000004ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_NO_INJECTION             0x00000008ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_NO_VMREAD_AFTER_VMXOFF   0x00000010ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_SAME_PAYLOAD             0x00000020ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_SAME_VMCS_BUILDER        0x00000040ULL
#define APPEX_49C_FIX3_AUDIT_FLAG_FINAL_PASS               0x00000080ULL

typedef struct _APPEX_49C_FIX4_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 ResultStructSizeKnown; UINT64 OutputBufferSizeCheck;
    UINT64 EarlyReturnsSetFailureMask; UINT64 AllocationFailureSetsFailureMask;
    UINT64 ProgressBreadcrumbsEnabled; UINT64 NoLargeStackResultStruct;
    UINT64 Path870Instrumented; UINT64 Path875Instrumented;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_FIX4_AUDIT_RESULT;
typedef APPEX_49C_FIX4_AUDIT_RESULT *PAPPEX_49C_FIX4_AUDIT_RESULT;

#define APPEX_49C_FIX4_AUDIT_FLAG_NO_RUNTIME               0x00000001ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_STRUCT_SIZE_KNOWN         0x00000002ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_BUFFER_SIZE_CHECK         0x00000004ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_EARLY_RETURN_SAFE         0x00000008ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_ALLOC_FAIL_SAFE            0x00000010ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_BREADCRUMBS_ENABLED       0x00000020ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_NO_LARGE_STACK            0x00000040ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_BOTH_PATHS_INSTRUMENTED   0x00000080ULL
#define APPEX_49C_FIX4_AUDIT_FLAG_FINAL_PASS                0x00000100ULL

typedef struct _APPEX_49C_FIX5_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 SafeZeroResultHelper; UINT64 OutputBufferLengthChecked;
    UINT64 PublicResultAbiStable; UINT64 InternalDiagnosticsUseHeap;
    UINT64 NoLargeMatrixOnStack; UINT64 EarlyReturnsSetFailureMask;
    UINT64 Path870AbiFixed; UINT64 Path875AbiFixed;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49C_FIX5_AUDIT_RESULT;
typedef APPEX_49C_FIX5_AUDIT_RESULT *PAPPEX_49C_FIX5_AUDIT_RESULT;

#define APPEX_49C_FIX5_AUDIT_FLAG_NO_RUNTIME              0x00000001ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_SAFE_ZERO               0x00000002ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_BUFFER_CHECKED           0x00000004ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_ABI_STABLE               0x00000008ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_HEAP_DIAG                0x00000010ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_NO_LARGE_STACK           0x00000020ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_EARLY_RETURN_SAFE        0x00000040ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_PATH870_FIXED            0x00000080ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_PATH875_FIXED            0x00000100ULL
#define APPEX_49C_FIX5_AUDIT_FLAG_FINAL_PASS               0x00000200ULL

typedef struct _APPEX_49D_AUDIT_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 Runtime; UINT64 Vmxon; UINT64 Vmlaunch; UINT64 Vmresume;
    UINT64 Baseline875Available; UINT64 StableResultAbi;
    UINT64 NoPublicStructExpansion; UINT64 TimerVector;
    UINT64 TimerHandlerPresent; UINT64 TimerHandlerUsesIretq;
    UINT64 SingleInjectionOnly; UINT64 NoErrorCodeForTimer;
    UINT64 DiagnosticsUseHeap; UINT64 FailureMask; UINT64 Flags;
} APPEX_49D_AUDIT_RESULT;
typedef APPEX_49D_AUDIT_RESULT *PAPPEX_49D_AUDIT_RESULT;

#define APPEX_49D_AUDIT_FLAG_NO_RUNTIME        0x00000001ULL
#define APPEX_49D_AUDIT_FLAG_BASELINE_OK        0x00000002ULL
#define APPEX_49D_AUDIT_FLAG_ABI_STABLE         0x00000004ULL
#define APPEX_49D_AUDIT_FLAG_NO_EXPANSION       0x00000008ULL
#define APPEX_49D_AUDIT_FLAG_TIMER_VECTOR_OK    0x00000010ULL
#define APPEX_49D_AUDIT_FLAG_TIMER_HANDLER_OK   0x00000020ULL
#define APPEX_49D_AUDIT_FLAG_SINGLE_INJECT      0x00000040ULL
#define APPEX_49D_AUDIT_FLAG_NO_ERROR_CODE      0x00000080ULL
#define APPEX_49D_AUDIT_FLAG_HEAP_DIAG          0x00000100ULL
#define APPEX_49D_AUDIT_FLAG_FINAL_PASS         0x00000200ULL

// ---- Fase 4.9E: Guest Self INT20 Handler Validation ----

#define APPEX_49E_TIMER_VECTOR    0x20

typedef struct _APPEX_49E_SELF_INT20_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 TextLoaded;
    UINT64 TimerHandlerLoaded;
    UINT64 TimerHandlerReached;
    UINT64 ReturnedAfterInterrupt;
    UINT64 SelfInt20Executed;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 FinalExitReason;
    UINT64 FinalGuestRip;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49E_SELF_INT20_RESULT;
typedef APPEX_49E_SELF_INT20_RESULT *PAPPEX_49E_SELF_INT20_RESULT;

#define APPEX_49E_FAIL_HEADER_MAGIC           0x00000001ULL
#define APPEX_49E_FAIL_HEADER_VERSION         0x00000002ULL
#define APPEX_49E_FAIL_HEADER_SIZE            0x00000004ULL
#define APPEX_49E_FAIL_SECTION_COUNT          0x00000008ULL
#define APPEX_49E_FAIL_SECTION_TABLE          0x00000010ULL
#define APPEX_49E_FAIL_TEXT_MISSING           0x00000020ULL
#define APPEX_49E_FAIL_TIMER_MISSING          0x00000040ULL
#define APPEX_49E_FAIL_VMLAUNCH               0x00000080ULL
#define APPEX_49E_FAIL_EXIT_COUNT             0x00000100ULL
#define APPEX_49E_FAIL_SERIAL                 0x00000200ULL
#define APPEX_49E_FAIL_TIMER_HANDLER          0x00000400ULL
#define APPEX_49E_FAIL_EXCEPTION              0x00000800ULL
#define APPEX_49E_FAIL_VMRESUME               0x00001000ULL
#define APPEX_49E_FAIL_VMXOFF                 0x00002000ULL
#define APPEX_49E_FAIL_CR4                    0x00004000ULL
#define APPEX_49E_FAIL_IDT_VECTOR20_INVALID   0x00008000ULL
#define APPEX_49E_FAIL_IRET_RETURN_FAILED     0x00010000ULL
#define APPEX_49E_FAIL_FINAL_HLT_NOT_REACHED  0x00020000ULL
#define APPEX_49E_FAIL_SERIAL_MISMATCH        0x00040000ULL
#define APPEX_49E_FAIL_UNEXPECTED_EXCEPTION   0x00080000ULL

#define APPEX_49E_FLAG_HEADER_VALID           0x00000001ULL
#define APPEX_49E_FLAG_SECTION_TABLE_OK       0x00000002ULL
#define APPEX_49E_FLAG_TIMER_HANDLER_OK       0x00000004ULL
#define APPEX_49E_FLAG_RETURNED_AFTER_INT     0x00000008ULL
#define APPEX_49E_FLAG_SELF_INT20_EXECUTED    0x00000010ULL
#define APPEX_49E_FLAG_VMLAUNCH_OK            0x00000020ULL
#define APPEX_49E_FLAG_HLT_EXIT               0x00000040ULL
#define APPEX_49E_FLAG_FINAL_PASS             0x00000080ULL

typedef struct _APPEX_49E_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 Gates0x87D875873Blocked;
    UINT64 StableResultAbi;
    UINT64 NoPublicStructExpansion;
    UINT64 NoVmEntryInterruptInjection;
    UINT64 NoGuestRflagsForce;
    UINT64 PayloadSelfInt20Available;
    UINT64 TimerVector;
    UINT64 TimerHandlerPresent;
    UINT64 TimerHandlerUsesIretq;
    UINT64 IdtVector20Present;
    UINT64 GdtSelector10Valid;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49E_AUDIT_RESULT;
typedef APPEX_49E_AUDIT_RESULT *PAPPEX_49E_AUDIT_RESULT;

#define APPEX_49E_AUDIT_FAIL_RUNTIME                     0x00000001ULL
#define APPEX_49E_AUDIT_FAIL_GATES_NOT_BLOCKED           0x00000002ULL
#define APPEX_49E_AUDIT_FAIL_ABI_UNSTABLE                0x00000004ULL
#define APPEX_49E_AUDIT_FAIL_VM_ENTRY_INJECTION_DETECTED 0x00000008ULL
#define APPEX_49E_AUDIT_FAIL_RFLAGS_FORCE_DETECTED       0x00000010ULL
#define APPEX_49E_AUDIT_FAIL_PAYLOAD_MISSING             0x00000020ULL
#define APPEX_49E_AUDIT_FAIL_IDT_VECTOR20_MISSING        0x00000040ULL
#define APPEX_49E_AUDIT_FAIL_GDT_SELECTOR_INVALID        0x00000080ULL

#define APPEX_49E_AUDIT_FLAG_NO_RUNTIME                  0x00000001ULL
#define APPEX_49E_AUDIT_FLAG_GATES_BLOCKED               0x00000002ULL
#define APPEX_49E_AUDIT_FLAG_ABI_STABLE                  0x00000004ULL
#define APPEX_49E_AUDIT_FLAG_NO_VM_ENTRY_INJECTION       0x00000008ULL
#define APPEX_49E_AUDIT_FLAG_NO_RFLAGS_FORCE             0x00000010ULL
#define APPEX_49E_AUDIT_FLAG_PAYLOAD_AVAILABLE           0x00000020ULL
#define APPEX_49E_AUDIT_FLAG_IDT_VECTOR20_PRESENT        0x00000040ULL
#define APPEX_49E_AUDIT_FLAG_GDT_SELECTOR10_VALID        0x00000080ULL
#define APPEX_49E_AUDIT_FLAG_TIMER_HANDLER_IRETQ        0x00000100ULL
#define APPEX_49E_AUDIT_FLAG_FINAL_PASS                  0x00000200ULL

// ---- Fase 4.9F: Safe VM Entry INT20 Injection ----

typedef struct _APPEX_49F_SAFE_INT20_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 TextLoaded;
    UINT64 TimerHandlerLoaded;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 FinalExitReason;
    UINT64 FinalGuestRip;
    UINT64 GuestRflagsAtCpuid;
    UINT64 GuestIF;
    UINT64 GuestInterruptibilityAtCpuid;
    UINT64 GuestActivityStateAtCpuid;
    UINT64 SafetyChecksPassed;
    UINT64 InjectionPrepared;
    UINT64 VmEntryIntrInfo;
    UINT64 TimerHandlerReached;
    UINT64 ReturnedAfterInterrupt;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 InjectSkipReason;
    UINT64 VmInstructionError;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49F_SAFE_INT20_RESULT;
typedef APPEX_49F_SAFE_INT20_RESULT *PAPPEX_49F_SAFE_INT20_RESULT;

#define APPEX_49F_FAIL_HEADER_MAGIC              0x00000001ULL
#define APPEX_49F_FAIL_HEADER_VERSION            0x00000002ULL
#define APPEX_49F_FAIL_HEADER_SIZE               0x00000004ULL
#define APPEX_49F_FAIL_SECTION_COUNT             0x00000008ULL
#define APPEX_49F_FAIL_SECTION_TABLE             0x00000010ULL
#define APPEX_49F_FAIL_TEXT_MISSING              0x00000020ULL
#define APPEX_49F_FAIL_TIMER_MISSING             0x00000040ULL
#define APPEX_49F_FAIL_VMLAUNCH                  0x00000080ULL
#define APPEX_49F_FAIL_EXIT_COUNT                0x00000100ULL
#define APPEX_49F_FAIL_SERIAL                    0x00000200ULL
#define APPEX_49F_FAIL_TIMER_HANDLER             0x00000400ULL
#define APPEX_49F_FAIL_EXCEPTION                 0x00000800ULL
#define APPEX_49F_FAIL_VMRESUME                  0x00001000ULL
#define APPEX_49F_FAIL_VMXOFF                    0x00002000ULL
#define APPEX_49F_FAIL_CR4                       0x00004000ULL
#define APPEX_49F_FAIL_GUEST_IF_ZERO             0x00008000ULL
#define APPEX_49F_FAIL_INTERRUPTIBILITY_BLOCKED  0x00010000ULL
#define APPEX_49F_FAIL_GUEST_ACTIVITY_NOT_ACTIVE 0x00020000ULL
#define APPEX_49F_FAIL_IDT_VECTOR20_INVALID      0x00040000ULL
#define APPEX_49F_FAIL_GUEST_RSP_INVALID         0x00080000ULL
#define APPEX_49F_FAIL_VMWRITE_INTR_INFO         0x00100000ULL
#define APPEX_49F_FAIL_VMRESUME_AFTER_INJECT     0x00200000ULL
#define APPEX_49F_FAIL_RETURN_AFTER_INTERRUPT    0x00400000ULL
#define APPEX_49F_FAIL_SERIAL_MISMATCH           0x00800000ULL
#define APPEX_49F_FAIL_UNEXPECTED_EXCEPTION      0x01000000ULL

#define APPEX_49F_FLAG_HEADER_VALID              0x00000001ULL
#define APPEX_49F_FLAG_SECTION_TABLE_OK          0x00000002ULL
#define APPEX_49F_FLAG_TIMER_HANDLER_OK          0x00000004ULL
#define APPEX_49F_FLAG_SAFETY_CHECKS_PASSED      0x00000008ULL
#define APPEX_49F_FLAG_INJECTION_PREPARED        0x00000010ULL
#define APPEX_49F_FLAG_RETURNED_AFTER_INT        0x00000020ULL
#define APPEX_49F_FLAG_VMLAUNCH_OK               0x00000040ULL
#define APPEX_49F_FLAG_HLT_EXIT                  0x00000080ULL
#define APPEX_49F_FLAG_FINAL_PASS                0x00000100ULL

typedef struct _APPEX_49F_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 Gates0x87D875873Blocked;
    UINT64 SelfInt20PassRecorded;
    UINT64 StableResultAbi;
    UINT64 NoPublicStructExpansion;
    UINT64 Payload49FAvailable;
    UINT64 TimerHandlerSameAs49E;
    UINT64 NoGuestRflagsForce;
    UINT64 SingleInjectionOnly;
    UINT64 SafetyChecksBeforeInjection;
    UINT64 NoErrorCodeForTimer;
    UINT64 DiagnosticsUseHeap;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49F_AUDIT_RESULT;
typedef APPEX_49F_AUDIT_RESULT *PAPPEX_49F_AUDIT_RESULT;

#define APPEX_49F_AUDIT_FAIL_RUNTIME                    0x00000001ULL
#define APPEX_49F_AUDIT_FAIL_GATES_NOT_BLOCKED          0x00000002ULL
#define APPEX_49F_AUDIT_FAIL_ABI_UNSTABLE               0x00000004ULL
#define APPEX_49F_AUDIT_FAIL_NO_SAFETY_CHECKS           0x00000008ULL
#define APPEX_49F_AUDIT_FAIL_RFLAGS_FORCE_DETECTED      0x00000010ULL
#define APPEX_49F_AUDIT_FAIL_PAYLOAD_MISSING            0x00000020ULL

#define APPEX_49F_AUDIT_FLAG_NO_RUNTIME                 0x00000001ULL
#define APPEX_49F_AUDIT_FLAG_GATES_BLOCKED              0x00000002ULL
#define APPEX_49F_AUDIT_FLAG_ABI_STABLE                 0x00000004ULL
#define APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT      0x00000008ULL
#define APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE            0x00000010ULL
#define APPEX_49F_AUDIT_FLAG_PAYLOAD_AVAILABLE          0x00000020ULL
#define APPEX_49F_AUDIT_FLAG_FINAL_PASS                 0x00000040ULL

// ---- Fase 4.9G: STI-Enabled Safe VM Entry INT20 Injection ----
// Reuses APPEX_49F_SAFE_INT20_RESULT and APPEX_49F_AUDIT_RESULT structs.
// Failure/flags from 49F apply to 49G as well.

// ---- Fase 4.9H: Controlled Periodic INT20 Timer Ticks ----
#define APPEX_49H_MAX_TICKS 3

typedef struct _APPEX_49H_PERIODIC_INT20_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 TextLoaded;
    UINT64 TimerHandlerLoaded;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 FinalExitReason;
    UINT64 FinalGuestRip;
    UINT64 TimerTicksRequested;
    UINT64 TimerTicksDelivered;
    UINT64 TimerHandlerReachedCount;
    UINT64 ReturnedAfterInterruptCount;
    UINT64 TickGuestRflags[3];
    UINT64 TickGuestIF[3];
    UINT64 TickInterruptibility[3];
    UINT64 TickSafetyPassed[3];
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49H_PERIODIC_INT20_RESULT;
typedef APPEX_49H_PERIODIC_INT20_RESULT *PAPPEX_49H_PERIODIC_INT20_RESULT;

#define APPEX_49H_FAIL_TIMER_TICK_COUNT_MISMATCH   0x00000001ULL
#define APPEX_49H_FAIL_GUEST_IF_ZERO_ON_TICK       0x00000002ULL
#define APPEX_49H_FAIL_INTERRUPTIBILITY_BLOCKED     0x00000004ULL
#define APPEX_49H_FAIL_VMWRITE_INTR_INFO_ON_TICK    0x00000008ULL
#define APPEX_49H_FAIL_VMRESUME_AFTER_TICK          0x00000010ULL
#define APPEX_49H_FAIL_SERIAL_MISMATCH              0x00000020ULL
#define APPEX_49H_FAIL_EXCEPTION                    0x00000040ULL
#define APPEX_49H_FAIL_VMXOFF                       0x00000080ULL
#define APPEX_49H_FAIL_CR4                          0x00000100ULL

#define APPEX_49H_FLAG_HEADER_VALID                 0x00000001ULL
#define APPEX_49H_FLAG_VMLAUNCH_OK                  0x00000002ULL
#define APPEX_49H_FLAG_TICKS_DELIVERED              0x00000004ULL
#define APPEX_49H_FLAG_HANDLER_REACHED              0x00000008ULL
#define APPEX_49H_FLAG_HLT_EXIT                     0x00000010ULL
#define APPEX_49H_FLAG_FINAL_PASS                   0x00000020ULL

#define APPEX_49H_AUDIT_FAIL_RUNTIME                0x00000001ULL
#define APPEX_49H_AUDIT_FAIL_GATES_NOT_BLOCKED      0x00000002ULL

#define APPEX_49H_AUDIT_FLAG_NO_RUNTIME             0x00000001ULL
#define APPEX_49H_AUDIT_FLAG_GATES_BLOCKED          0x00000002ULL
#define APPEX_49H_AUDIT_FLAG_FINAL_PASS             0x00000004ULL

// ---- Fase 4.9I: Tick Driven Guest Loop ----

typedef struct _APPEX_49I_TICK_LOOP_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 HeaderValid;
    UINT64 SectionTableValid;
    UINT64 TextLoaded;
    UINT64 TimerHandlerLoaded;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 FinalExitReason;
    UINT64 FinalGuestRip;
    UINT64 TimerTicksRequested;
    UINT64 TimerTicksDelivered;
    UINT64 TickCounterFinal;
    UINT64 HandlerReachedCount;
    UINT64 ReturnedAfterAllTicks;
    UINT64 TickGuestRflags[3];
    UINT64 TickGuestIF[3];
    UINT64 TickInterruptibility[3];
    UINT64 TickSafetyPassed[3];
    UINT64 LoopExitReached;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49I_TICK_LOOP_RESULT;
typedef APPEX_49I_TICK_LOOP_RESULT *PAPPEX_49I_TICK_LOOP_RESULT;

#define APPEX_49I_FAIL_TICK_COUNTER_NOT_INCR  0x00000001ULL
#define APPEX_49I_FAIL_TICK_LOOP_TIMEOUT      0x00000002ULL
#define APPEX_49I_FAIL_TICKS_DELIVERED_MISMATCH 0x00000004ULL
#define APPEX_49I_FAIL_SERIAL_MISMATCH        0x00000008ULL
#define APPEX_49I_FAIL_FINAL_HLT_NOT_REACHED  0x00000010ULL
#define APPEX_49I_FAIL_EXCEPTION              0x00000020ULL
#define APPEX_49I_FAIL_VMXOFF                 0x00000040ULL

#define APPEX_49I_FLAG_HEADER_VALID           0x00000001ULL
#define APPEX_49I_FLAG_VMLAUNCH_OK            0x00000002ULL
#define APPEX_49I_FLAG_TICKS_DELIVERED        0x00000004ULL
#define APPEX_49I_FLAG_HANDLER_REACHED        0x00000008ULL
#define APPEX_49I_FLAG_LOOP_EXIT_OK           0x00000010ULL
#define APPEX_49I_FLAG_HLT_EXIT               0x00000020ULL
#define APPEX_49I_FLAG_FINAL_PASS             0x00000040ULL

// ---- Fase 4.9J: Tick Driven HLT Wake Loop ----
// Reuses APPEX_49I_TICK_LOOP_RESULT struct.

#define APPEX_49J_FAIL_HLT_TICK_LOOP_TIMEOUT     0x00000001ULL
#define APPEX_49J_FAIL_HLT_DONE_FLAG_NOT_SET     0x00000002ULL
#define APPEX_49J_FAIL_TICK_COUNTER_NOT_INCR     0x00000004ULL
#define APPEX_49J_FAIL_TICKS_DELIVERED_MISMATCH  0x00000008ULL
#define APPEX_49J_FAIL_FINAL_HLT_NOT_DETECTED    0x00000010ULL
#define APPEX_49J_FAIL_SERIAL_MISMATCH           0x00000020ULL
#define APPEX_49J_FAIL_VMRESUME_AFTER_HLT_TICK   0x00000040ULL
#define APPEX_49J_FAIL_EXCEPTION                 0x00000080ULL
#define APPEX_49J_FAIL_VMXOFF                    0x00000100ULL

#define APPEX_49J_FLAG_HLT_WAKE_OK               0x00000001ULL
#define APPEX_49J_FLAG_FINAL_HLT_DETECTED        0x00000002ULL
#define APPEX_49J_FLAG_FINAL_PASS                0x00000004ULL

// ---- Fase 4.9K: Programmable Virtual Timer ----

#define APPEX_49K_MAX_TARGET_TICKS  16

typedef struct _APPEX_49K_PROGRAMMABLE_TIMER_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetTicks;
    UINT64 TargetTicksWrittenValue;
    UINT64 PayloadSize;
    UINT64 VmlaunchSucceeded;
    UINT64 VmxoffSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 FinalExitReason;
    UINT64 TimerTicksRequested;
    UINT64 TimerTicksDelivered;
    UINT64 HandlerReachedCount;
    UINT64 TickCounterFinal;
    UINT64 DoneFlagFinal;
    UINT64 LoopExitReached;
    UINT64 ReturnedAfterAllTicks;
    UINT64 SerialLength;
    CHAR   SerialBuffer[32];
    UINT64 ChecksumUpdated;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_49K_PROGRAMMABLE_TIMER_RESULT;
typedef APPEX_49K_PROGRAMMABLE_TIMER_RESULT *PAPPEX_49K_PROGRAMMABLE_TIMER_RESULT;

#define APPEX_49K_FAIL_TARGET_TICKS_INVALID       0x00000001ULL
#define APPEX_49K_FAIL_TARGET_TICKS_NOT_WRITTEN   0x00000002ULL
#define APPEX_49K_FAIL_CHECKSUM_UPDATE             0x00000004ULL
#define APPEX_49K_FAIL_TICKS_DELIVERED_MISMATCH   0x00000008ULL
#define APPEX_49K_FAIL_TICK_COUNTER_FINAL_MISMATCH 0x00000010ULL
#define APPEX_49K_FAIL_LOOP_EXIT_NOT_REACHED      0x00000020ULL
#define APPEX_49K_FAIL_DONE_FLAG_NOT_SET          0x00000040ULL
#define APPEX_49K_FAIL_SERIAL_MISMATCH            0x00000080ULL
#define APPEX_49K_FAIL_FINAL_HLT_NOT_DETECTED     0x00000100ULL
#define APPEX_49K_FAIL_PROGRAMMABLE_TIMER_TIMEOUT  0x00000200ULL

#define APPEX_49K_FLAG_FINAL_PASS                 0x00000001ULL
#define APPEX_49K_FLAG_VMLAUNCH_OK                0x00000002ULL
#define APPEX_49K_FLAG_VMXOFF_OK                  0x00000004ULL
#define APPEX_49K_FLAG_TICKS_OK                   0x00000008ULL

// ---- Fase 4.9L: Virtual IRQ Controller ----
#define APPEX_49L_IRQ_TIMER  0

typedef struct _APPEX_49L_VIRQ_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 TargetTicks;
    UINT64 VmlaunchSucceeded; UINT64 VmxoffSucceeded;
    UINT64 ExitCount; UINT64 VmresumeCount; UINT64 FinalExitReason;
    UINT64 TimerTicksDelivered;
    UINT64 VirtualIrqRaisedCount; UINT64 VirtualIrqInjectedCount;
    UINT64 HandlerReachedCount; UINT64 LoopExitReached; UINT64 ReturnedAfterAll;
    UINT64 SerialLength; CHAR SerialBuffer[32];
    UINT64 VirqPendingMap; UINT64 VirqVector;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49L_VIRQ_RESULT;
typedef APPEX_49L_VIRQ_RESULT *PAPPEX_49L_VIRQ_RESULT;

#define APPEX_49L_FAIL_VIRQ_NOT_RAISED      0x00000001ULL
#define APPEX_49L_FAIL_VIRQ_NOT_INJECTED    0x00000002ULL
#define APPEX_49L_FAIL_TICKS_MISMATCH       0x00000004ULL
#define APPEX_49L_FAIL_SERIAL_MISMATCH      0x00000008ULL
#define APPEX_49L_FAIL_HLT_FINAL_MISSING    0x00000010ULL
#define APPEX_49L_FLAG_FINAL_PASS           0x00000001ULL

// ---- Fase 4.9M: Minimal Local APIC Timer ----

typedef struct _APPEX_49M_VLAPIC_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 TargetTicks;
    UINT64 VlapicEnabled; UINT64 VlapicTimerVector; UINT64 VlapicInitialCount;
    UINT64 VlapicCurrentCountFinal; UINT64 VlapicTicksGenerated;
    UINT64 VirtualIrqRaisedCount; UINT64 VirtualIrqInjectedCount;
    UINT64 TimerTicksDelivered; UINT64 HandlerReachedCount;
    UINT64 LoopExitReached; UINT64 DoneFlagFinal; UINT64 ReturnedAfterAll;
    UINT64 SerialLength; CHAR SerialBuffer[32];
    UINT64 VmlaunchSucceeded; UINT64 VmxoffSucceeded;
    UINT64 ExitCount; UINT64 VmresumeCount; UINT64 FinalExitReason;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49M_VLAPIC_RESULT;
typedef APPEX_49M_VLAPIC_RESULT *PAPPEX_49M_VLAPIC_RESULT;

#define APPEX_49M_FAIL_VLAPIC_NOT_ENABLED     0x00000001ULL
#define APPEX_49M_FAIL_VLAPIC_TICKS_MISMATCH  0x00000002ULL
#define APPEX_49M_FAIL_VIRQ_MISMATCH          0x00000004ULL
#define APPEX_49M_FAIL_SERIAL                 0x00000008ULL
#define APPEX_49M_FAIL_HLT_FINAL              0x00000010ULL
#define APPEX_49M_FLAG_FINAL_PASS             0x00000001ULL

// ---- Fase 4.9N: PIT IRQ0 to vLAPIC Bridge ----

#define APPEX_49N_FAIL_VPIT_NOT_ENABLED       0x00000001ULL
#define APPEX_49N_FAIL_VPIT_TICKS_MISMATCH    0x00000002ULL
#define APPEX_49N_FAIL_VLAPIC_MISMATCH        0x00000004ULL
#define APPEX_49N_FAIL_VIRQ_MISMATCH          0x00000008ULL
#define APPEX_49N_FLAG_FINAL_PASS             0x00000001ULL

// ---- Fase 4.9O: PIT I/O Ports ----
#define APPEX_49O_FAIL_PIT_NOT_PROGRAMMED     0x00000001ULL

// ---- Fase 4.9Q: PIC I/O Ports ----
typedef struct _APPEX_49Q_PIC_IO_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 PicInitializedByGuest; UINT64 PicIcw1; UINT64 PicIcw2BaseVector;
    UINT64 PicIcw3; UINT64 PicIcw4; UINT64 PicMask;
    UINT64 PicCmdPortCount; UINT64 PicDataPortCount; UINT64 PicEoiCount;
    UINT64 PitProgrammedByGuest; UINT64 PitCommandValue; UINT64 PitReloadValue;
    UINT64 PitPort43Count; UINT64 PitPort40Count;
    UINT64 vPitIrq0RaisedCount; UINT64 vPicIrq0DeliveredCount;
    UINT64 vLapicTicksGenerated; UINT64 VirtualIrqInjectedCount;
    UINT64 HandlerReachedCount; UINT64 TickCounterFinal;
    UINT64 DoneFlagFinal; UINT64 LoopExitReached; UINT64 ReturnedAfterAll;
    UINT64 SerialLength; CHAR SerialBuffer[32];
    UINT64 VmlaunchSucceeded; UINT64 VmxoffSucceeded;
    UINT64 ExitCount; UINT64 VmresumeCount; UINT64 FinalExitReason;
    UINT64 FailureMask; UINT64 Flags;
} APPEX_49Q_PIC_IO_RESULT;
typedef APPEX_49Q_PIC_IO_RESULT *PAPPEX_49Q_PIC_IO_RESULT;
#define APPEX_49Q_FAIL_PIC_NOT_INIT        0x00000001ULL
#define APPEX_49Q_FAIL_PIT_NOT_PROGRAMMED  0x00000002ULL
#define APPEX_49Q_FAIL_TICKS_MISMATCH      0x00000004ULL
#define APPEX_49Q_FLAG_FINAL_PASS          0x00000001ULL

// ---- Fase 4.9Q-FIX7: I/O Trace Diagnostic ----
#define APPEX_49Q_IO_TRACE_MAX 64
typedef struct _APPEX_49Q_IO_TRACE_ENTRY {
    UINT64 Port; UINT64 Value8; UINT64 RaxAtEntry;
} APPEX_49Q_IO_TRACE_ENTRY;
typedef struct _APPEX_49Q_IO_TRACE_RESULT {
    UINT32 Size; UINT32 Version;
    UINT64 TraceCount;
    APPEX_49Q_IO_TRACE_ENTRY Entries[64];
    UINT64 CleanSerialLen;
    UINT64 CleanSerial[32];
} APPEX_49Q_IO_TRACE_RESULT;
typedef APPEX_49Q_IO_TRACE_RESULT *PAPPEX_49Q_IO_TRACE_RESULT;

typedef struct _APPEX_GUEST_PAYLOAD_HEADER {
    UINT32 Magic;
    UINT16 Version;
    UINT16 HeaderSize;
    UINT32 PayloadSize;
    UINT32 TotalSize;
    UINT64 EntryGpa;
    UINT64 LoadGpa;
    UINT64 StackGpa;
    UINT64 HandlerGpa;
    UINT64 GdtGpa;
    UINT64 IdtGpa;
    UINT64 PageTablesGpa;
    UINT64 PfTestGla;
    UINT64 ExpectedMagic;
    UINT32 Flags;
    UINT32 Checksum32;
    UINT8  Sha256[32];
} APPEX_GUEST_PAYLOAD_HEADER;
typedef APPEX_GUEST_PAYLOAD_HEADER *PAPPEX_GUEST_PAYLOAD_HEADER;

typedef struct _APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 TargetCpu;
    UINT64 HeaderValid;
    UINT64 PayloadLoaded;
    UINT64 PayloadSize;
    UINT64 EntryGpa;
    UINT64 LoadGpa;
    UINT64 ChecksumMatches;
    UINT64 VmlaunchExecuted;
    UINT64 VmlaunchSucceeded;
    UINT64 ExitCount;
    UINT64 VmresumeCount;
    UINT64 MaxVmresumeLimit;
    UINT64 SerialBufferLength;
    UCHAR SerialBuffer[16];
    UINT64 CpuidExitSeen;
    UINT64 CpuidLeaf0Seen;
    UINT64 RdmsrExitSeen;
    UINT64 RdmsrIndex;
    UINT64 RdmsrValue;
    UINT64 WrmsrExitSeen;
    UINT64 WrmsrIndex;
    UINT64 WrmsrValue;
    UINT64 PageFaultSeen;
    UINT64 PageFaultInjected;
    UINT64 PfLinearAddress;
    UINT64 PfHandlerReached;
    UINT64 HandlerMagicRax;
    UINT64 ExpectedMagicRax;
    UINT64 MagicMatches;
    UINT64 FinalExitReason;
    UINT64 FinalExitReasonBasic;
    UINT64 FinalGuestRip;
    UINT64 VmEntryIntrInfo;
    UINT64 VmEntryExceptionErrorCode;
    UINT64 VmInstructionErrorAfterLaunch;
    UINT64 VmInstructionErrorAfterResume;
    UINT64 VmxoffSucceeded;
    UINT64 Cr4Original;
    UINT64 Cr4Restored;
    // Fase 4.8U-FIX2: dynamic expected serial
    UINT64 ExpectedSerialLength;
    UCHAR ExpectedSerial[16];
    UINT64 SerialMatches;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT;
typedef APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT *PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT;

#define APPEX_48T_FAIL_HEADER_MAGIC         0x00000001ULL
#define APPEX_48T_FAIL_HEADER_VERSION       0x00000002ULL
#define APPEX_48T_FAIL_HEADER_SIZE          0x00000004ULL
#define APPEX_48T_FAIL_HEADER_TOTAL         0x00000008ULL
#define APPEX_48T_FAIL_PAYLOAD_SIZE         0x00000010ULL
#define APPEX_48T_FAIL_CHECKSUM             0x00000020ULL
#define APPEX_48T_FAIL_ENTRY                0x00000040ULL
#define APPEX_48T_FAIL_LAYOUT               0x00000080ULL
#define APPEX_48T_FAIL_VMLAUNCH             0x00000100ULL
#define APPEX_48T_FAIL_EXIT_COUNT           0x00000200ULL
#define APPEX_48T_FAIL_SERIAL               0x00000400ULL
#define APPEX_48T_FAIL_CPUID                0x00000800ULL
#define APPEX_48T_FAIL_RDMSR                0x00001000ULL
#define APPEX_48T_FAIL_WRMSR                0x00002000ULL
#define APPEX_48T_FAIL_PF                   0x00004000ULL
#define APPEX_48T_FAIL_INJECTION            0x00008000ULL
#define APPEX_48T_FAIL_HANDLER              0x00010000ULL
#define APPEX_48T_FAIL_MAGIC                0x00020000ULL
#define APPEX_48T_FAIL_FINAL_HLT            0x00040000ULL
#define APPEX_48T_FAIL_VMRESUME             0x00080000ULL
#define APPEX_48T_FAIL_VMXOFF               0x00100000ULL
#define APPEX_48T_FAIL_CR4                  0x00200000ULL
#define APPEX_48T_FAIL_EXCEPTION            0x00400000ULL

#define APPEX_48T_FLAG_HEADER_VALID         0x00000001ULL
#define APPEX_48T_FLAG_PAYLOAD_LOADED       0x00000002ULL
#define APPEX_48T_FLAG_CHECKSUM_OK          0x00000004ULL
#define APPEX_48T_FLAG_VMLAUNCH_OK          0x00000008ULL
#define APPEX_48T_FLAG_SERIAL_LCMH          0x00000010ULL
#define APPEX_48T_FLAG_SERIAL_UCMH          0x00000800ULL
#define APPEX_48T_FLAG_CPUID_OK             0x00000020ULL
#define APPEX_48T_FLAG_MSR_OK               0x00000040ULL
#define APPEX_48T_FLAG_PF_INJECTED          0x00000080ULL
#define APPEX_48T_FLAG_HANDLER_REACHED      0x00000100ULL
#define APPEX_48T_FLAG_HLT_EXIT             0x00000200ULL
#define APPEX_48T_FLAG_FINAL_PASS           0x00000400ULL

typedef struct _APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 HeaderLoaderAvailable;
    UINT64 MagicValidation;
    UINT64 VersionValidation;
    UINT64 SizeValidation;
    UINT64 EntryValidation;
    UINT64 LayoutConflictCheck;
    UINT64 ChecksumValidation;
    UINT64 FlightRecorderV2Enabled;
    UINT64 AutopilotEnabled;
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT;
typedef APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT *PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT;

#define APPEX_48T_AUDIT_FAIL_RUNTIME        0x00000001ULL
#define APPEX_48T_AUDIT_FAIL_LOADER         0x00000002ULL
#define APPEX_48T_AUDIT_FAIL_MAGIC          0x00000004ULL
#define APPEX_48T_AUDIT_FAIL_VERSION        0x00000008ULL
#define APPEX_48T_AUDIT_FAIL_SIZE           0x00000010ULL
#define APPEX_48T_AUDIT_FAIL_ENTRY          0x00000020ULL
#define APPEX_48T_AUDIT_FAIL_LAYOUT         0x00000040ULL
#define APPEX_48T_AUDIT_FAIL_CHECKSUM       0x00000080ULL
#define APPEX_48T_AUDIT_FAIL_RECORDER       0x00000100ULL
#define APPEX_48T_AUDIT_FAIL_AUTOPILOT      0x00000200ULL

#define APPEX_48T_AUDIT_FLAG_NO_RUNTIME     0x00000001ULL
#define APPEX_48T_AUDIT_FLAG_HEADER_READY   0x00000002ULL
#define APPEX_48T_AUDIT_FLAG_RECORDER_OK    0x00000004ULL
#define APPEX_48T_AUDIT_FLAG_FINAL_PASS     0x00000008ULL

// Fase 4.8U-BSOD1: toolchain payload forensics audit no-runtime
typedef struct _APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT {
    UINT32 Size;
    UINT32 Version;
    UINT64 Runtime;
    UINT64 Vmxon;
    UINT64 Vmlaunch;
    UINT64 Vmresume;
    UINT64 PayloadFileLoaded;
    UINT64 HeaderValid;
    UINT64 ChecksumMatches;
    UINT64 PayloadSize;
    UINT64 ExpectedSerial[2];       // 'UCMH\0\0\0\0' as two UINT64
    UINT64 HandlerGpaValid;
    UINT64 HandlerBytesPresent;
    UINT64 HandlerDoesNotOverlapPayload;
    UINT64 PfHandlerTargetMatchesIdt;
    UINT64 LayoutNoConflict;
    UINT64 Gate0x862BlockedAfterCrash;
    // 4.8U-FIX1: Imm64 encoding validation fields
    UINT64 PfMovRaxImm64EncodingPresent;
    UINT64 PfMovRaxImm64BytesMatch;
    UINT64 PfLoadInstructionPresent;
    UINT64 PfSequenceMatches48T;
    UINT64 PfInstructionOffset;      // byte offset of mov rax,0x7000 in payload
    UINT64 ExpectedPfRip;            // expected RIP after fix (handlerGpa + 17)
    UINT64 FailureMask;
    UINT64 Flags;
} APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT;
typedef APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT *PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT;

#define APPEX_48U_AUDIT_FAIL_RUNTIME            0x00000001ULL
#define APPEX_48U_AUDIT_FAIL_LOADER             0x00000002ULL
#define APPEX_48U_AUDIT_FAIL_HEADER             0x00000004ULL
#define APPEX_48U_AUDIT_FAIL_CHECKSUM           0x00000008ULL
#define APPEX_48U_AUDIT_FAIL_HANDLER_GPA        0x00000010ULL
#define APPEX_48U_AUDIT_FAIL_HANDLER_BYTES      0x00000020ULL
#define APPEX_48U_AUDIT_FAIL_HANDLER_OVERLAP    0x00000040ULL
#define APPEX_48U_AUDIT_FAIL_HANDLER_IDT        0x00000080ULL
#define APPEX_48U_AUDIT_FAIL_LAYOUT             0x00000100ULL
#define APPEX_48U_AUDIT_FAIL_GATE               0x00000200ULL
#define APPEX_48U_AUDIT_FAIL_IMM64_ENCODING     0x00000400ULL
#define APPEX_48U_AUDIT_FAIL_IMM64_BYTES        0x00000800ULL
#define APPEX_48U_AUDIT_FAIL_LOAD_INSTR         0x00001000ULL
#define APPEX_48U_AUDIT_FAIL_48T_SEQUENCE       0x00002000ULL

#define APPEX_48U_AUDIT_FLAG_NO_RUNTIME         0x00000001ULL
#define APPEX_48U_AUDIT_FLAG_PAYLOAD_READY      0x00000002ULL
#define APPEX_48U_AUDIT_FLAG_HANDLER_OK         0x00000004ULL
#define APPEX_48U_AUDIT_FLAG_LAYOUT_OK          0x00000008ULL
#define APPEX_48U_AUDIT_FLAG_GATE_BLOCKED       0x00000010ULL
#define APPEX_48U_AUDIT_FLAG_IMM64_OK           0x00000020ULL
#define APPEX_48U_AUDIT_FLAG_48T_SEQUENCE_OK    0x00000040ULL
#define APPEX_48U_AUDIT_FLAG_FINAL_PASS         0x00000080ULL

// ASM helpers (implementados em vmx_helpers.asm)
void AppexAsmReadGdtr(PAPPEX_DTR Dtr);
void AppexAsmReadIdtr(PAPPEX_DTR Dtr);
void AppexAsmReadTr(PUSHORT Selector);
USHORT AppexAsmReadCs(void);
USHORT AppexAsmReadSs(void);
USHORT AppexAsmReadDs(void);
USHORT AppexAsmReadEs(void);
USHORT AppexAsmReadFs(void);
USHORT AppexAsmReadGs(void);
void AppexAsmReadLdtr(PUSHORT Selector);
void AppexVmexitStubAsm(void);  // HOST_RIP target for VMEXIT
void AppexVmexitSafeStubAsm(void);  // safe diagnostic HOST_RIP target
void AppexVmexitStage0StubAsm(void);  // Fase 4.5G: VMEXIT minimo absoluto
void AppexVmexitStage0ANoVmxoffStubAsm(void);  // Fase 4.5K: VMEXIT stub without VMXOFF
void AppexVmexitStage0BVmxoffStubAsm(void);    // Fase 4.5L: VMEXIT stub with VMXOFF + CR4.VMXE clear
void AppexVmexitStage0CRestoreStateStubAsm(void); // Fase 4.5M: VMEXIT stub restores CR8/RFLAGS
void AppexVmexitStage1ExitReasonStubAsm(void); // Fase 4.5N: VMEXIT stub reads VM_EXIT_REASON
void AppexVmexitStage2AdvanceRipStubAsm(void); // Fase 4.5O: VMEXIT stub advances GUEST_RIP, no VMRESUME
void AppexVmlaunchFirstCpuidExitStub(void); // Fase 4.8A: First VMLAUNCH CPUID exit ASM stub
void Appex48dFirstVmresumeCpuidHltStub(void); // Fase 4.8D: CPUID exit, one VMRESUME, HLT exit
void Appex48eLimitedVmexitLoopCpuidCpuidHltStub(void); // Fase 4.8E: CPUID, CPUID, HLT limited loop
void Appex48fCpuidEmulationBasicStub(void); // Fase 4.8F: CPUID emulation with GPR save/restore + VMRESUME
void Appex48gCpuidMultiLeafStub(void); // Fase 4.8G: CPUID multi-leaf with C handler call
void Appex48hBasicRdmsrStub(void); // Fase 4.8H: RDMSR emulation with one VMRESUME
void Appex48iBasicWrmsrStub(void); // Fase 4.8I: WRMSR emulation with one VMRESUME
void Appex48jBasicCr3AccessStub(void); // Fase 4.8J: MOV CR3,RAX emulation with one VMRESUME
void Appex48kBasicCr0Cr4AccessStub(void); // Fase 4.8K: MOV CR4/CR0,RAX emulation with one VMRESUME
void Appex48lBasicEptViolationHandlerStub(void); // Fase 4.8L: EPT violation handler, zero VMRESUME
void Appex48mEptMapOnDemandResumeStub(void); // Fase 4.8M: EPT map-on-demand with one VMRESUME
void Appex48nBasicIoPortSerialCom1Stub(void); // Fase 4.8N: I/O port serial COM1 handler with one VMRESUME
void Appex48oBasicCom1UartInOutStub(void); // Fase 4.8O: COM1 UART IN OUT emulation with 2 VMRESUMEs
void Appex48pBasicExceptionPfDecodeStub(void); // Fase 4.8P: #PF exception/NMI decode, zero VMRESUME
void Appex48qBasicPfInjectionStub(void); // Fase 4.8Q: inject #PF into guest handler with one VMRESUME
void Appex48rMinimalGuestKernelHarnessStub(void); // Fase 4.8R: minimal guest kernel harness
void AppexGuestCpuidCodeAsm(void);  // Fase 4.5I: guest code in executable driver .text
UCHAR AppexVmlaunchSafeEnterAsm(void);  // safe ASM VMLAUNCH trampoline
UCHAR AppexAsmVmxOffStatus(void);
UCHAR AppexAsmInvept(ULONG64 Type, PVOID Descriptor);  // INVEPT wrapper
// VMLAUNCH handler (chamado pelo ASM stub apos VMEXIT)
void AppexVmExitHandler(PAPPEX_VMLAUNCH_RESULT Result);
void AppexVmexitSafeCapture(void);
// Globals exported to ASM (Stage0)
extern UINT64 g_SafeStageMarker;
extern UINT64 g_SafeStageVmxoffStatus;
extern volatile UINT64 g_Stage0Breadcrumb;
extern volatile UINT64 g_Stage0LastCpu;
extern volatile UINT64 g_Stage0LaunchStatus;
extern volatile UINT64 g_Stage0VmxoffStatus;
extern volatile UINT64 g_Stage0HostRip;
extern volatile UINT64 g_Stage0HostRsp;
extern volatile UINT64 g_Stage0GuestRip;
extern volatile UINT64 g_Stage0GuestRsp;
extern volatile UINT64 g_VmlaunchSavedCr8;
extern volatile UINT64 g_VmlaunchSavedRflags;
extern volatile UINT64 g_VmlaunchCr8BeforeReturn;
extern volatile UINT64 g_VmlaunchCr8AfterRestore;
extern volatile UINT64 g_VmlaunchRflagsBeforeRestore;
extern volatile UINT64 g_VmlaunchRflagsAfterRestore;
extern volatile UINT64 g_Stage1ExitReason;
extern volatile UINT64 g_Stage1ExitQualification;
extern volatile UINT64 g_Stage1InstructionLen;
extern volatile UINT64 g_Stage1GuestRip;
extern volatile UINT64 g_Stage1GuestRsp;
extern volatile UINT64 g_Stage1VmreadStatusExitReason;
extern volatile UINT64 g_Stage1VmreadStatusInstructionLen;
extern volatile UINT64 g_Stage1VmreadStatusExitQualification;
extern volatile UINT64 g_Stage1VmreadStatusGuestRip;
extern volatile UINT64 g_Stage1VmreadStatusGuestRsp;
extern volatile UINT64 g_Stage2ExitReason;
extern volatile UINT64 g_Stage2InstructionLen;
extern volatile UINT64 g_Stage2GuestRipBefore;
extern volatile UINT64 g_Stage2GuestRipExpected;
extern volatile UINT64 g_Stage2GuestRipAfterVmwrite;
extern volatile UINT64 g_Stage2VmreadStatusExitReason;
extern volatile UINT64 g_Stage2VmreadStatusInstructionLen;
extern volatile UINT64 g_Stage2VmreadStatusGuestRipBefore;
extern volatile UINT64 g_Stage2VmwriteStatusGuestRip;
extern volatile UINT64 g_Stage2VmreadStatusGuestRipAfter;

// Fase 4.8A: First VMLAUNCH CPUID exit globals (exported to ASM stub)
extern volatile UINT64 g_FirstLaunchExitReason;
extern volatile UINT64 g_FirstLaunchExitQualification;
extern volatile UINT64 g_FirstLaunchGuestRip;
extern volatile UINT64 g_FirstLaunchGuestRsp;
extern volatile UINT64 g_FirstLaunchGuestRflags;
extern volatile UINT64 g_FirstLaunchInstructionLen;
extern volatile UINT64 g_FirstLaunchVmxoffStatus;
extern volatile UINT64 g_FirstLaunchVmreadStatus;
extern volatile UINT64 g_FirstLaunchPhase;

extern volatile UINT64 g_48dExitCount;
extern volatile UINT64 g_48dFirstExitReason;
extern volatile UINT64 g_48dFirstInstructionLen;
extern volatile UINT64 g_48dGuestRipBeforeAdvance;
extern volatile UINT64 g_48dGuestRipAfterAdvance;
extern volatile UINT64 g_48dGuestRipReadbackAfterWrite;
extern volatile UINT64 g_48dGuestRipReadbackMatchesTarget;
extern volatile UINT64 g_48dVmreadGuestRipAfterWriteStatus;
extern volatile UINT64 g_48dVmwriteGuestRipStatus;
extern volatile UINT64 g_48dVmresumeStatus;
extern volatile UINT64 g_48dVmresumeCount;
extern volatile UINT64 g_48dSecondExitReason;
extern volatile UINT64 g_48dSecondInstructionLen;
extern volatile UINT64 g_48dFinalGuestRip;
extern volatile UINT64 g_48dFinalGuestRsp;
extern volatile UINT64 g_48dFinalGuestRflags;
extern volatile UINT64 g_48dVmInstructionErrorAfterResume;
extern volatile UINT64 g_48dFinalVmclearStatus;
extern volatile UINT64 g_48dVmxoffStatus;
extern volatile UINT64 g_48dVmcsPa;

extern volatile UINT64 g_48eExitCount;
extern volatile UINT64 g_48eVmresumeCount;
extern volatile UINT64 g_48eExitReason[4];
extern volatile UINT64 g_48eExitInstructionLen[4];
extern volatile UINT64 g_48eExitRipBeforeAdvance[4];
extern volatile UINT64 g_48eExitRipTarget[4];
extern volatile UINT64 g_48eExitRipReadbackAfterWrite[4];
extern volatile UINT64 g_48eExitRipReadbackMatchesTarget[4];
extern volatile UINT64 g_48eVmwriteGuestRipStatus[4];
extern volatile UINT64 g_48eVmreadGuestRipAfterWriteStatus[4];
extern volatile UINT64 g_48eVmresumeStatus;
extern volatile UINT64 g_48eVmInstructionErrorAfterResume;
extern volatile UINT64 g_48eFinalVmclearStatus;
extern volatile UINT64 g_48eVmxoffStatus;
extern volatile UINT64 g_48eVmcsPa;

extern volatile UINT64 g_48gExitCount;
extern volatile UINT64 g_48gCpuidExitCount;
extern volatile UINT64 g_48gVmresumeCount;
extern volatile UINT64 g_48gExitReason[4];
extern volatile UINT64 g_48gExitInstructionLen[4];
extern volatile UINT64 g_48gExitRip[4];
extern volatile UINT64 g_48gCpuidInputEax[4];
extern volatile UINT64 g_48gCpuidInputEcx[4];
extern volatile UINT64 g_48gCpuidOutputEax[4];
extern volatile UINT64 g_48gCpuidOutputEbx[4];
extern volatile UINT64 g_48gCpuidOutputEcx[4];
extern volatile UINT64 g_48gCpuidOutputEdx[4];
extern volatile UINT64 g_48gRipTarget[4];
extern volatile UINT64 g_48gRipReadback[4];
extern volatile UINT64 g_48gRipReadbackMatchesTarget[4];
extern volatile UINT64 g_48gVmwriteGuestRipStatus[4];
extern volatile UINT64 g_48gVmreadGuestRipAfterWriteStatus[4];
extern volatile UINT64 g_48gVmresumeStatus;
extern volatile UINT64 g_48gVmInstructionErrorAfterResume;
extern volatile UINT64 g_48gFinalVmclearStatus;
extern volatile UINT64 g_48gVmxoffStatus;
extern volatile UINT64 g_48gVmcsPa;

extern volatile UINT64 g_48hExitCount;
extern volatile UINT64 g_48hVmresumeCount;
extern volatile UINT64 g_48hFirstExitReason;
extern volatile UINT64 g_48hFirstInstLen;
extern volatile UINT64 g_48hMsrIndex;
extern volatile UINT64 g_48hMsrValue;
extern volatile UINT64 g_48hMsrOutputEax;
extern volatile UINT64 g_48hMsrOutputEdx;
extern volatile UINT64 g_48hGuestRipBefore;
extern volatile UINT64 g_48hGuestRipTarget;
extern volatile UINT64 g_48hGuestRipReadback;
extern volatile UINT64 g_48hGuestRipMatch;
extern volatile UINT64 g_48hVmwriteStatus;
extern volatile UINT64 g_48hVmreadStatus;
extern volatile UINT64 g_48hVmresumeStatus;
extern volatile UINT64 g_48hSecondExitReason;
extern volatile UINT64 g_48hSecondInstLen;
extern volatile UINT64 g_48hFinalGuestRip;
extern volatile UINT64 g_48hVmInstructionErrorAfterResume;
extern volatile UINT64 g_48hFinalVmclearStatus;
extern volatile UINT64 g_48hVmxoffStatus;
extern volatile UINT64 g_48hVmcsPa;

extern volatile UINT64 g_48iExitCount;
extern volatile UINT64 g_48iVmresumeCount;
extern volatile UINT64 g_48iFirstExitReason;
extern volatile UINT64 g_48iFirstInstLen;
extern volatile UINT64 g_48iMsrIndex;
extern volatile UINT64 g_48iMsrInputEax;
extern volatile UINT64 g_48iMsrInputEdx;
extern volatile UINT64 g_48iMsrWrittenValue;
extern volatile UINT64 g_48iGuestRipBefore;
extern volatile UINT64 g_48iGuestRipTarget;
extern volatile UINT64 g_48iGuestRipReadback;
extern volatile UINT64 g_48iGuestRipMatch;
extern volatile UINT64 g_48iVmwriteStatus;
extern volatile UINT64 g_48iVmreadStatus;
extern volatile UINT64 g_48iVmresumeStatus;
extern volatile UINT64 g_48iSecondExitReason;
extern volatile UINT64 g_48iSecondInstLen;
extern volatile UINT64 g_48iFinalGuestRip;
extern volatile UINT64 g_48iVmInstructionErrorAfterResume;
extern volatile UINT64 g_48iFinalVmclearStatus;
extern volatile UINT64 g_48iVmxoffStatus;
extern volatile UINT64 g_48iVmcsPa;

extern volatile UINT64 g_48jExitCount;
extern volatile UINT64 g_48jVmresumeCount;
extern volatile UINT64 g_48jFirstExitReason;
extern volatile UINT64 g_48jFirstExitQualification;
extern volatile UINT64 g_48jCrNumber;
extern volatile UINT64 g_48jCrAccessType;
extern volatile UINT64 g_48jCrAccessGpr;
extern volatile UINT64 g_48jCr3InputValue;
extern volatile UINT64 g_48jEmulatedGuestCr3;
extern volatile UINT64 g_48jFirstInstLen;
extern volatile UINT64 g_48jGuestRipBefore;
extern volatile UINT64 g_48jGuestRipTarget;
extern volatile UINT64 g_48jGuestRipReadback;
extern volatile UINT64 g_48jGuestRipMatch;
extern volatile UINT64 g_48jVmwriteStatus;
extern volatile UINT64 g_48jVmreadStatus;
extern volatile UINT64 g_48jVmresumeStatus;
extern volatile UINT64 g_48jSecondExitReason;
extern volatile UINT64 g_48jSecondInstLen;
extern volatile UINT64 g_48jFinalGuestRip;
extern volatile UINT64 g_48jVmInstructionErrorAfterResume;
extern volatile UINT64 g_48jFinalVmclearStatus;
extern volatile UINT64 g_48jVmxoffStatus;
extern volatile UINT64 g_48jVmcsPa;

extern volatile UINT64 g_48kExitCount;
extern volatile UINT64 g_48kVmresumeCount;
extern volatile UINT64 g_48kFirstExitReason;
extern volatile UINT64 g_48kFirstExitQualification;
extern volatile UINT64 g_48kCrNumber;
extern volatile UINT64 g_48kCrAccessType;
extern volatile UINT64 g_48kCrAccessGpr;
extern volatile UINT64 g_48kCrInputValue;
extern volatile UINT64 g_48kEmulatedGuestCr0;
extern volatile UINT64 g_48kEmulatedGuestCr4;
extern volatile UINT64 g_48kFirstInstLen;
extern volatile UINT64 g_48kGuestRipBefore;
extern volatile UINT64 g_48kGuestRipTarget;
extern volatile UINT64 g_48kGuestRipReadback;
extern volatile UINT64 g_48kGuestRipMatch;
extern volatile UINT64 g_48kVmwriteStatus;
extern volatile UINT64 g_48kVmreadStatus;
extern volatile UINT64 g_48kVmresumeStatus;
extern volatile UINT64 g_48kSecondExitReason;
extern volatile UINT64 g_48kSecondInstLen;
extern volatile UINT64 g_48kFinalGuestRip;
extern volatile UINT64 g_48kVmInstructionErrorAfterResume;
extern volatile UINT64 g_48kFinalVmclearStatus;
extern volatile UINT64 g_48kVmxoffStatus;
extern volatile UINT64 g_48kVmcsPa;

extern volatile UINT64 g_48lExitCount;
extern volatile UINT64 g_48lVmresumeCount;
extern volatile UINT64 g_48lFirstExitReason;
extern volatile UINT64 g_48lFirstExitQualification;
extern volatile UINT64 g_48lEptViolationRead;
extern volatile UINT64 g_48lEptViolationWrite;
extern volatile UINT64 g_48lEptViolationExecute;
extern volatile UINT64 g_48lEptReadable;
extern volatile UINT64 g_48lEptWritable;
extern volatile UINT64 g_48lEptExecutable;
extern volatile UINT64 g_48lGuestPhysicalAddress;
extern volatile UINT64 g_48lGuestLinearAddress;
extern volatile UINT64 g_48lGuestLinearAddressValid;
extern volatile UINT64 g_48lGuestRip;
extern volatile UINT64 g_48lFirstInstLen;
extern volatile UINT64 g_48lExpectedViolation;
extern volatile UINT64 g_48lControlledStop;
extern volatile UINT64 g_48lVmInstructionErrorAfterResume;
extern volatile UINT64 g_48lFinalVmclearStatus;
extern volatile UINT64 g_48lVmxoffStatus;
extern volatile UINT64 g_48lVmcsPa;

extern volatile UINT64 g_48mExitCount;
extern volatile UINT64 g_48mVmresumeCount;
extern volatile UINT64 g_48mFirstExitReason;
extern volatile UINT64 g_48mFirstExitQualification;
extern volatile UINT64 g_48mEptViolationRead;
extern volatile UINT64 g_48mEptViolationWrite;
extern volatile UINT64 g_48mEptViolationExecute;
extern volatile UINT64 g_48mGuestPhysicalAddress;
extern volatile UINT64 g_48mGuestLinearAddress;
extern volatile UINT64 g_48mGuestLinearAddressValid;
extern volatile UINT64 g_48mGuestRipAtViolation;
extern volatile UINT64 g_48mEptEntryBefore;
extern volatile UINT64 g_48mEptEntryAfter;
extern volatile UINT64 g_48mEptMappedOnDemand;
extern volatile UINT64 g_48mInveptAttempted;
extern volatile UINT64 g_48mInveptSucceeded;
extern volatile UINT64 g_48mVmresumeStatus;
extern volatile UINT64 g_48mSecondExitReason;
extern volatile UINT64 g_48mFinalGuestRip;
extern volatile UINT64 g_48mGuestRaxAfterResume;
extern volatile UINT64 g_48mExpectedLoadedValue;
extern volatile UINT64 g_48mLoadedValueMatches;
extern volatile UINT64 g_48mVmInstructionErrorAfterResume;
extern volatile UINT64 g_48mFinalVmclearStatus;
extern volatile UINT64 g_48mVmxoffStatus;
extern volatile UINT64 g_48mVmcsPa;
extern volatile UINT64 g_48mEptPtVa;
extern volatile UINT64 g_48mNewEptEntry;
extern volatile UINT64 g_48mEptp;
extern volatile UINT64 g_48mInveptType;
extern volatile UINT64 g_48mInveptVmfailValid;
extern volatile UINT64 g_48mInveptVmfailInvalid;
extern volatile UINT64 g_48mVmresumeAttempted;
extern volatile UINT64 g_48mVmresumeVmfailValid;
extern volatile UINT64 g_48mVmresumeVmfailInvalid;
extern volatile UINT64 g_48mGuestRipBeforeResume;
extern volatile UINT64 g_48mGuestRspBeforeResume;
extern volatile UINT64 g_48mGuestCr0BeforeResume;
extern volatile UINT64 g_48mGuestCr3BeforeResume;
extern volatile UINT64 g_48mGuestCr4BeforeResume;
extern volatile UINT64 g_48mGuestRflagsBeforeResume;
extern volatile UINT64 g_48mGuestInterruptibilityBeforeResume;
extern volatile UINT64 g_48mGuestActivityStateBeforeResume;
extern volatile UINT64 g_48mEptPointerBeforeResume;

extern volatile UINT64 g_48nExitCount;
extern volatile UINT64 g_48nVmresumeCount;
extern volatile UINT64 g_48nFirstExitReason;
extern volatile UINT64 g_48nFirstExitQualification;
extern volatile UINT64 g_48nIoPort;
extern volatile UINT64 g_48nIoSize;
extern volatile UINT64 g_48nIoDirection;
extern volatile UINT64 g_48nIoStringInstruction;
extern volatile UINT64 g_48nIoRepPrefixed;
extern volatile UINT64 g_48nIoOperandEncoding;
extern volatile UINT64 g_48nSerialByte;
extern volatile UINT64 g_48nSerialBufferLength;
extern volatile UINT64 g_48nGuestRipBeforeAdvance;
extern volatile UINT64 g_48nFirstInstLen;
extern volatile UINT64 g_48nGuestRipTarget;
extern volatile UINT64 g_48nGuestRipReadback;
extern volatile UINT64 g_48nSecondExitReason;
extern volatile UINT64 g_48nFinalGuestRip;
extern volatile UINT64 g_48nVmInstructionErrorAfterResume;
extern volatile UINT64 g_48nFinalVmclearStatus;
extern volatile UINT64 g_48nVmxoffStatus;
extern volatile UINT64 g_48nVmcsPa;

extern volatile UINT64 g_48oExitCount;
extern volatile UINT64 g_48oVmresumeCount;
extern volatile UINT64 g_48oExitReason[4];
extern volatile UINT64 g_48oExitQualification[4];
extern volatile UINT64 g_48oIoPort[4];
extern volatile UINT64 g_48oIoDirection[4];
extern volatile UINT64 g_48oIoSizeBytes[4];
extern volatile UINT64 g_48oIoStringInstruction[4];
extern volatile UINT64 g_48oIoRepPrefixed[4];
extern volatile UINT64 g_48oIoOperandEncoding[4];
extern volatile UINT64 g_48oOutSerialByte;
extern volatile UINT64 g_48oSerialBufferLength;
extern volatile UINT64 g_48oInReturnedValue;
extern volatile UINT64 g_48oGuestAlAfterIn;
extern volatile UINT64 g_48oGuestRaxBeforeIn;
extern volatile UINT64 g_48oGuestRaxAfterInWrite;
extern volatile UINT64 g_48oHostContextRestoredMarker;
extern volatile UINT64 g_48oCleanupPathId;
extern volatile UINT64 g_48oVmresumeFailPathUsed;
extern volatile UINT64 g_48oRipBefore[4];
extern volatile UINT64 g_48oInstructionLength[4];
extern volatile UINT64 g_48oRipTarget[4];
extern volatile UINT64 g_48oRipReadback[4];
extern volatile UINT64 g_48oFinalExitReason;
extern volatile UINT64 g_48oFinalGuestRip;
extern volatile UINT64 g_48oVmInstructionErrorAfterResume;
extern volatile UINT64 g_48oFinalVmclearStatus;
extern volatile UINT64 g_48oVmxoffStatus;
extern volatile UINT64 g_48oVmcsPa;

extern volatile UINT64 g_48pExitCount;
extern volatile UINT64 g_48pVmresumeCount;
extern volatile UINT64 g_48pFirstExitReason;
extern volatile UINT64 g_48pExitQualification;
extern volatile UINT64 g_48pVmExitIntrInfo;
extern volatile UINT64 g_48pVmExitIntrErrorCode;
extern volatile UINT64 g_48pIdtVectoringInfo;
extern volatile UINT64 g_48pGuestRip;
extern volatile UINT64 g_48pGuestLinearAddress;
extern volatile UINT64 g_48pGuestLinearAddressCaptured;
extern volatile UINT64 g_48pGuestCr2Value;
extern volatile UINT64 g_48pGuestCr2Captured;
extern volatile UINT64 g_48pExpectedException;
extern volatile UINT64 g_48pControlledStop;
extern volatile UINT64 g_48pFinalVmclearStatus;
extern volatile UINT64 g_48pVmxoffStatus;
extern volatile UINT64 g_48pVmcsPa;

extern volatile UINT64 g_48qExitCount;
extern volatile UINT64 g_48qVmresumeCount;
extern volatile UINT64 g_48qFirstExitReason;
extern volatile UINT64 g_48qFirstVmExitIntrInfo;
extern volatile UINT64 g_48qFirstErrorCode;
extern volatile UINT64 g_48qFirstExitQualification;
extern volatile UINT64 g_48qGuestRipAtPf;
extern volatile UINT64 g_48qPfExpected;
extern volatile UINT64 g_48qInjectionPrepared;
extern volatile UINT64 g_48qVmEntryIntrInfo;
extern volatile UINT64 g_48qVmEntryExceptionErrorCode;
extern volatile UINT64 g_48qVmEntryControlsValid;
extern volatile UINT64 g_48qVmresumeExecuted;
extern volatile UINT64 g_48qVmresumeSucceeded;
extern volatile UINT64 g_48qSecondExitReason;
extern volatile UINT64 g_48qSecondVmExitIntrInfo;
extern volatile UINT64 g_48qSecondErrorCode;
extern volatile UINT64 g_48qSecondExitQualification;
extern volatile UINT64 g_48qHandlerMagicRax;
extern volatile UINT64 g_48qFinalGuestRip;
extern volatile UINT64 g_48qVmInstructionErrorAfterResume;
extern volatile UINT64 g_48qFinalVmclearStatus;
extern volatile UINT64 g_48qVmxoffStatus;
extern volatile UINT64 g_48qVmcsPa;

extern volatile UINT64 g_48rExitCount;
extern volatile UINT64 g_48rVmresumeCount;
extern volatile UINT64 g_48rExitReason[APPEX_48R_MAX_EXITS];
extern volatile UINT64 g_48rExitQualification[APPEX_48R_MAX_EXITS];
extern volatile UINT64 g_48rGuestRip[APPEX_48R_MAX_EXITS];
extern volatile UINT64 g_48rExitInstructionLength[APPEX_48R_MAX_EXITS];
extern volatile UINT64 g_48rSerialBufferLength;
extern volatile UINT64 g_48rSerialByte[16];
extern volatile UINT64 g_48rCpuidExitSeen;
extern volatile UINT64 g_48rCpuidLeaf0Seen;
extern volatile UINT64 g_48rRdmsrExitSeen;
extern volatile UINT64 g_48rRdmsrIndex;
extern volatile UINT64 g_48rRdmsrValue;
extern volatile UINT64 g_48rWrmsrExitSeen;
extern volatile UINT64 g_48rWrmsrIndex;
extern volatile UINT64 g_48rWrmsrValue;
extern volatile UINT64 g_48rPageFaultSeen;
extern volatile UINT64 g_48rPageFaultInjected;
extern volatile UINT64 g_48rPfLinearAddress;
extern volatile UINT64 g_48rHandlerMagicRax;
extern volatile UINT64 g_48rFinalExitReason;
extern volatile UINT64 g_48rFinalGuestRip;
extern volatile UINT64 g_48rVmExitIntrInfo;
extern volatile UINT64 g_48rVmExitIntrErrorCode;
extern volatile UINT64 g_48rVmEntryIntrInfo;
extern volatile UINT64 g_48rVmEntryExceptionErrorCode;
extern volatile UINT64 g_48rVmInstructionErrorAfterResume;
extern volatile UINT64 g_48rFinalVmclearStatus;
extern volatile UINT64 g_48rVmxoffStatus;
extern volatile UINT64 g_48rVmcsPa;
extern volatile APPEX_RUNTIME_FLIGHT_RECORDER g_AppexRuntimeFlightRecorder;
extern volatile LONG g_Appex48rAutoforensicsGateBlocked;
extern volatile LONG g_Appex48rFullRebuildReady;

#ifdef __cplusplus
}
#endif
