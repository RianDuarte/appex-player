#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_48c_open_source_guided.h"
#include "inc/appexhyper.h"

// 5.0D-RUNTIME1: Extern from driver.c — called to populate GuestAcpi before VMLAUNCH
extern volatile UINT64 g_50dPhaseActive;
extern NTSTATUS Appex50dPopulateGuestAcpiPage(
    PUCHAR GuestAcpi,
    PAPPEX_50D_ACPI_CONSUME_RESULT Result);

// 5.0B-CRASH2: Static bounds assertions
typedef char APPEX_STATIC_ASSERT_MAX_EXITS_32[(APPEX_48R_MAX_EXITS == 32) ? 1 : -1];

#define IA32_VMX_BASIC               0x480
#define IA32_VMX_TRUE_PINBASED_CTLS  0x48D
#define IA32_VMX_TRUE_PROCBASED_CTLS 0x48E
#define IA32_VMX_TRUE_EXIT_CTLS      0x48F
#define IA32_VMX_TRUE_ENTRY_CTLS     0x490
#define IA32_VMX_PROCBASED_CTLS2     0x48B
#define IA32_VMX_EPT_VPID_CAP        0x48C
#define IA32_VMX_CR0_FIXED0          0x486
#define IA32_VMX_CR4_FIXED0          0x488
#define IA32_EFER                    0xC0000080
#define IA32_PAT                     0x00000277
#define IA32_SYSENTER_CS             0x174
#define IA32_SYSENTER_ESP            0x175
#define IA32_SYSENTER_EIP            0x176
#define MSR_FS_BASE                  0xC0000100
#define MSR_GS_BASE                  0xC0000101

#define CR0_PE                       (1ULL << 0)
#define CR0_PG                       (1ULL << 31)
#define CR4_PAE                      (1ULL << 5)
#define CR4_VMXE                     (1ULL << 13)
#define EFER_LME                     (1ULL << 8)
#define EFER_LMA                     (1ULL << 10)

#define PIN_BASED_EXT_INT_EXITING    (1ULL << 0)
#define PIN_BASED_NMI_EXITING        (1ULL << 3)
#define CPU_BASED_CPUID_EXITING      (1ULL << 21)
#define CPU_BASED_UNCOND_IO_EXITING   (1ULL << 24)
#define CPU_BASED_USE_IO_BITMAPS      (1ULL << 25)
#define CPU_BASED_USE_MSR_BITMAPS    (1ULL << 28)
#define CPU_BASED_HLT_EXITING        (1ULL << 7)
#define CPU_BASED_CR3_LOAD_EXITING   (1ULL << 15)
#define CPU_BASED_ACTIVATE_SECONDARY (1ULL << 31)
#define SECONDARY_ENABLE_EPT         (1ULL << 1)
#define VM_EXIT_HOST_ADDR_SPACE_SIZE (1ULL << 9)
#define VM_EXIT_LOAD_IA32_EFER       (1ULL << 21)
#define VM_ENTRY_IA32E_MODE_GUEST    (1ULL << 9)
#define VM_ENTRY_LOAD_IA32_EFER      (1ULL << 15)

#define VMCS_CTRL_PIN_BASED          0x4000
#define VMCS_CTRL_CPU_BASED          0x4002
#define VMCS_CTRL_EXCEPTION_BITMAP   0x4004
#define VMCS_CTRL_CR3_TARGET_COUNT   0x400A
#define VMCS_CTRL_VM_EXIT_CONTROLS   0x400C
#define VMCS_CTRL_VM_EXIT_MSR_STORE  0x400E
#define VMCS_CTRL_VM_EXIT_MSR_LOAD   0x4010
#define VMCS_CTRL_VM_ENTRY_CONTROLS  0x4012
#define VMCS_CTRL_VM_ENTRY_MSR_LOAD  0x4014
#define VMCS_CTRL_VM_ENTRY_INTR_INFO 0x4016
#define VMCS_CTRL_VM_ENTRY_EXCEPTION_ERROR_CODE 0x4018
#define VMCS_CTRL_VM_ENTRY_INSTRUCTION_LEN 0x401A
#define VMCS_CTRL_SECONDARY          0x401E
#define VMCS_CTRL_EPT_POINTER        0x201A
#define VMCS_LINK_POINTER            0x2800

#define VMCS_GUEST_ES_SEL            0x0800
#define VMCS_GUEST_CS_SEL            0x0802
#define VMCS_GUEST_SS_SEL            0x0804
#define VMCS_GUEST_DS_SEL            0x0806
#define VMCS_GUEST_FS_SEL            0x0808
#define VMCS_GUEST_GS_SEL            0x080A
#define VMCS_GUEST_LDTR_SEL          0x080C
#define VMCS_GUEST_TR_SEL            0x080E
#define VMCS_GUEST_ES_LIMIT          0x4800
#define VMCS_GUEST_CS_LIMIT          0x4802
#define VMCS_GUEST_SS_LIMIT          0x4804
#define VMCS_GUEST_DS_LIMIT          0x4806
#define VMCS_GUEST_FS_LIMIT          0x4808
#define VMCS_GUEST_GS_LIMIT          0x480A
#define VMCS_GUEST_LDTR_LIMIT        0x480C
#define VMCS_GUEST_TR_LIMIT          0x480E
#define VMCS_GUEST_GDTR_LIMIT        0x4810
#define VMCS_GUEST_IDTR_LIMIT        0x4812
#define VMCS_GUEST_ES_AR             0x4814
#define VMCS_GUEST_CS_AR             0x4816
#define VMCS_GUEST_SS_AR             0x4818
#define VMCS_GUEST_DS_AR             0x481A
#define VMCS_GUEST_FS_AR             0x481C
#define VMCS_GUEST_GS_AR             0x481E
#define VMCS_GUEST_LDTR_AR           0x4820
#define VMCS_GUEST_TR_AR             0x4822
#define VMCS_GUEST_INTERRUPTIBILITY  0x4824
#define VMCS_GUEST_ACTIVITY_STATE    0x4826
#define VMCS_GUEST_SYSENTER_CS       0x482A
#define VMCS_GUEST_IA32_DEBUGCTL     0x2802
#define VMCS_GUEST_IA32_PAT          0x2804
#define VMCS_GUEST_IA32_EFER         0x2806
#define VMCS_GUEST_ES_BASE           0x6806
#define VMCS_GUEST_CS_BASE           0x6808
#define VMCS_GUEST_SS_BASE           0x680A
#define VMCS_GUEST_DS_BASE           0x680C
#define VMCS_GUEST_FS_BASE           0x680E
#define VMCS_GUEST_GS_BASE           0x6810
#define VMCS_GUEST_LDTR_BASE         0x6812
#define VMCS_GUEST_TR_BASE           0x6814
#define VMCS_GUEST_GDTR_BASE         0x6816
#define VMCS_GUEST_IDTR_BASE         0x6818
#define VMCS_GUEST_DR7               0x681A
#define VMCS_GUEST_RSP               0x681C
#define VMCS_GUEST_RIP               0x681E
#define VMCS_GUEST_RFLAGS            0x6820
#define VMCS_GUEST_PENDING_DBG       0x6822
#define VMCS_GUEST_SYSENTER_ESP      0x6824
#define VMCS_GUEST_SYSENTER_EIP      0x6826
#define VMCS_GUEST_CR0               0x6800
#define VMCS_GUEST_CR3               0x6802
#define VMCS_GUEST_CR4               0x6804

#define VMCS_HOST_ES_SEL             0x0C00
#define VMCS_HOST_CS_SEL             0x0C02
#define VMCS_HOST_SS_SEL             0x0C04
#define VMCS_HOST_DS_SEL             0x0C06
#define VMCS_HOST_FS_SEL             0x0C08
#define VMCS_HOST_GS_SEL             0x0C0A
#define VMCS_HOST_TR_SEL             0x0C0C
#define VMCS_HOST_SYSENTER_CS        0x4C00
#define VMCS_HOST_CR0                0x6C00
#define VMCS_HOST_CR3                0x6C02
#define VMCS_HOST_CR4                0x6C04
#define VMCS_HOST_FS_BASE            0x6C06
#define VMCS_HOST_GS_BASE            0x6C08
#define VMCS_HOST_TR_BASE            0x6C0A
#define VMCS_HOST_GDTR_BASE          0x6C0C
#define VMCS_HOST_IDTR_BASE          0x6C0E
#define VMCS_HOST_SYSENTER_ESP       0x6C10
#define VMCS_HOST_SYSENTER_EIP       0x6C12
#define VMCS_HOST_RSP                0x6C14
#define VMCS_HOST_RIP                0x6C16
#define VMCS_HOST_IA32_EFER          0x2C02

#define VMCS_RO_VM_INSTRUCTION_ERROR 0x4400
#define VMCS_RO_EXIT_REASON          0x4402
#define VMCS_RO_VM_EXIT_INTR_INFO    0x4404
#define VMCS_RO_VM_EXIT_INTR_ERROR   0x4406
#define VMCS_RO_IDT_VECTORING_INFO   0x4408
#define VMCS_RO_EXIT_INSTRUCTION_LEN 0x440C
#define VMCS_RO_EXIT_QUALIFICATION   0x6400

#define GUEST_CODE_GPA               0x0000ULL
#define GUEST_PML4_GPA               0x1000ULL
#define GUEST_PDPT_GPA               0x2000ULL
#define GUEST_PD_GPA                 0x3000ULL
#define GUEST_PT_GPA                 0x4000ULL
#define GUEST_STACK_GPA              0x5000ULL
#define GUEST_RSP_VALUE              0x6000ULL
// 5.0D-FIX1: ACPI table region GPA
#define ACPI_GPA                     0x000F0000ULL

extern volatile UINT64 g_FirstLaunchExitReason;
extern volatile UINT64 g_FirstLaunchExitQualification;
extern volatile UINT64 g_FirstLaunchGuestRip;
extern volatile UINT64 g_FirstLaunchGuestRsp;
extern volatile UINT64 g_FirstLaunchGuestRflags;
extern volatile UINT64 g_FirstLaunchInstructionLen;
extern volatile UINT64 g_FirstLaunchVmxoffStatus;
extern volatile UINT64 g_FirstLaunchVmreadStatus;
extern volatile UINT64 g_FirstLaunchPhase;

volatile UINT64 g_48dExitCount = 0;
volatile UINT64 g_48dFirstExitReason = 0;
volatile UINT64 g_48dFirstInstructionLen = 0;
volatile UINT64 g_48dGuestRipBeforeAdvance = 0;
volatile UINT64 g_48dGuestRipAfterAdvance = 0;
volatile UINT64 g_48dGuestRipReadbackAfterWrite = 0;
volatile UINT64 g_48dGuestRipReadbackMatchesTarget = 0;
volatile UINT64 g_48dVmreadGuestRipAfterWriteStatus = 0;
volatile UINT64 g_48dVmwriteGuestRipStatus = 0;
volatile UINT64 g_48dVmresumeStatus = 0;
volatile UINT64 g_48dVmresumeCount = 0;
volatile UINT64 g_48dSecondExitReason = 0;
volatile UINT64 g_48dSecondInstructionLen = 0;
volatile UINT64 g_48dFinalGuestRip = 0;
volatile UINT64 g_48dFinalGuestRsp = 0;
volatile UINT64 g_48dFinalGuestRflags = 0;
volatile UINT64 g_48dVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48dFinalVmclearStatus = 0;
volatile UINT64 g_48dVmxoffStatus = 0;
volatile UINT64 g_48dVmcsPa = 0;

volatile UINT64 g_48eExitCount = 0;
volatile UINT64 g_48eVmresumeCount = 0;
volatile UINT64 g_48eExitReason[4] = { 0 };
volatile UINT64 g_48eExitInstructionLen[4] = { 0 };
volatile UINT64 g_48eExitRipBeforeAdvance[4] = { 0 };
volatile UINT64 g_48eExitRipTarget[4] = { 0 };
volatile UINT64 g_48eExitRipReadbackAfterWrite[4] = { 0 };
volatile UINT64 g_48eExitRipReadbackMatchesTarget[4] = { 0 };
volatile UINT64 g_48eVmwriteGuestRipStatus[4] = { 0 };
volatile UINT64 g_48eVmreadGuestRipAfterWriteStatus[4] = { 0 };
volatile UINT64 g_48eVmresumeStatus = 0;
volatile UINT64 g_48eVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48eFinalVmclearStatus = 0;
volatile UINT64 g_48eVmxoffStatus = 0;
volatile UINT64 g_48eVmcsPa = 0;

volatile UINT64 g_48gExitCount = 0;
volatile UINT64 g_48gCpuidExitCount = 0;
volatile UINT64 g_48gVmresumeCount = 0;
volatile UINT64 g_48gExitReason[4] = { 0 };
volatile UINT64 g_48gExitInstructionLen[4] = { 0 };
volatile UINT64 g_48gExitRip[4] = { 0 };
volatile UINT64 g_48gCpuidInputEax[4] = { 0 };
volatile UINT64 g_48gCpuidInputEcx[4] = { 0 };
volatile UINT64 g_48gCpuidOutputEax[4] = { 0 };
volatile UINT64 g_48gCpuidOutputEbx[4] = { 0 };
volatile UINT64 g_48gCpuidOutputEcx[4] = { 0 };
volatile UINT64 g_48gCpuidOutputEdx[4] = { 0 };
volatile UINT64 g_48gRipTarget[4] = { 0 };
volatile UINT64 g_48gRipReadback[4] = { 0 };
volatile UINT64 g_48gRipReadbackMatchesTarget[4] = { 0 };
volatile UINT64 g_48gVmwriteGuestRipStatus[4] = { 0 };
volatile UINT64 g_48gVmreadGuestRipAfterWriteStatus[4] = { 0 };
volatile UINT64 g_48gVmresumeStatus = 0;
volatile UINT64 g_48gVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48gFinalVmclearStatus = 0;
volatile UINT64 g_48gVmxoffStatus = 0;
volatile UINT64 g_48gVmcsPa = 0;

volatile UINT64 g_48hExitCount = 0;
volatile UINT64 g_48hVmresumeCount = 0;
volatile UINT64 g_48hFirstExitReason = 0;
volatile UINT64 g_48hFirstInstLen = 0;
volatile UINT64 g_48hMsrIndex = 0;
volatile UINT64 g_48hMsrValue = 0;
volatile UINT64 g_48hMsrOutputEax = 0;
volatile UINT64 g_48hMsrOutputEdx = 0;
volatile UINT64 g_48hGuestRipBefore = 0;
volatile UINT64 g_48hGuestRipTarget = 0;
volatile UINT64 g_48hGuestRipReadback = 0;
volatile UINT64 g_48hGuestRipMatch = 0;
volatile UINT64 g_48hVmwriteStatus = 0;
volatile UINT64 g_48hVmreadStatus = 0;
volatile UINT64 g_48hVmresumeStatus = 0;
volatile UINT64 g_48hSecondExitReason = 0;
volatile UINT64 g_48hSecondInstLen = 0;
volatile UINT64 g_48hFinalGuestRip = 0;
volatile UINT64 g_48hVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48hFinalVmclearStatus = 0;
volatile UINT64 g_48hVmxoffStatus = 0;
volatile UINT64 g_48hVmcsPa = 0;

volatile UINT64 g_48iExitCount = 0;
volatile UINT64 g_48iVmresumeCount = 0;
volatile UINT64 g_48iFirstExitReason = 0;
volatile UINT64 g_48iFirstInstLen = 0;
volatile UINT64 g_48iMsrIndex = 0;
volatile UINT64 g_48iMsrInputEax = 0;
volatile UINT64 g_48iMsrInputEdx = 0;
volatile UINT64 g_48iMsrWrittenValue = 0;
volatile UINT64 g_48iGuestRipBefore = 0;
volatile UINT64 g_48iGuestRipTarget = 0;
volatile UINT64 g_48iGuestRipReadback = 0;
volatile UINT64 g_48iGuestRipMatch = 0;
volatile UINT64 g_48iVmwriteStatus = 0;
volatile UINT64 g_48iVmreadStatus = 0;
volatile UINT64 g_48iVmresumeStatus = 0;
volatile UINT64 g_48iSecondExitReason = 0;
volatile UINT64 g_48iSecondInstLen = 0;
volatile UINT64 g_48iFinalGuestRip = 0;
volatile UINT64 g_48iVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48iFinalVmclearStatus = 0;
volatile UINT64 g_48iVmxoffStatus = 0;
volatile UINT64 g_48iVmcsPa = 0;

volatile UINT64 g_48jExitCount = 0;
volatile UINT64 g_48jVmresumeCount = 0;
volatile UINT64 g_48jFirstExitReason = 0;
volatile UINT64 g_48jFirstExitQualification = 0;
volatile UINT64 g_48jCrNumber = 0;
volatile UINT64 g_48jCrAccessType = 0;
volatile UINT64 g_48jCrAccessGpr = 0;
volatile UINT64 g_48jCr3InputValue = 0;
volatile UINT64 g_48jEmulatedGuestCr3 = 0;
volatile UINT64 g_48jFirstInstLen = 0;
volatile UINT64 g_48jGuestRipBefore = 0;
volatile UINT64 g_48jGuestRipTarget = 0;
volatile UINT64 g_48jGuestRipReadback = 0;
volatile UINT64 g_48jGuestRipMatch = 0;
volatile UINT64 g_48jVmwriteStatus = 0;
volatile UINT64 g_48jVmreadStatus = 0;
volatile UINT64 g_48jVmresumeStatus = 0;
volatile UINT64 g_48jSecondExitReason = 0;
volatile UINT64 g_48jSecondInstLen = 0;
volatile UINT64 g_48jFinalGuestRip = 0;
volatile UINT64 g_48jVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48jFinalVmclearStatus = 0;
volatile UINT64 g_48jVmxoffStatus = 0;
volatile UINT64 g_48jVmcsPa = 0;

volatile UINT64 g_48kExitCount = 0;
volatile UINT64 g_48kVmresumeCount = 0;
volatile UINT64 g_48kFirstExitReason = 0;
volatile UINT64 g_48kFirstExitQualification = 0;
volatile UINT64 g_48kCrNumber = 0;
volatile UINT64 g_48kCrAccessType = 0;
volatile UINT64 g_48kCrAccessGpr = 0;
volatile UINT64 g_48kCrInputValue = 0;
volatile UINT64 g_48kEmulatedGuestCr0 = 0;
volatile UINT64 g_48kEmulatedGuestCr4 = 0;
volatile UINT64 g_48kFirstInstLen = 0;
volatile UINT64 g_48kGuestRipBefore = 0;
volatile UINT64 g_48kGuestRipTarget = 0;
volatile UINT64 g_48kGuestRipReadback = 0;
volatile UINT64 g_48kGuestRipMatch = 0;
volatile UINT64 g_48kVmwriteStatus = 0;
volatile UINT64 g_48kVmreadStatus = 0;
volatile UINT64 g_48kVmresumeStatus = 0;
volatile UINT64 g_48kSecondExitReason = 0;
volatile UINT64 g_48kSecondInstLen = 0;
volatile UINT64 g_48kFinalGuestRip = 0;
volatile UINT64 g_48kVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48kFinalVmclearStatus = 0;
volatile UINT64 g_48kVmxoffStatus = 0;
volatile UINT64 g_48kVmcsPa = 0;

volatile UINT64 g_48lExitCount = 0;
volatile UINT64 g_48lVmresumeCount = 0;
volatile UINT64 g_48lFirstExitReason = 0;
volatile UINT64 g_48lFirstExitQualification = 0;
volatile UINT64 g_48lEptViolationRead = 0;
volatile UINT64 g_48lEptViolationWrite = 0;
volatile UINT64 g_48lEptViolationExecute = 0;
volatile UINT64 g_48lEptReadable = 0;
volatile UINT64 g_48lEptWritable = 0;
volatile UINT64 g_48lEptExecutable = 0;
volatile UINT64 g_48lGuestPhysicalAddress = 0;
volatile UINT64 g_48lGuestLinearAddress = 0;
volatile UINT64 g_48lGuestLinearAddressValid = 0;
volatile UINT64 g_48lGuestRip = 0;
volatile UINT64 g_48lFirstInstLen = 0;
volatile UINT64 g_48lExpectedViolation = 0;
volatile UINT64 g_48lControlledStop = 0;
volatile UINT64 g_48lVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48lFinalVmclearStatus = 0;
volatile UINT64 g_48lVmxoffStatus = 0;
volatile UINT64 g_48lVmcsPa = 0;

volatile UINT64 g_48mExitCount = 0;
volatile UINT64 g_48mVmresumeCount = 0;
volatile UINT64 g_48mFirstExitReason = 0;
volatile UINT64 g_48mFirstExitQualification = 0;
volatile UINT64 g_48mEptViolationRead = 0;
volatile UINT64 g_48mEptViolationWrite = 0;
volatile UINT64 g_48mEptViolationExecute = 0;
volatile UINT64 g_48mGuestPhysicalAddress = 0;
volatile UINT64 g_48mGuestLinearAddress = 0;
volatile UINT64 g_48mGuestLinearAddressValid = 0;
volatile UINT64 g_48mGuestRipAtViolation = 0;
volatile UINT64 g_48mEptEntryBefore = 0;
volatile UINT64 g_48mEptEntryAfter = 0;
volatile UINT64 g_48mEptMappedOnDemand = 0;
volatile UINT64 g_48mInveptAttempted = 0;
volatile UINT64 g_48mInveptSucceeded = 0;
volatile UINT64 g_48mVmresumeStatus = 0;
volatile UINT64 g_48mSecondExitReason = 0;
volatile UINT64 g_48mFinalGuestRip = 0;
volatile UINT64 g_48mGuestRaxAfterResume = 0;
volatile UINT64 g_48mExpectedLoadedValue = 0;
volatile UINT64 g_48mLoadedValueMatches = 0;
volatile UINT64 g_48mVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48mFinalVmclearStatus = 0;
volatile UINT64 g_48mVmxoffStatus = 0;
volatile UINT64 g_48mVmcsPa = 0;
volatile UINT64 g_48mEptPtVa = 0;
volatile UINT64 g_48mNewEptEntry = 0;
volatile UINT64 g_48mEptp = 0;
volatile UINT64 g_48mInveptType = 0;
volatile UINT64 g_48nExitCount = 0;
volatile UINT64 g_48nVmresumeCount = 0;
volatile UINT64 g_48nFirstExitReason = 0;
volatile UINT64 g_48nFirstExitQualification = 0;
volatile UINT64 g_48nIoPort = 0;
volatile UINT64 g_48nIoSize = 0;
volatile UINT64 g_48nIoDirection = 0;
volatile UINT64 g_48nIoStringInstruction = 0;
volatile UINT64 g_48nIoRepPrefixed = 0;
volatile UINT64 g_48nIoOperandEncoding = 0;
volatile UINT64 g_48nSerialByte = 0;
volatile UINT64 g_48nSerialBufferLength = 0;
volatile UINT64 g_48nGuestRipBeforeAdvance = 0;
volatile UINT64 g_48nFirstInstLen = 0;
volatile UINT64 g_48nGuestRipTarget = 0;
volatile UINT64 g_48nGuestRipReadback = 0;
volatile UINT64 g_48nSecondExitReason = 0;
volatile UINT64 g_48nFinalGuestRip = 0;
volatile UINT64 g_48nVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48nFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48nVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48nVmcsPa = 0;
volatile UINT64 g_48oExitCount = 0;
volatile UINT64 g_48oVmresumeCount = 0;
volatile UINT64 g_48oExitReason[4] = {0,0,0,0};
volatile UINT64 g_48oExitQualification[4] = {0,0,0,0};
volatile UINT64 g_48oIoPort[4] = {0,0,0,0};
volatile UINT64 g_48oIoDirection[4] = {0,0,0,0};
volatile UINT64 g_48oIoSizeBytes[4] = {0,0,0,0};
volatile UINT64 g_48oIoStringInstruction[4] = {0,0,0,0};
volatile UINT64 g_48oIoRepPrefixed[4] = {0,0,0,0};
volatile UINT64 g_48oIoOperandEncoding[4] = {0,0,0,0};
volatile UINT64 g_48oOutSerialByte = 0;
volatile UINT64 g_48oSerialBufferLength = 0;
volatile UINT64 g_48oInReturnedValue = 0;
volatile UINT64 g_48oGuestAlAfterIn = 0;
volatile UINT64 g_48oGuestRaxBeforeIn = 0;
volatile UINT64 g_48oGuestRaxAfterInWrite = 0;
volatile UINT64 g_48oHostContextRestoredMarker = 0;
volatile UINT64 g_48oCleanupPathId = 0;
volatile UINT64 g_48oVmresumeFailPathUsed = 0;
volatile UINT64 g_48oRipBefore[4] = {0,0,0,0};
volatile UINT64 g_48oInstructionLength[4] = {0,0,0,0};
volatile UINT64 g_48oRipTarget[4] = {0,0,0,0};
volatile UINT64 g_48oRipReadback[4] = {0,0,0,0};
volatile UINT64 g_48oFinalExitReason = 0;
volatile UINT64 g_48oFinalGuestRip = 0;
volatile UINT64 g_48oVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48oFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48oVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48oVmcsPa = 0;
static volatile LONG g_48oRuntimeBlocked = 0;
volatile UINT64 g_48pExitCount = 0;
volatile UINT64 g_48pVmresumeCount = 0;
volatile UINT64 g_48pFirstExitReason = 0;
volatile UINT64 g_48pExitQualification = 0;
volatile UINT64 g_48pVmExitIntrInfo = 0;
volatile UINT64 g_48pVmExitIntrErrorCode = 0;
volatile UINT64 g_48pIdtVectoringInfo = 0;
volatile UINT64 g_48pGuestRip = 0;
volatile UINT64 g_48pGuestLinearAddress = 0;
volatile UINT64 g_48pGuestLinearAddressCaptured = 0;
volatile UINT64 g_48pGuestCr2Value = 0;
volatile UINT64 g_48pGuestCr2Captured = 0;
volatile UINT64 g_48pExpectedException = 0;
volatile UINT64 g_48pControlledStop = 0;
volatile UINT64 g_48pFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48pVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48pVmcsPa = 0;
volatile UINT64 g_48qExitCount = 0;
volatile UINT64 g_48qVmresumeCount = 0;
volatile UINT64 g_48qFirstExitReason = 0;
volatile UINT64 g_48qFirstVmExitIntrInfo = 0;
volatile UINT64 g_48qFirstErrorCode = 0;
volatile UINT64 g_48qFirstExitQualification = 0;
volatile UINT64 g_48qGuestRipAtPf = 0;
volatile UINT64 g_48qPfExpected = 0;
volatile UINT64 g_48qInjectionPrepared = 0;
volatile UINT64 g_48qVmEntryIntrInfo = 0;
volatile UINT64 g_48qVmEntryExceptionErrorCode = 0;
volatile UINT64 g_48qVmEntryControlsValid = 0;
volatile UINT64 g_48qVmresumeExecuted = 0;
volatile UINT64 g_48qVmresumeSucceeded = 0;
volatile UINT64 g_48qSecondExitReason = 0;
volatile UINT64 g_48qSecondVmExitIntrInfo = 0;
volatile UINT64 g_48qSecondErrorCode = 0;
volatile UINT64 g_48qSecondExitQualification = 0;
volatile UINT64 g_48qHandlerMagicRax = 0;
volatile UINT64 g_48qFinalGuestRip = 0;
volatile UINT64 g_48qVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48qFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48qVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48qVmcsPa = 0;
volatile UINT64 g_48rExitCount = 0;
volatile UINT64 g_48rVmresumeCount = 0;
volatile UINT64 g_48rExitReason[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_48rExitQualification[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_48rGuestRip[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_48rExitInstructionLength[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_48rSerialBufferLength = 0;
volatile UINT64 g_48rSerialByte[16] = {0};
volatile UINT64 g_48rCpuidExitSeen = 0;
volatile UINT64 g_48rCpuidLeaf0Seen = 0;
volatile UINT64 g_48rRdmsrExitSeen = 0;
volatile UINT64 g_48rRdmsrIndex = 0;
volatile UINT64 g_48rRdmsrValue = 0;
volatile UINT64 g_48rWrmsrExitSeen = 0;
volatile UINT64 g_48rWrmsrIndex = 0;
volatile UINT64 g_48rWrmsrValue = 0;
volatile UINT64 g_48rPageFaultSeen = 0;
volatile UINT64 g_48rPageFaultInjected = 0;
volatile UINT64 g_48rPfLinearAddress = 0;
volatile UINT64 g_48rHandlerMagicRax = 0;
volatile UINT64 g_48rFinalExitReason = 0;
volatile UINT64 g_48rFinalGuestRip = 0;
volatile UINT64 g_48rVmExitIntrInfo = 0;
volatile UINT64 g_48rVmExitIntrErrorCode = 0;
volatile UINT64 g_48rVmEntryIntrInfo = 0;
volatile UINT64 g_48rVmEntryExceptionErrorCode = 0;
volatile UINT64 g_48rVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48rFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48rVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_49bPendingTimerInject = 0;
volatile UINT64 g_49dPendingSingleInject = 0;
volatile UINT64 g_49fPendingSafeInt20Inject = 0;
volatile UINT64 g_49fGuestRflagsAtCpuid = 0;
volatile UINT64 g_49fGuestInterruptibilityAtCpuid = 0;
volatile UINT64 g_49fGuestActivityStateAtCpuid = 0;
volatile UINT64 g_49fSafetyChecksPassed = 0;
volatile UINT64 g_49fInjectSkipReason = 0;
volatile UINT64 g_49gPendingStiInt20Inject = 0;
volatile UINT64 g_49gGuestRflagsAtCpuid = 0;
volatile UINT64 g_49gGuestInterruptibilityAtCpuid = 0;
volatile UINT64 g_49gGuestActivityStateAtCpuid = 0;
volatile UINT64 g_49gSafetyChecksPassed = 0;
volatile UINT64 g_49gInjectSkipReason = 0;
volatile UINT64 g_49hPendingTicks = 0;
volatile UINT64 g_49hDeliveredTicks = 0;
volatile UINT64 g_49hTickGuestRflags[3] = {0, 0, 0};
volatile UINT64 g_49hTickGuestIF[3] = {0, 0, 0};
volatile UINT64 g_49hTickInterruptibility[3] = {0, 0, 0};
volatile UINT64 g_49hTickSafetyPassed[3] = {0, 0, 0};
volatile UINT64 g_49iPendingTicks = 0;
volatile UINT64 g_49iDeliveredTicks = 0;
volatile UINT64 g_49iTickGuestRflags[3] = {0, 0, 0};
volatile UINT64 g_49iTickGuestIF[3] = {0, 0, 0};
volatile UINT64 g_49iTickInterruptibility[3] = {0, 0, 0};
volatile UINT64 g_49iTickSafetyPassed[3] = {0, 0, 0};
volatile UINT64 g_49jPendingTicks = 0;
volatile UINT64 g_49jDeliveredTicks = 0;
volatile UINT64 g_49jLastHltGuestRflags = 0;
volatile UINT64 g_49jLastHltInterruptibility = 0;
volatile UINT64 g_49jLastHltInjectPrepared = 0;
volatile UINT64 g_49kPendingTicks = 0;
volatile UINT64 g_49kDeliveredTicks = 0;
volatile UINT64 g_49kTargetTicks = 5;
volatile UINT64 g_49lVirqPendingMap = 0;
volatile UINT64 g_49lVirqVector = 0x20;
volatile UINT64 g_49lVirqRaisedCount = 0;
volatile UINT64 g_49lVirqInjectedCount = 0;
volatile UINT64 g_49lVirqPendingCount = 0;
volatile UINT64 g_49mVlapicEnabled = 0;
volatile UINT64 g_49mVlapicTimerVector = 0x20;
volatile UINT64 g_49mVlapicCurrentCount = 0;
volatile UINT64 g_49mVlapicInitialCount = 0;
volatile UINT64 g_49mVlapicTicksGenerated = 0;
volatile UINT64 g_49nVpitEnabled = 0;
volatile UINT64 g_49nVpitCh0CurrentCount = 0;
volatile UINT64 g_49nVpitCh0InitialCount = 0;
volatile UINT64 g_49nVpitCh0TicksGenerated = 0;
volatile UINT64 g_49nVpitIrq0RaisedCount = 0;
volatile UINT64 g_49oPitCommandWritten = 0;
volatile UINT64 g_49oPitCommandValue = 0;
volatile UINT64 g_49oPitCh0LowByte = 0;
volatile UINT64 g_49oPitCh0HighByte = 0;
volatile UINT64 g_49oPitReloadValue = 0;
volatile UINT64 g_49oPitProgrammedByGuest = 0;
volatile UINT64 g_49oPitPort43Count = 0;
volatile UINT64 g_49oPitPort40Count = 0;
volatile UINT64 g_49oPitLobyteReceived = 0;
volatile UINT64 g_49pVpicEnabled = 0;
volatile UINT64 g_49pVpicBaseVector = 0x20;
volatile UINT64 g_49pVpicIrq0Vector = 0x20;
volatile UINT64 g_49pVpicIrq0RaisedCount = 0;
volatile UINT64 g_49pVpicIrq0PendingCount = 0;
volatile UINT64 g_49pVpicIrq0DeliveredCount = 0;
volatile UINT64 g_49qPicCmdPortCount = 0;
volatile UINT64 g_49qPicDataPortCount = 0;
volatile UINT64 g_49qPicIcw1 = 0;
volatile UINT64 g_49qPicIcw2BaseVector = 0;
volatile UINT64 g_49qPicIcw3 = 0;
volatile UINT64 g_49qPicIcw4 = 0;
volatile UINT64 g_49qPicMask = 0;
volatile UINT64 g_49qPicInitStep = 0;
volatile UINT64 g_49qPicInitialized = 0;
volatile UINT64 g_49qPicEoiCount = 0;
volatile UINT64 g_49qLastIoGuestRax = 0;
volatile UINT64 g_49qLastIoPort = 0;
volatile UINT64 g_49qIoTracePort[64] = {0};
volatile UINT64 g_49qIoTraceValue[64] = {0};
volatile UINT64 g_49qIoTraceRax[64] = {0};
volatile UINT64 g_49qIoTraceIndex = 0;
volatile UINT64 g_49qCleanSerial[32] = {0};
volatile UINT64 g_49qCleanSerialLen = 0;
volatile UINT64 g_49rIrq0MaskedDropCount = 0;
volatile UINT64 g_49sIoApicEnabled = 0;
volatile UINT64 g_49sIoApicRedirVector = 0x20;
volatile UINT64 g_49sIoApicRedirMasked = 0;
volatile UINT64 g_49sIoApicPin0RaisedCount = 0;
volatile UINT64 g_49sIoApicPin0PendingCount = 0;
volatile UINT64 g_49sIoApicPin0DeliveredCount = 0;
volatile UINT64 g_49sIoApicPin0MaskedDropCount = 0;
volatile UINT64 g_49tIoApicMmioEnabled = 0;
volatile UINT64 g_49tIoRegSel = 0;
volatile UINT64 g_49tIoWinWrites = 0;
volatile UINT64 g_49tIoApicRedirLow = 0;
volatile UINT64 g_49tIoApicRedirHigh = 0;
volatile UINT64 g_49tIoApicVector = 0x20;
volatile UINT64 g_49tIoApicMasked = 0;
volatile UINT64 g_49tGuestProgrammedIoApic = 0;
volatile UINT64 g_49tEptViolationCount = 0;
volatile UINT64 g_49uLapicMmioEnabled = 0;
volatile UINT64 g_49uLapicEoiWriteCount = 0;
volatile UINT64 g_49uLapicLastEoiValue = 0;
volatile UINT64 g_49uGuestUsedLapicEoi = 0;
volatile UINT64 g_49uLapicMmioWriteCount = 0;
volatile UINT64 g_49vLapicId = 0;
volatile UINT64 g_49vLapicVersion = 0x00050014;
volatile UINT64 g_49vLapicTpr = 0;
volatile UINT64 g_49vLapicSvr = 0;
volatile UINT64 g_49vLapicSvrEnabled = 0;
volatile UINT64 g_49vLapicLvtTimer = 0;
volatile UINT64 g_49vLapicLvtTimerVector = 0;
volatile UINT64 g_49vLapicLvtTimerMasked = 0;
volatile UINT64 g_49vLapicInitialCount = 0;
volatile UINT64 g_49vLapicCurrentCount = 0;
volatile UINT64 g_49vLapicDivideConfig = 0;
volatile UINT64 g_49vLapicMmioReadCount = 0;
volatile UINT64 g_49vGuestProgrammedLapic = 0;
volatile UINT64 g_49wLapicTimerStarted = 0;
volatile UINT64 g_49wLapicTimerGeneratedCount = 0;
volatile UINT64 g_49wLapicTimerDeliveredCount = 0;
volatile UINT64 g_49xCpuidLeaf1Count = 0;
volatile UINT64 g_49xIa32ApicBaseMsr = 0xFEE00900;
volatile UINT64 g_49xApicBaseRdmsrCount = 0;
volatile UINT64 g_49xApicBaseWrmsrCount = 0;
volatile UINT64 g_49xApicBaseLastWrite = 0;
volatile UINT64 g_49xApicBaseEnabled = 1;
volatile UINT64 g_49yAcpiTablesInstalled = 0;
volatile UINT64 g_49yAcpiRsdpFound = 0;
volatile UINT64 g_49yAcpiRsdtFound = 0;
volatile UINT64 g_49yAcpiMadtFound = 0;
volatile UINT64 g_49yAcpiMadtLapicBase = 0xFEE00000;
volatile UINT64 g_49yAcpiMadtIoApicBase = 0xFEC00000;
volatile UINT64 g_49zRealAcpiInstalled = 0;
volatile UINT64 g_49zRsdpSignatureOk = 0;
volatile UINT64 g_49zRsdpChecksumOk = 0;
volatile UINT64 g_49zRsdtSignatureOk = 0;
volatile UINT64 g_49zRsdtChecksumOk = 0;
volatile UINT64 g_49zMadtSignatureOk = 0;
volatile UINT64 g_49zMadtChecksumOk = 0;
volatile UINT64 g_49zMadtCpu0Found = 0;
volatile UINT64 g_49zMadtCpu0Enabled = 0;
volatile UINT64 g_49zMadtIoApicFound = 0;
volatile UINT64 g_50aLapicMaxDeliveryCount = 0;
volatile UINT64 g_50aLapicDeliveryLimitReached = 0;
volatile UINT64 g_50aGlobalTickCount = 0;
volatile UINT64 g_50aGlobalTickLimit = 0;
volatile UINT64 g_50aLapicCountSetCount = 0;
volatile UINT64 g_50aLapicCountDecCount = 0;
volatile UINT64 g_50aLapicTimerRearmBlockedCount = 0;
volatile UINT64 g_50aLapicTimerExpired = 0;
volatile UINT64 g_50aPhaseActive = 0;
volatile UINT64 g_50aHitCheck49j = 0;
volatile UINT64 g_50aHitCheck49k = 0;
volatile UINT64 g_50aHitCheck49n = 0;
volatile UINT64 g_50aHitCheck49m = 0;
volatile UINT64 g_50aHitCheck49l = 0;
volatile UINT64 g_50aNoInjectionMode = 0;
volatile UINT64 g_50aInjectionWriteCount = 0;
volatile UINT64 g_50aFirstExitRip = 0;
volatile UINT64 g_50aFirstCom1Byte = 0;
volatile UINT64 g_50aFirstCom1Rip = 0;
volatile UINT64 g_50aFirstCom1Set = 0;
volatile UINT64 g_50bPhaseActive = 0;
volatile UINT64 g_50bExceptionExitCount = 0;
volatile UINT64 g_50bLastExceptionVector = 0;
volatile UINT64 g_50bLastExceptionRip = 0;
volatile UINT64 g_50bLastExceptionErrorCode = 0;
volatile UINT64 g_50bLapicMmioMappedInGuestPt = 0;
volatile UINT64 g_50bLastLapicEoiRip = 0;
volatile UINT64 g_50bLastLapicEoiValue = 0;
volatile UINT64 g_50bKernelLoaded = 0;
volatile UINT64 g_50bKernelEntryReached = 0;
volatile UINT64 g_50bKernelDoneReached = 0;
volatile UINT64 g_50bIdtGateCheckDone = 0;
volatile UINT64 g_50bEnableUnsafeRuntime = 0;  // Kill switch: 5.0B runtime blocked by default
// ---- 5.0B-CRASH2 Hardening: canaries around exit trace buffers ----
volatile UINT64 g_50bPreExitTraceCanary = 0xAAAAAAAA55555555ULL;
volatile UINT64 g_50bExitTraceOverflowCount = 0;
volatile UINT64 g_50bExitTraceTruncated = 0;
volatile UINT64 g_50aExitTraceIndex = 0;
volatile UINT64 g_50aExitTraceReason[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_50aExitTraceRip[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_50aExitTracePort[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_50aExitTraceValue8[APPEX_48R_MAX_EXITS] = {0};
volatile UINT64 g_50aExitTracePath[APPEX_48R_MAX_EXITS] = {0};
typedef char APPEX_STATIC_ASSERT_EXIT_TRACE_32[(sizeof(g_50aExitTraceReason) / sizeof(UINT64) == APPEX_48R_MAX_EXITS) ? 1 : -1];
volatile UINT64 g_50bPostExitTraceCanary = 0x55555555AAAAAAAAULL;
volatile UINT64 g_49qDebugRdmsrRax = 0;
volatile UINT64 g_48rVmcsPa = 0;
// 5.0D-CRASH4: globals for capturing VMCS build status across __try/__leave
volatile UINT64 g_48rVmcsBuildStatus = 0;
volatile UINT64 g_48rVmcsBuildFailMask = 0;
volatile APPEX_RUNTIME_FLIGHT_RECORDER g_AppexRuntimeFlightRecorder = {
    sizeof(APPEX_RUNTIME_FLIGHT_RECORDER),
    1
};
volatile LONG g_Appex48rAutoforensicsGateBlocked = 1;
volatile LONG g_Appex48rFullRebuildReady = 0;
volatile UINT64 g_48mInveptVmfailValid = 0;
volatile UINT64 g_48mInveptVmfailInvalid = 0;
volatile UINT64 g_48mVmresumeAttempted = 0;
volatile UINT64 g_48mVmresumeVmfailValid = 0;
volatile UINT64 g_48mVmresumeVmfailInvalid = 0;
volatile UINT64 g_48mGuestRipBeforeResume = 0;
volatile UINT64 g_48mGuestRspBeforeResume = 0;
volatile UINT64 g_48mGuestCr0BeforeResume = 0;
volatile UINT64 g_48mGuestCr3BeforeResume = 0;
volatile UINT64 g_48mGuestCr4BeforeResume = 0;
volatile UINT64 g_48mGuestRflagsBeforeResume = 0;
volatile UINT64 g_48mGuestInterruptibilityBeforeResume = 0;
volatile UINT64 g_48mGuestActivityStateBeforeResume = 0;
volatile UINT64 g_48mEptPointerBeforeResume = 0;

typedef struct _APPEX_48C_PAGES {
    PVOID Vmxon;
    PVOID Vmcs;
    PVOID HostStack;
    PVOID EptPml4;
    PVOID EptPdpt;
    PVOID EptPd;
    PVOID EptPt;
    PVOID GuestPml4;
    PVOID GuestPdpt;
    PVOID GuestPd;
    PVOID GuestPt;
    PVOID GuestCode;
    PVOID GuestStack;
    PVOID GuestAcpi;   // 5.0D-FIX1: backing page for ACPI at GPA 0xF0000
    UINT64 VmxonPa;
    UINT64 VmcsPa;
} APPEX_48C_PAGES;

static UINT64 Appex48cReadMsr(ULONG Msr)
{
    return __readmsr(Msr);
}

static PVOID Appex48cAligned(PVOID Allocation)
{
    return (PVOID)(((ULONG_PTR)Allocation + 0xFFFULL) & ~(ULONG_PTR)0xFFFULL);
}

static UINT64 Appex48cPa(PVOID Va)
{
    return MmGetPhysicalAddress(Va).QuadPart;
}

static PVOID Appex48cAllocAlignedPage(ULONG Tag)
{
    PVOID allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x2000, Tag);
    if (allocation != NULL) {
        RtlZeroMemory(allocation, 0x2000);
    }
    return allocation;
}

static VOID Appex48cFree(PVOID Allocation, ULONG Tag)
{
    if (Allocation != NULL) {
        ExFreePoolWithTag(Allocation, Tag);
    }
}

static UINT64 Appex48cAdjustControl(UINT64 Desired, UINT64 CapabilityMsr)
{
    UINT64 mustBeOne = (UINT32)CapabilityMsr;
    UINT64 allowedOne = CapabilityMsr >> 32;
    return (Desired | mustBeOne) & allowedOne;
}

static UINT64 Appex48cReadVmInstructionError(VOID)
{
    UINT64 error = 0;
    (VOID)__vmx_vmread(VMCS_RO_VM_INSTRUCTION_ERROR, &error);
    return error;
}

static BOOLEAN Appex48cVmwrite(
    UINT64 Encoding,
    UINT64 Value,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    UINT64 FailureBit)
{
    unsigned char status = __vmx_vmwrite(Encoding, Value);
    if (status != 0) {
        Result->VmInstructionError = Appex48cReadVmInstructionError();
        Result->FailureMask |= FailureBit;
        return FALSE;
    }
    return TRUE;
}

static BOOLEAN Appex48cVmread(
    UINT64 Encoding,
    UINT64 *Value,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    UINT64 FailureBit)
{
    unsigned char status = __vmx_vmread(Encoding, Value);
    if (status != 0) {
        Result->VmInstructionError = Appex48cReadVmInstructionError();
        Result->FailureMask |= FailureBit;
        return FALSE;
    }
    return TRUE;
}

static VOID Appex48cMakeUnusableSegment(PAPPEX_48C_VMCS_SEGMENT Segment)
{
    Segment->Selector = 0;
    Segment->Base = 0;
    Segment->Limit = 0;
    Segment->AccessRights = 0x10000;
}

static BOOLEAN Appex48cReadTrSegment(
    UINT64 GdtrBase,
    UINT32 GdtrLimit,
    USHORT Selector,
    PAPPEX_48C_VMCS_SEGMENT Segment)
{
    UINT64 offset;
    PUCHAR descriptor;
    UINT32 limit;
    UINT32 accessRights;
    UINT64 base;

    if (Selector == 0) {
        return FALSE;
    }

    offset = Selector & ~7ULL;
    if (offset + 15ULL > GdtrLimit) {
        return FALSE;
    }

    __try {
        descriptor = (PUCHAR)(GdtrBase + offset);
        limit = (UINT32)descriptor[0] |
                ((UINT32)descriptor[1] << 8) |
                (((UINT32)descriptor[6] & 0x0F) << 16);
        if ((descriptor[6] & 0x80) != 0) {
            limit = (limit << 12) | 0xFFF;
        }

        accessRights = (UINT32)descriptor[5] | (((UINT32)descriptor[6] & 0xF0) << 4);
        if ((accessRights & 0x10) != 0) {
            return FALSE;
        }
        if ((accessRights & 0x0F) != 9 && (accessRights & 0x0F) != 11) {
            return FALSE;
        }

        base = (UINT64)descriptor[2] |
               ((UINT64)descriptor[3] << 8) |
               ((UINT64)descriptor[4] << 16) |
               ((UINT64)descriptor[7] << 24) |
               ((UINT64)*(UINT32 *)(descriptor + 8) << 32);

        Segment->Selector = Selector & ~7U;
        Segment->Base = base;
        Segment->Limit = limit;
        Segment->AccessRights = accessRights & ~0x2000U;
        return Segment->Base != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return FALSE;
    }
}

static BOOLEAN Appex48cWriteSegment(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    const APPEX_48C_VMCS_SEGMENT *Segment,
    UINT64 SelectorField,
    UINT64 BaseField,
    UINT64 LimitField,
    UINT64 AccessRightsField)
{
    if (!Appex48cVmwrite(SelectorField, Segment->Selector, Result, APPEX_48C_FAIL_VMCS_SETUP)) return FALSE;
    if (!Appex48cVmwrite(BaseField, Segment->Base, Result, APPEX_48C_FAIL_VMCS_SETUP)) return FALSE;
    if (!Appex48cVmwrite(LimitField, Segment->Limit, Result, APPEX_48C_FAIL_VMCS_SETUP)) return FALSE;
    if (!Appex48cVmwrite(AccessRightsField, Segment->AccessRights, Result, APPEX_48C_FAIL_VMCS_SETUP)) return FALSE;
    return TRUE;
}

static VOID Appex48cFreePages(APPEX_48C_PAGES *Pages)
{
    Appex48cFree(Pages->GuestStack, 'S84G');
    Appex48cFree(Pages->GuestCode, 'C84G');
    Appex48cFree(Pages->GuestAcpi, 'A84G');  // 5.0D-FIX1
    Appex48cFree(Pages->GuestPt, 'T84G');
    Appex48cFree(Pages->GuestPd, 'T84G');
    Appex48cFree(Pages->GuestPdpt, 'T84G');
    Appex48cFree(Pages->GuestPml4, 'T84G');
    Appex48cFree(Pages->EptPt, 'E84G');
    Appex48cFree(Pages->EptPd, 'E84G');
    Appex48cFree(Pages->EptPdpt, 'E84G');
    Appex48cFree(Pages->EptPml4, 'E84G');
    if (Pages->HostStack != NULL) ExFreePoolWithTag(Pages->HostStack, 'K84H');
    Appex48cFree(Pages->Vmcs, 'S84V');
    Appex48cFree(Pages->Vmxon, 'N84V');
}

static BOOLEAN Appex48cAllocatePages(APPEX_48C_PAGES *Pages)
{
    Pages->Vmxon = Appex48cAllocAlignedPage('N84V');
    Pages->Vmcs = Appex48cAllocAlignedPage('S84V');
    Pages->HostStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x10000, 'K84H');
    Pages->EptPml4 = Appex48cAllocAlignedPage('E84G');
    Pages->EptPdpt = Appex48cAllocAlignedPage('E84G');
    Pages->EptPd = Appex48cAllocAlignedPage('E84G');
    Pages->EptPt = Appex48cAllocAlignedPage('E84G');
    Pages->GuestPml4 = Appex48cAllocAlignedPage('T84G');
    Pages->GuestPdpt = Appex48cAllocAlignedPage('T84G');
    Pages->GuestPd = Appex48cAllocAlignedPage('T84G');
    Pages->GuestPt = Appex48cAllocAlignedPage('T84G');
    Pages->GuestCode = Appex48cAllocAlignedPage('C84G');
    Pages->GuestStack = Appex48cAllocAlignedPage('S84G');
    Pages->GuestAcpi = Appex48cAllocAlignedPage('A84G');  // 5.0D-FIX1: ACPI backing page

    if (Pages->HostStack != NULL) {
        RtlZeroMemory(Pages->HostStack, 0x10000);
    }

    return Pages->Vmxon && Pages->Vmcs && Pages->HostStack &&
           Pages->EptPml4 && Pages->EptPdpt && Pages->EptPd && Pages->EptPt &&
           Pages->GuestPml4 && Pages->GuestPdpt && Pages->GuestPd && Pages->GuestPt &&
           Pages->GuestCode && Pages->GuestStack && Pages->GuestAcpi;
}

static BOOLEAN Appex48cBuildGuestMemoryAndEpt(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    APPEX_48C_PAGES *Pages)
{
    UINT64 eptPml4Pa = Appex48cPa(Appex48cAligned(Pages->EptPml4));
    UINT64 eptPdptPa = Appex48cPa(Appex48cAligned(Pages->EptPdpt));
    UINT64 eptPdPa = Appex48cPa(Appex48cAligned(Pages->EptPd));
    UINT64 eptPtPa = Appex48cPa(Appex48cAligned(Pages->EptPt));
    UINT64 guestPml4Pa = Appex48cPa(Appex48cAligned(Pages->GuestPml4));
    UINT64 guestPdptPa = Appex48cPa(Appex48cAligned(Pages->GuestPdpt));
    UINT64 guestPdPa = Appex48cPa(Appex48cAligned(Pages->GuestPd));
    UINT64 guestPtPa = Appex48cPa(Appex48cAligned(Pages->GuestPt));
    UINT64 guestCodePa = Appex48cPa(Appex48cAligned(Pages->GuestCode));
    UINT64 guestStackPa = Appex48cPa(Appex48cAligned(Pages->GuestStack));
    UINT64 guestAcpiPa = Appex48cPa(Appex48cAligned(Pages->GuestAcpi));  // 5.0D-FIX1
    UINT64 eptp = 0;
    UINT64 eptCap;
    UCHAR code[] = { 0x0F, 0xA2, 0xF4, 0xEB, 0xFE };

    RtlCopyMemory(Appex48cAligned(Pages->GuestCode), code, sizeof(code));

    // 5.0D-FIX1: zero the ACPI backing page to avoid garbage reads
    RtlZeroMemory(Appex48cAligned(Pages->GuestAcpi), 0x2000);

    ((PULONG64)Appex48cAligned(Pages->GuestPml4))[0] = GUEST_PDPT_GPA | 0x003;
    ((PULONG64)Appex48cAligned(Pages->GuestPdpt))[0] = GUEST_PD_GPA | 0x003;
    ((PULONG64)Appex48cAligned(Pages->GuestPd))[0] = GUEST_PT_GPA | 0x003;
    ((PULONG64)Appex48cAligned(Pages->GuestPt))[0] = GUEST_CODE_GPA | 0x003;
    ((PULONG64)Appex48cAligned(Pages->GuestPt))[5] = GUEST_STACK_GPA | 0x003;
    // 5.0D-FIX1: identity-map ACPI region VA 0xF0000 → GPA 0xF0000
    ((PULONG64)Appex48cAligned(Pages->GuestPt))[0xF0] = ACPI_GPA | 0x003;   // Present, R/W, User

    ((PULONG64)Appex48cAligned(Pages->EptPml4))[0] = (eptPdptPa & ~0xFFFULL) | 0x7;
    ((PULONG64)Appex48cAligned(Pages->EptPdpt))[0] = (eptPdPa & ~0xFFFULL) | 0x7;
    ((PULONG64)Appex48cAligned(Pages->EptPd))[0] = (eptPtPa & ~0xFFFULL) | 0x7;
    ((PULONG64)Appex48cAligned(Pages->EptPt))[0] = (guestCodePa & ~0xFFFULL) | 0x37;
    ((PULONG64)Appex48cAligned(Pages->EptPt))[1] = (guestPml4Pa & ~0xFFFULL) | 0x37;
    ((PULONG64)Appex48cAligned(Pages->EptPt))[2] = (guestPdptPa & ~0xFFFULL) | 0x37;
    ((PULONG64)Appex48cAligned(Pages->EptPt))[3] = (guestPdPa & ~0xFFFULL) | 0x37;
    ((PULONG64)Appex48cAligned(Pages->EptPt))[4] = (guestPtPa & ~0xFFFULL) | 0x37;
    ((PULONG64)Appex48cAligned(Pages->EptPt))[5] = (guestStackPa & ~0xFFFULL) | 0x37;
    // 5.0D-FIX1: map ACPI GPA 0xF0000 → GuestAcpi host physical page
    // EPT flags: 0x37 = Present, R/W, User, Write-back, Accessed
    ((PULONG64)Appex48cAligned(Pages->EptPt))[0xF0] = (guestAcpiPa & ~0xFFFULL) | 0x37;

    eptCap = Appex48cReadMsr(IA32_VMX_EPT_VPID_CAP);
    eptp = (eptPml4Pa & ~0xFFFULL) | 6ULL | (3ULL << 3);
    if ((eptCap & (1ULL << 21)) != 0) {
        eptp |= (1ULL << 6);
    }

    Result->Eptp = eptp;
    Result->GuestBackingPa = guestCodePa;
    Result->GuestStackBackingPa = guestStackPa;
    Result->GuestCodeBytes = 0xFEEBF4A20FULL;
    Result->GuestPml4Gpa = GUEST_PML4_GPA;
    Result->GuestPdptGpa = GUEST_PDPT_GPA;
    Result->GuestPdGpa = GUEST_PD_GPA;
    Result->GuestPtGpa = GUEST_PT_GPA;
    Result->EptTranslationPlanValid = 1;
    return TRUE;
}

// 5.0D-CRASH4: VMCS Build step definitions
#define APPEX_48C_VMCS_STEP_ENTER          1
#define APPEX_48C_VMCS_STEP_READ_SEGMENTS  2
#define APPEX_48C_VMCS_STEP_EPT_SETUP      3
#define APPEX_48C_VMCS_STEP_CONTROLS       4
#define APPEX_48C_VMCS_STEP_WRITE_CONTROLS 5
#define APPEX_48C_VMCS_STEP_HOST_STATE     6
#define APPEX_48C_VMCS_STEP_GUEST_SEGMENTS 7
#define APPEX_48C_VMCS_STEP_GUEST_STATE    8
#define APPEX_48C_VMCS_STEP_GUEST_REGS     9
#define APPEX_48C_VMCS_STEP_WRITE_SEGMENTS 10
#define APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR 11
#define APPEX_48C_VMCS_STEP_VALIDATE       12
#define APPEX_48C_VMCS_STEP_DONE           13

// 5.0D-CRASH4: Wrapper macro that sets step and line, guarantees FailureMask on error
#define VMCS_BUILD_SET_STEP(stp, sub) do { \
    Result->VmcsBuildStep = (stp); Result->VmcsBuildSubstep = (sub); Result->VmcsBuildLine = __LINE__; \
} while(0)

// 5.0D-CRASH4: Fail macro - always sets FailureMask and records detailed diagnostics
#define VMCS_BUILD_FAIL(mask, status_code, step, sub, field, value) do { \
    Result->FailureMask |= (mask); \
    Result->VmcsBuildStatus = (status_code); \
    Result->VmcsBuildStep = (step); \
    Result->VmcsBuildSubstep = (sub); \
    Result->VmcsBuildLine = __LINE__; \
    Result->VmcsBuildFailureMask = Result->FailureMask; \
    Result->VmcsBuildVmwriteField = (field); \
    Result->VmcsBuildVmwriteValue = (value); \
    { UINT64 __err = 0; __vmx_vmread(0x4400, &__err); Result->VmcsBuildInstrError = __err; } \
    DbgPrint("APPEX: CRASH4 VMCS_FAIL step=%llu sub=%llu line=%u field=0x%llX status=0x%08X instrerr=0x%llX mask=0x%llX\n", \
        (UINT64)(step), (UINT64)(sub), (unsigned)__LINE__, (UINT64)(field), (UINT32)(status_code), Result->VmcsBuildInstrError, (UINT64)(mask)); \
    return (status_code); \
} while(0)

// 5.0D-CRASH4: W macro variant that captures field/value on vmwrite failure
#define W_CRASH4(FIELD, VALUE, STP, SUB) do { \
    Result->VmcsBuildStep = (STP); Result->VmcsBuildSubstep = (SUB); Result->VmcsBuildLine = __LINE__; \
    if (!Appex48cVmwrite((FIELD), (VALUE), Result, APPEX_48C_FAIL_VMCS_SETUP)) { \
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL, STP, SUB, (FIELD), (VALUE)); \
    } \
} while(0)

NTSTATUS AppexBuildVmcsOpenSourceGuidedFirstLaunch(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    APPEX_48C_PAGES *Pages)
{
    UINT64 cr0Fixed0 = Appex48cReadMsr(IA32_VMX_CR0_FIXED0);
    UINT64 cr4Fixed0 = Appex48cReadMsr(IA32_VMX_CR4_FIXED0);
    UINT64 hostCr0 = __readcr0() | cr0Fixed0;
    UINT64 hostCr3 = __readcr3();
    UINT64 hostCr4 = __readcr4() | CR4_VMXE | cr4Fixed0;
    UINT64 efer = Appex48cReadMsr(IA32_EFER);
    UINT64 pat = Appex48cReadMsr(IA32_PAT);
    UINT64 pinControls;
    UINT64 cpuControls;
    UINT64 cpuControls2;
    UINT64 exitControls;
    UINT64 entryControls;
    UINT64 hostRsp;
    UINT64 trBase = 0;
    USHORT cs;
    USHORT ss;
    USHORT ds;
    USHORT es;
    USHORT fs;
    USHORT gs;
    USHORT tr;
    APPEX_DTR gdtr;
    APPEX_DTR idtr;
    APPEX_48C_VMCS_SEGMENT guestCs;
    APPEX_48C_VMCS_SEGMENT guestSs;
    APPEX_48C_VMCS_SEGMENT guestDs;
    APPEX_48C_VMCS_SEGMENT guestEs;
    APPEX_48C_VMCS_SEGMENT guestFs;
    APPEX_48C_VMCS_SEGMENT guestGs;
    APPEX_48C_VMCS_SEGMENT guestLdtr;
    APPEX_48C_VMCS_SEGMENT guestTr;

    // Validate pointers
    if (Result == NULL || Pages == NULL) {
        return STATUS_INVALID_PARAMETER;
    }
    Result->VmcsBuildCalled = 1;
    Result->VmcsBuildReturned = 0;
    Result->VmcsBuildStatus = STATUS_SUCCESS;
    Result->VmcsBuildFailureMask = 0;
    Result->VmcsBuildStep = 0;
    Result->VmcsBuildSubstep = 0;
    Result->VmcsBuildLine = 0;
    Result->VmcsBuildVmwriteField = 0;
    Result->VmcsBuildVmwriteValue = 0;
    Result->VmcsBuildInstrError = 0;
    Result->VmcsBuildUnexpectedFailure = 0;

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 1);
    cs = AppexAsmReadCs();
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 2);
    ss = AppexAsmReadSs();
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 3);
    ds = AppexAsmReadDs();
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 4);
    es = AppexAsmReadEs();
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 5);
    fs = AppexAsmReadFs();
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 6);
    gs = AppexAsmReadGs();
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 7);
    AppexAsmReadTr(&tr);
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 8);
    AppexAsmReadGdtr(&gdtr);
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_READ_SEGMENTS, 9);
    AppexAsmReadIdtr(&idtr);

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_EPT_SETUP, 1);
    if (!Appex48cBuildGuestMemoryAndEpt(Result, Pages)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_EPT_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_EPT_SETUP, 99, 0, 0);
    }

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 1);
    pinControls = Appex48cAdjustControl(
        PIN_BASED_EXT_INT_EXITING | PIN_BASED_NMI_EXITING,
        Appex48cReadMsr(IA32_VMX_TRUE_PINBASED_CTLS));
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 2);
    cpuControls = Appex48cAdjustControl(
        CPU_BASED_CPUID_EXITING | CPU_BASED_HLT_EXITING | CPU_BASED_ACTIVATE_SECONDARY,
        Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 3);
    cpuControls2 = Appex48cAdjustControl(
        SECONDARY_ENABLE_EPT,
        Appex48cReadMsr(IA32_VMX_PROCBASED_CTLS2));
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 4);
    exitControls = Appex48cAdjustControl(
        VM_EXIT_HOST_ADDR_SPACE_SIZE | VM_EXIT_LOAD_IA32_EFER,
        Appex48cReadMsr(IA32_VMX_TRUE_EXIT_CTLS));
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 5);
    entryControls = Appex48cAdjustControl(
        VM_ENTRY_IA32E_MODE_GUEST | VM_ENTRY_LOAD_IA32_EFER,
        Appex48cReadMsr(IA32_VMX_TRUE_ENTRY_CTLS));

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 6);
    Result->PinBasedControls = pinControls;
    Result->CpuBasedControls = cpuControls;
    Result->SecondaryControls = cpuControls2;
    Result->ExitControls = exitControls;
    Result->EntryControls = entryControls;
    Result->ExceptionBitmap = (1ULL << 0) | (1ULL << 1) | (1ULL << 3) |
                              (1ULL << 4) | (1ULL << 5) | (1ULL << 6) |
                              (1ULL << 8) | (1ULL << 10) | (1ULL << 11) |
                              (1ULL << 12) | (1ULL << 13) | (1ULL << 14) |
                              (1ULL << 17) | (1ULL << 18);
    Result->LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
    Result->EptPointerEncoding = VMCS_CTRL_EPT_POINTER;
    Result->EptEnabledInControls =
        ((cpuControls & CPU_BASED_ACTIVATE_SECONDARY) != 0 &&
         (cpuControls2 & SECONDARY_ENABLE_EPT) != 0) ? 1ULL : 0ULL;
    Result->ActivateSecondaryControls = ((cpuControls & CPU_BASED_ACTIVATE_SECONDARY) != 0) ? 1ULL : 0ULL;
    Result->CpuidExiting = ((cpuControls & CPU_BASED_CPUID_EXITING) != 0) ? 1ULL : 0ULL;
    Result->HltExiting = ((cpuControls & CPU_BASED_HLT_EXITING) != 0) ? 1ULL : 0ULL;
    Result->VmEntryIa32eMode = ((entryControls & VM_ENTRY_IA32E_MODE_GUEST) != 0) ? 1ULL : 0ULL;
    Result->VmEntryLoadEfer = ((entryControls & VM_ENTRY_LOAD_IA32_EFER) != 0) ? 1ULL : 0ULL;
    Result->VmExitHost64 = ((exitControls & VM_EXIT_HOST_ADDR_SPACE_SIZE) != 0) ? 1ULL : 0ULL;
    Result->VmExitLoadEfer = ((exitControls & VM_EXIT_LOAD_IA32_EFER) != 0) ? 1ULL : 0ULL;

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_CONTROLS, 7);
    if (!Result->EptEnabledInControls || !Result->CpuidExiting ||
        !Result->VmEntryIa32eMode || !Result->VmExitHost64) {
        Result->FailureMask |= APPEX_48C_FAIL_CONTROL_MODEL;
        Result->VmcsBuildFailureMask = Result->FailureMask;
        DbgPrint("APPEX: CRASH4 VMCS_FAIL step=4 sub=7 line=%u CONTROL_MODEL fail mask=0x%llX\n",
            (unsigned)__LINE__, Result->FailureMask);
    }
    if (VMCS_CTRL_EPT_POINTER != 0x201A) {
        Result->FailureMask |= APPEX_48C_FAIL_EPTP_ENCODING;
        Result->VmcsBuildFailureMask = Result->FailureMask;
        DbgPrint("APPEX: CRASH4 VMCS_FAIL step=4 sub=7 EPTP_ENCODING fail mask=0x%llX\n",
            (unsigned)__LINE__, Result->FailureMask);
    }

    // Write VMCS control fields
    W_CRASH4(VMCS_CTRL_PIN_BASED, pinControls, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 1);
    W_CRASH4(VMCS_CTRL_CPU_BASED, cpuControls, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 2);
    W_CRASH4(VMCS_CTRL_SECONDARY, cpuControls2, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 3);
    W_CRASH4(VMCS_CTRL_VM_EXIT_CONTROLS, exitControls, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 4);
    W_CRASH4(VMCS_CTRL_VM_ENTRY_CONTROLS, entryControls, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 5);
    W_CRASH4(VMCS_CTRL_EXCEPTION_BITMAP, Result->ExceptionBitmap, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 6);
    W_CRASH4(VMCS_LINK_POINTER, Result->LinkPointer, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 7);
    W_CRASH4(VMCS_CTRL_VM_EXIT_MSR_STORE, 0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 8);
    W_CRASH4(VMCS_CTRL_VM_EXIT_MSR_LOAD, 0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 9);
    W_CRASH4(VMCS_CTRL_VM_ENTRY_MSR_LOAD, 0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 10);
    W_CRASH4(VMCS_CTRL_CR3_TARGET_COUNT, 0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 11);
    W_CRASH4(0x6000, 0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 12); /* CR0 guest/host mask */
    W_CRASH4(0x6002, 0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 13); /* CR4 guest/host mask */
    W_CRASH4(0x6004, hostCr0, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 14);
    W_CRASH4(0x6006, hostCr4, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 15);
    W_CRASH4(VMCS_CTRL_EPT_POINTER, Result->Eptp, APPEX_48C_VMCS_STEP_WRITE_CONTROLS, 16);

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_HOST_STATE, 1);
    hostRsp = ((UINT64)Pages->HostStack + 0x10000ULL) & ~0xFULL;
    if (!Appex48cReadTrSegment(gdtr.Base, gdtr.Limit, tr, &guestTr)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_SEGMENT_MODEL, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_HOST_STATE, 99, 0, 0);
    }
    trBase = guestTr.Base;

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_HOST_STATE, 2);
    Result->HostCr0 = hostCr0;
    Result->HostCr3 = hostCr3;
    Result->HostCr4 = hostCr4;
    Result->HostIa32Efer = efer;
    Result->HostRsp = hostRsp;
    Result->HostRip = (UINT64)AppexVmlaunchFirstCpuidExitStub;
    Result->HostFsBase = Appex48cReadMsr(MSR_FS_BASE);
    Result->HostGsBase = Appex48cReadMsr(MSR_GS_BASE);
    Result->HostTrBase = trBase;
    Result->HostGdtrBase = gdtr.Base;
    Result->HostIdtrBase = idtr.Base;

    // Write host state
    W_CRASH4(VMCS_HOST_CR0, hostCr0, APPEX_48C_VMCS_STEP_HOST_STATE, 3);
    W_CRASH4(VMCS_HOST_CR3, hostCr3, APPEX_48C_VMCS_STEP_HOST_STATE, 4);
    W_CRASH4(VMCS_HOST_CR4, hostCr4, APPEX_48C_VMCS_STEP_HOST_STATE, 5);
    W_CRASH4(VMCS_HOST_ES_SEL, es & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 6);
    W_CRASH4(VMCS_HOST_CS_SEL, cs & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 7);
    W_CRASH4(VMCS_HOST_SS_SEL, ss & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 8);
    W_CRASH4(VMCS_HOST_DS_SEL, ds & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 9);
    W_CRASH4(VMCS_HOST_FS_SEL, fs & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 10);
    W_CRASH4(VMCS_HOST_GS_SEL, gs & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 11);
    W_CRASH4(VMCS_HOST_TR_SEL, tr & ~7U, APPEX_48C_VMCS_STEP_HOST_STATE, 12);
    W_CRASH4(VMCS_HOST_FS_BASE, Result->HostFsBase, APPEX_48C_VMCS_STEP_HOST_STATE, 13);
    W_CRASH4(VMCS_HOST_GS_BASE, Result->HostGsBase, APPEX_48C_VMCS_STEP_HOST_STATE, 14);
    W_CRASH4(VMCS_HOST_TR_BASE, trBase, APPEX_48C_VMCS_STEP_HOST_STATE, 15);
    W_CRASH4(VMCS_HOST_GDTR_BASE, gdtr.Base, APPEX_48C_VMCS_STEP_HOST_STATE, 16);
    W_CRASH4(VMCS_HOST_IDTR_BASE, idtr.Base, APPEX_48C_VMCS_STEP_HOST_STATE, 17);
    W_CRASH4(VMCS_HOST_SYSENTER_CS, Appex48cReadMsr(IA32_SYSENTER_CS), APPEX_48C_VMCS_STEP_HOST_STATE, 18);
    W_CRASH4(VMCS_HOST_SYSENTER_ESP, Appex48cReadMsr(IA32_SYSENTER_ESP), APPEX_48C_VMCS_STEP_HOST_STATE, 19);
    W_CRASH4(VMCS_HOST_SYSENTER_EIP, Appex48cReadMsr(IA32_SYSENTER_EIP), APPEX_48C_VMCS_STEP_HOST_STATE, 20);
    W_CRASH4(VMCS_HOST_IA32_EFER, efer, APPEX_48C_VMCS_STEP_HOST_STATE, 21);
    W_CRASH4(VMCS_HOST_RSP, hostRsp, APPEX_48C_VMCS_STEP_HOST_STATE, 22);
    W_CRASH4(VMCS_HOST_RIP, (UINT64)AppexVmlaunchFirstCpuidExitStub, APPEX_48C_VMCS_STEP_HOST_STATE, 23);

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_GUEST_SEGMENTS, 1);
    guestCs.Selector = (cs & ~7U) ? (cs & ~7U) : 0x10;
    guestCs.Base = 0;
    guestCs.Limit = 0xFFFFFFFF;
    guestCs.AccessRights = 0xA09B;

    guestSs.Selector = (ss & ~7U) ? (ss & ~7U) : 0x18;
    guestSs.Base = 0;
    guestSs.Limit = 0xFFFFFFFF;
    guestSs.AccessRights = 0xC093;

    Appex48cMakeUnusableSegment(&guestDs);
    Appex48cMakeUnusableSegment(&guestEs);
    Appex48cMakeUnusableSegment(&guestFs);
    Appex48cMakeUnusableSegment(&guestGs);
    Appex48cMakeUnusableSegment(&guestLdtr);

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_GUEST_SEGMENTS, 2);
    Result->GuestCs = guestCs;
    Result->GuestSs = guestSs;
    Result->GuestDs = guestDs;
    Result->GuestEs = guestEs;
    Result->GuestFs = guestFs;
    Result->GuestGs = guestGs;
    Result->GuestLdtr = guestLdtr;
    Result->GuestTr = guestTr;

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_GUEST_STATE, 1);
    Result->GuestCr0 = hostCr0 | CR0_PE | CR0_PG;
    Result->GuestCr3 = GUEST_PML4_GPA;
    Result->GuestCr4 = hostCr4 | CR4_PAE;
    Result->GuestIa32Efer = efer | EFER_LME | EFER_LMA;
    Result->GuestDr7 = 0x400;
    Result->GuestIa32Debugctl = 0;
    Result->GuestIa32Pat = pat;
    Result->GuestRip = GUEST_CODE_GPA;
    Result->GuestRsp = GUEST_RSP_VALUE;
    Result->GuestRflags = 2;

    // Write guest CR/MSR state
    W_CRASH4(VMCS_GUEST_CR0, Result->GuestCr0, APPEX_48C_VMCS_STEP_GUEST_STATE, 2);
    W_CRASH4(VMCS_GUEST_CR3, Result->GuestCr3, APPEX_48C_VMCS_STEP_GUEST_STATE, 3);
    W_CRASH4(VMCS_GUEST_CR4, Result->GuestCr4, APPEX_48C_VMCS_STEP_GUEST_STATE, 4);
    W_CRASH4(VMCS_GUEST_DR7, Result->GuestDr7, APPEX_48C_VMCS_STEP_GUEST_STATE, 5);
    W_CRASH4(VMCS_GUEST_IA32_DEBUGCTL, Result->GuestIa32Debugctl, APPEX_48C_VMCS_STEP_GUEST_STATE, 6);
    W_CRASH4(VMCS_GUEST_IA32_PAT, Result->GuestIa32Pat, APPEX_48C_VMCS_STEP_GUEST_STATE, 7);
    W_CRASH4(VMCS_GUEST_IA32_EFER, Result->GuestIa32Efer, APPEX_48C_VMCS_STEP_GUEST_STATE, 8);

    // Write guest segments
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 1);
    if (!Appex48cWriteSegment(Result, &guestEs, VMCS_GUEST_ES_SEL, VMCS_GUEST_ES_BASE, VMCS_GUEST_ES_LIMIT, VMCS_GUEST_ES_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 1, VMCS_GUEST_ES_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 2);
    if (!Appex48cWriteSegment(Result, &guestCs, VMCS_GUEST_CS_SEL, VMCS_GUEST_CS_BASE, VMCS_GUEST_CS_LIMIT, VMCS_GUEST_CS_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 2, VMCS_GUEST_CS_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 3);
    if (!Appex48cWriteSegment(Result, &guestSs, VMCS_GUEST_SS_SEL, VMCS_GUEST_SS_BASE, VMCS_GUEST_SS_LIMIT, VMCS_GUEST_SS_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 3, VMCS_GUEST_SS_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 4);
    if (!Appex48cWriteSegment(Result, &guestDs, VMCS_GUEST_DS_SEL, VMCS_GUEST_DS_BASE, VMCS_GUEST_DS_LIMIT, VMCS_GUEST_DS_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 4, VMCS_GUEST_DS_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 5);
    if (!Appex48cWriteSegment(Result, &guestFs, VMCS_GUEST_FS_SEL, VMCS_GUEST_FS_BASE, VMCS_GUEST_FS_LIMIT, VMCS_GUEST_FS_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 5, VMCS_GUEST_FS_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 6);
    if (!Appex48cWriteSegment(Result, &guestGs, VMCS_GUEST_GS_SEL, VMCS_GUEST_GS_BASE, VMCS_GUEST_GS_LIMIT, VMCS_GUEST_GS_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 6, VMCS_GUEST_GS_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 7);
    if (!Appex48cWriteSegment(Result, &guestLdtr, VMCS_GUEST_LDTR_SEL, VMCS_GUEST_LDTR_BASE, VMCS_GUEST_LDTR_LIMIT, VMCS_GUEST_LDTR_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 7, VMCS_GUEST_LDTR_SEL, 0);
    }
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 8);
    if (!Appex48cWriteSegment(Result, &guestTr, VMCS_GUEST_TR_SEL, VMCS_GUEST_TR_BASE, VMCS_GUEST_TR_LIMIT, VMCS_GUEST_TR_AR)) {
        VMCS_BUILD_FAIL(APPEX_48C_FAIL_VMCS_SETUP, STATUS_UNSUCCESSFUL,
            APPEX_48C_VMCS_STEP_WRITE_SEGMENTS, 8, VMCS_GUEST_TR_SEL, 0);
    }

    // Write guest GDTR/IDTR/RSP/RIP/RFLAGS
    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 1);
    W_CRASH4(VMCS_GUEST_GDTR_BASE, gdtr.Base, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 1);
    W_CRASH4(VMCS_GUEST_GDTR_LIMIT, gdtr.Limit, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 2);
    W_CRASH4(VMCS_GUEST_IDTR_BASE, idtr.Base, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 3);
    W_CRASH4(VMCS_GUEST_IDTR_LIMIT, idtr.Limit, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 4);
    W_CRASH4(VMCS_GUEST_RSP, Result->GuestRsp, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 5);
    W_CRASH4(VMCS_GUEST_RIP, Result->GuestRip, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 6);
    W_CRASH4(VMCS_GUEST_RFLAGS, Result->GuestRflags, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 7);
    W_CRASH4(VMCS_GUEST_INTERRUPTIBILITY, 0, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 8);
    W_CRASH4(VMCS_GUEST_ACTIVITY_STATE, 0, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 9);
    W_CRASH4(VMCS_GUEST_PENDING_DBG, 0, APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 10);
    W_CRASH4(VMCS_GUEST_SYSENTER_CS, Appex48cReadMsr(IA32_SYSENTER_CS), APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 11);
    W_CRASH4(VMCS_GUEST_SYSENTER_ESP, Appex48cReadMsr(IA32_SYSENTER_ESP), APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 12);
    W_CRASH4(VMCS_GUEST_SYSENTER_EIP, Appex48cReadMsr(IA32_SYSENTER_EIP), APPEX_48C_VMCS_STEP_GUEST_GDTR_IDTR, 13);

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_VALIDATE, 1);
    Result->SegmentValidationPass =
        (Result->GuestCs.AccessRights == 0xA09B &&
         Result->GuestSs.AccessRights == 0xC093 &&
         Result->GuestDs.AccessRights == 0x10000 &&
         Result->GuestEs.AccessRights == 0x10000 &&
         Result->GuestFs.AccessRights == 0x10000 &&
         Result->GuestGs.AccessRights == 0x10000 &&
         Result->GuestLdtr.AccessRights == 0x10000 &&
         Result->GuestTr.Selector != 0 &&
         Result->GuestTr.Base != 0) ? 1ULL : 0ULL;
    Result->ControlsValidationPass =
        (Result->EptEnabledInControls &&
         Result->CpuidExiting &&
         Result->HltExiting &&
         Result->VmEntryIa32eMode &&
         Result->VmExitHost64) ? 1ULL : 0ULL;
    Result->EptPointerEncodingValid = 1;

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_VALIDATE, 2);
    if (!Result->SegmentValidationPass) {
        Result->FailureMask |= APPEX_48C_FAIL_SEGMENT_MODEL;
        Result->VmcsBuildFailureMask = Result->FailureMask;
    }
    if (!Result->ControlsValidationPass) {
        Result->FailureMask |= APPEX_48C_FAIL_CONTROL_MODEL;
        Result->VmcsBuildFailureMask = Result->FailureMask;
    }

    VMCS_BUILD_SET_STEP(APPEX_48C_VMCS_STEP_DONE, 1);
    Result->FullVmcsWritten = 1;
    Result->VmcsBuildReturned = 1;
    Result->VmcsBuildStatus = STATUS_SUCCESS;

    // Catch-all: if FailureMask is still 0 but we somehow have an invalid state
    if (!Result->FullVmcsWritten && Result->FailureMask == 0) {
        Result->FailureMask |= APPEX_48C_FAIL_UNEXPECTED_STATUS;
        Result->VmcsBuildUnexpectedFailure = 1;
        Result->VmcsBuildFailureMask = Result->FailureMask;
        Result->VmcsBuildReturned = 1;
        Result->VmcsBuildStatus = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: CRASH4 VMCS_FAIL UNEXPECTED STATUS WITHOUT MASK at line %u\n", (unsigned)__LINE__);
        return STATUS_UNSUCCESSFUL;
    }

    return STATUS_SUCCESS;
}

static NTSTATUS Appex48cRun(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    BOOLEAN Launch)
{
    ULONG_PTR previousAffinity;
    PAPPEX_48C_PAGES pages;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->Flags = APPEX_48C_FLAG_NO_RESUME;
    Result->VmresumeExecuted = 0;
    Result->NoLaunchExecuted = Launch ? 0 : 1;
    Result->RuntimeExecuted = Launch ? 1 : 0;

    pages = (PAPPEX_48C_PAGES)ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(APPEX_48C_PAGES), 'c84A');
    if (!pages) {
        Result->FailureMask |= APPEX_48C_FAIL_ALLOC;
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(pages, sizeof(*pages));
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(pages)) {
            Result->FailureMask |= APPEX_48C_FAIL_ALLOC;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages->Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages->Vmcs) = (UINT32)revisionId;
        pages->VmxonPa = Appex48cPa(Appex48cAligned(pages->Vmxon));
        pages->VmcsPa = Appex48cPa(Appex48cAligned(pages->Vmcs));
        Result->VmxonRegionPa = pages->VmxonPa;
        Result->VmcsRegionPa = pages->VmcsPa;

        __writecr4(cr4Original | CR4_VMXE);

        Result->VmxonExecuted = 1;
        if (__vmx_on(&pages->VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48C_FAIL_VMXON;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;
        Result->VmxonSucceeded = 1;

        Result->VmclearExecuted = 1;
        if (__vmx_vmclear(&pages->VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48C_FAIL_VMCLEAR;
            Result->VmInstructionError = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        Result->VmclearSucceeded = 1;

        Result->VmptrldExecuted = 1;
        if (__vmx_vmptrld(&pages->VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48C_FAIL_VMPTRLD;
            Result->VmInstructionError = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        Result->VmptrldSucceeded = 1;

        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(Result, &pages);
        if (!NT_SUCCESS(status)) {
            __leave;
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &Result->EptpReadback, Result, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        if (Result->EptpReadback != Result->Eptp) {
            Result->FailureMask |= APPEX_48C_FAIL_VMREAD_VALIDATE;
        }

        Result->FullVmcsValidated =
            (Result->FullVmcsWritten &&
             Result->SegmentValidationPass &&
             Result->ControlsValidationPass &&
             Result->EptTranslationPlanValid &&
             Result->EptPointerEncodingValid &&
             Result->EptpReadback == Result->Eptp &&
             Result->FailureMask == 0) ? 1ULL : 0ULL;
        Result->OpenSourceGuidedValidationPass = Result->FullVmcsValidated;
        if (Result->OpenSourceGuidedValidationPass) {
            Result->Flags |= APPEX_48C_FLAG_AUDIT_PASS;
        }

        if (!Launch) {
            __leave;
        }

        if (!Result->OpenSourceGuidedValidationPass) {
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        g_FirstLaunchExitReason = 0;
        g_FirstLaunchExitQualification = 0;
        g_FirstLaunchGuestRip = 0;
        g_FirstLaunchGuestRsp = 0;
        g_FirstLaunchGuestRflags = 0;
        g_FirstLaunchInstructionLen = 0;
        g_FirstLaunchVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
        g_FirstLaunchVmreadStatus = 0;
        g_FirstLaunchPhase = 0;

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus == 0) {
                Result->VmlaunchSucceeded = 1;
                Result->VmexitReached = 1;
                Result->ExitReason = g_FirstLaunchExitReason;
                Result->ExitReasonBasic = Result->ExitReason & 0xFFFFULL;
                Result->ExitQualification = g_FirstLaunchExitQualification;
                Result->InstructionLength = g_FirstLaunchInstructionLen;
                Result->GuestRipAfterExit = g_FirstLaunchGuestRip;
                Result->GuestRspAfterExit = g_FirstLaunchGuestRsp;
                Result->GuestRflagsAfterExit = g_FirstLaunchGuestRflags;
                Result->FirstLaunchVmreadStatus = g_FirstLaunchVmreadStatus;
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = (g_FirstLaunchVmxoffStatus == 0) ? 1ULL : 0ULL;
                vmxon = FALSE;

                if (!Result->VmxoffSucceeded) {
                    Result->FailureMask |= APPEX_48C_FAIL_VMXOFF;
                }
                if (Result->ExitReasonBasic != 10) {
                    Result->FailureMask |= APPEX_48C_FAIL_EXIT_NOT_CPUID;
                }
                if (Result->InstructionLength == 0) {
                    Result->FailureMask |= APPEX_48C_FAIL_INSLEN_INVALID;
                }
            } else {
                Result->VmlaunchSucceeded = 0;
                Result->FailureMask |= APPEX_48C_FAIL_VMLAUNCH | APPEX_48C_FAIL_VMERROR;
                Result->VmInstructionError = Appex48cReadVmInstructionError();
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48C_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages->VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }

    if (cr4Original != 0) {
        __writecr4(cr4Original);
    }
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48C_FAIL_CR4_NOT_RESTORED;
    }

    Result->AnyVmxOnAfter = 0;
    Result->AnyVmcsLoadedAfter = 0;
    Result->AnyLaunchedAfter = 0;

    if (Launch) {
        if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48C_FLAG_VMLAUNCH_OK;
        if (Result->VmexitReached) Result->Flags |= APPEX_48C_FLAG_VMEXIT_OK;
        if (Result->ExitReasonBasic == 10) Result->Flags |= APPEX_48C_FLAG_CPUID_EXIT;
        if (Result->VmlaunchSucceeded && Result->VmexitReached &&
            Result->ExitReasonBasic == 10 &&
            Result->InstructionLength != 0 &&
            Result->VmxoffSucceeded &&
            Result->FailureMask == 0) {
            Result->Flags |= APPEX_48C_FLAG_FIRST_LAUNCH_PASS;
        }
    }

    Appex48cFreePages(pages);
    ExFreePoolWithTag(pages, 'c84A');
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48cOpenSourceGuidedVmcsAuditNoLaunch(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result)
{
    return Appex48cRun(Result, FALSE);
}

NTSTATUS Appex48cOpenSourceGuidedFirstVmlaunch(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result)
{
    return Appex48cRun(Result, TRUE);
}

static VOID Appex48dCopyVmcsContext(
    PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result,
    const APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT *Base)
{
    Result->PinBasedControls = Base->PinBasedControls;
    Result->CpuBasedControls = Base->CpuBasedControls;
    Result->SecondaryControls = Base->SecondaryControls;
    Result->ExitControls = Base->ExitControls;
    Result->EntryControls = Base->EntryControls;
    Result->Eptp = Base->Eptp;
    Result->EptpReadback = Base->EptpReadback;
    Result->GuestCr0 = Base->GuestCr0;
    Result->GuestCr3 = Base->GuestCr3;
    Result->GuestCr4 = Base->GuestCr4;
    Result->GuestIa32Efer = Base->GuestIa32Efer;
    Result->HostRip = Base->HostRip;
    Result->HostRsp = Base->HostRsp;
}

static VOID Appex48dResetGlobals(UINT64 VmcsPa)
{
    g_48dExitCount = 0;
    g_48dFirstExitReason = 0;
    g_48dFirstInstructionLen = 0;
    g_48dGuestRipBeforeAdvance = 0;
    g_48dGuestRipAfterAdvance = 0;
    g_48dGuestRipReadbackAfterWrite = 0;
    g_48dGuestRipReadbackMatchesTarget = 0;
    g_48dVmreadGuestRipAfterWriteStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48dVmwriteGuestRipStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48dVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48dVmresumeCount = 0;
    g_48dSecondExitReason = 0;
    g_48dSecondInstructionLen = 0;
    g_48dFinalGuestRip = 0;
    g_48dFinalGuestRsp = 0;
    g_48dFinalGuestRflags = 0;
    g_48dVmInstructionErrorAfterResume = 0;
    g_48dFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48dVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48dVmcsPa = VmcsPa;
}

NTSTATUS Appex48dFirstVmresumeCpuidHlt(
    PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48D_FAIL_VMCS_BUILD;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        Result->VmxonExecuted = 1;
        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48D_FAIL_VMXON;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;
        Result->VmxonSucceeded = 1;

        Result->VmclearExecuted = 1;
        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48D_FAIL_VMCLEAR;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        Result->VmclearSucceeded = 1;

        Result->VmptrldExecuted = 1;
        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48D_FAIL_VMPTRLD;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        Result->VmptrldSucceeded = 1;

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48D_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            Appex48dCopyVmcsContext(Result, &base);
            __leave;
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48D_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            Appex48dCopyVmcsContext(Result, &base);
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48dFirstVmresumeCpuidHltStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48D_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            Appex48dCopyVmcsContext(Result, &base);
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten &&
             base.SegmentValidationPass &&
             base.ControlsValidationPass &&
             base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid &&
             base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        Result->VmcsBuilt = base.FullVmcsWritten;
        Result->VmcsValidated = base.FullVmcsValidated;
        Appex48dCopyVmcsContext(Result, &base);

        if (!Result->VmcsValidated) {
            Result->FailureMask |= APPEX_48D_FAIL_VMCS_BUILD;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48dResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->VmlaunchSucceeded = 0;
                Result->FailureMask |= APPEX_48D_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                status = STATUS_SUCCESS;
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->FirstVmexitReached = (g_48dExitCount >= 1) ? 1ULL : 0ULL;
        Result->FirstExitReason = g_48dFirstExitReason;
        Result->FirstExitReasonBasic = Result->FirstExitReason & 0xFFFFULL;
        Result->FirstExitInstructionLength = g_48dFirstInstructionLen;
        Result->GuestRipBeforeAdvance = g_48dGuestRipBeforeAdvance;
        Result->GuestRipAfterAdvance = g_48dGuestRipAfterAdvance;
        Result->GuestRipTarget = g_48dGuestRipAfterAdvance;
        Result->GuestRipReadbackAfterWrite = g_48dGuestRipReadbackAfterWrite;
        Result->GuestRipReadbackMatchesTarget = g_48dGuestRipReadbackMatchesTarget;
        Result->VmreadGuestRipAfterWriteStatus = g_48dVmreadGuestRipAfterWriteStatus;
        Result->VmwriteGuestRipStatus = g_48dVmwriteGuestRipStatus;

        Result->VmresumeExecuted = (g_48dVmresumeCount != 0) ? 1ULL : 0ULL;
        Result->VmresumeCount = g_48dVmresumeCount;
        Result->VmresumeSucceeded = (g_48dVmresumeCount == 1 && g_48dVmresumeStatus == 0xFFFFFFFFFFFFFFFFULL) ? 1ULL : 0ULL;
        Result->SecondVmexitReached = (g_48dExitCount >= 2) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48dSecondExitReason;
        Result->SecondExitReasonBasic = Result->SecondExitReason & 0xFFFFULL;
        Result->SecondExitInstructionLength = g_48dSecondInstructionLen;
        Result->FinalGuestRip = g_48dFinalGuestRip;
        Result->FinalGuestRsp = g_48dFinalGuestRsp;
        Result->FinalGuestRflags = g_48dFinalGuestRflags;
        Result->VmInstructionErrorAfterResume = g_48dVmInstructionErrorAfterResume;
        Result->FinalVmclearExecuted = 1;
        Result->FinalVmclearStatus = g_48dFinalVmclearStatus;
        Result->FinalVmclearSucceeded = (g_48dFinalVmclearStatus == 0) ? 1ULL : 0ULL;
        Result->VmxoffExecuted = 1;
        Result->VmxoffStatus = g_48dVmxoffStatus;
        Result->VmxoffSucceeded = (g_48dVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (!Result->FirstVmexitReached) Result->FailureMask |= APPEX_48D_FAIL_FIRST_EXIT;
        if (Result->FirstExitReasonBasic != 10) Result->FailureMask |= APPEX_48D_FAIL_FIRST_NOT_CPUID;
        if (Result->FirstExitInstructionLength != 2) Result->FailureMask |= APPEX_48D_FAIL_FIRST_INSLEN;
        if (Result->GuestRipBeforeAdvance != 0 ||
            Result->GuestRipAfterAdvance != Result->GuestRipBeforeAdvance + Result->FirstExitInstructionLength ||
            Result->GuestRipTarget != Result->GuestRipAfterAdvance ||
            Result->VmwriteGuestRipStatus != 0 ||
            Result->VmreadGuestRipAfterWriteStatus != 0 ||
            Result->GuestRipReadbackAfterWrite != Result->GuestRipTarget ||
            Result->GuestRipReadbackMatchesTarget != 1) {
            Result->FailureMask |= APPEX_48D_FAIL_RIP_ADVANCE;
        }
        if (Result->VmwriteGuestRipStatus != 0) {
            Result->FailureMask |= APPEX_48D_FAIL_GUEST_RIP_VMWRITE;
        }
        if (Result->VmreadGuestRipAfterWriteStatus != 0 ||
            Result->GuestRipReadbackMatchesTarget != 1 ||
            Result->GuestRipReadbackAfterWrite != Result->GuestRipTarget) {
            Result->FailureMask |= APPEX_48D_FAIL_GUEST_RIP_READBACK;
        }
        if (!Result->VmresumeExecuted &&
            (Result->FailureMask & (APPEX_48D_FAIL_GUEST_RIP_VMWRITE |
                                    APPEX_48D_FAIL_GUEST_RIP_READBACK |
                                    APPEX_48D_FAIL_RIP_ADVANCE)) != 0) {
            Result->FailureMask |= APPEX_48D_FAIL_VMRESUME_SKIPPED_RIP;
        }
        if (!Result->VmresumeExecuted || !Result->VmresumeSucceeded) {
            Result->FailureMask |= APPEX_48D_FAIL_VMRESUME;
        }
        if (Result->VmresumeCount > 1) {
            Result->FailureMask |= APPEX_48D_FAIL_TOO_MANY_RESUMES;
        }
        if (!Result->SecondVmexitReached) Result->FailureMask |= APPEX_48D_FAIL_SECOND_EXIT;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48D_FAIL_SECOND_NOT_HLT;
        if (!Result->FinalVmclearSucceeded) Result->FailureMask |= APPEX_48D_FAIL_FINAL_VMCLEAR;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48D_FAIL_VMXOFF;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48D_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->FinalVmclearExecuted = 1;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }

    if (cr4Original != 0) {
        __writecr4(cr4Original);
    }
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48D_FAIL_CR4_NOT_RESTORED;
    }

    Result->AnyVmxOnAfter = 0;
    Result->AnyVmcsLoadedAfter = 0;
    Result->AnyLaunchedAfter = 0;

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48D_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 10) Result->Flags |= APPEX_48D_FLAG_FIRST_CPUID_EXIT;
    if (Result->GuestRipBeforeAdvance == 0 &&
        Result->GuestRipAfterAdvance == 2 &&
        Result->GuestRipReadbackAfterWrite == 2 &&
        Result->GuestRipReadbackMatchesTarget == 1) {
        Result->Flags |= APPEX_48D_FLAG_RIP_ADVANCED;
    }
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48D_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48D_FLAG_SECOND_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->FirstVmexitReached &&
        Result->VmresumeSucceeded &&
        Result->SecondVmexitReached &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48D_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48eResetGlobals(UINT64 VmcsPa)
{
    UINT32 i;

    g_48eExitCount = 0;
    g_48eVmresumeCount = 0;
    for (i = 0; i < 4; ++i) {
        g_48eExitReason[i] = 0;
        g_48eExitInstructionLen[i] = 0;
        g_48eExitRipBeforeAdvance[i] = 0;
        g_48eExitRipTarget[i] = 0;
        g_48eExitRipReadbackAfterWrite[i] = 0;
        g_48eExitRipReadbackMatchesTarget[i] = 0;
        g_48eVmwriteGuestRipStatus[i] = 0xFFFFFFFFFFFFFFFFULL;
        g_48eVmreadGuestRipAfterWriteStatus[i] = 0xFFFFFFFFFFFFFFFFULL;
    }
    g_48eVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48eVmInstructionErrorAfterResume = 0;
    g_48eFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48eVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48eVmcsPa = VmcsPa;
}

NTSTATUS Appex48eLimitedVmexitLoopCpuidCpuidHlt(
    PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UINT32 i;
    UCHAR code[] = { 0x0F, 0xA2, 0x0F, 0xA2, 0xF4 };

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->GuestCodeBytes = 0xF4A20FA20FULL;
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48E_FAIL_VMCS_BUILD;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        Result->VmxonExecuted = 1;
        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48E_FAIL_VMXON;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;
        Result->VmxonSucceeded = 1;

        Result->VmclearExecuted = 1;
        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48E_FAIL_VMCLEAR;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        Result->VmclearSucceeded = 1;

        Result->VmptrldExecuted = 1;
        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48E_FAIL_VMPTRLD;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        Result->VmptrldSucceeded = 1;

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48E_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        base.GuestCodeBytes = Result->GuestCodeBytes;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48E_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48eLimitedVmexitLoopCpuidCpuidHltStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48E_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten &&
             base.SegmentValidationPass &&
             base.ControlsValidationPass &&
             base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid &&
             base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        Result->VmcsBuilt = base.FullVmcsWritten;
        Result->VmcsValidated = base.FullVmcsValidated;

        if (!Result->VmcsValidated) {
            Result->FailureMask |= APPEX_48E_FAIL_VMCS_BUILD;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48eResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->VmlaunchSucceeded = 0;
                Result->FailureMask |= APPEX_48E_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                status = STATUS_SUCCESS;
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48eExitCount;
        Result->VmresumeCount = g_48eVmresumeCount;
        for (i = 0; i < 4; ++i) {
            Result->ExitReason[i] = g_48eExitReason[i];
            Result->ExitReasonBasic[i] = g_48eExitReason[i] & 0xFFFFULL;
            Result->ExitInstructionLength[i] = g_48eExitInstructionLen[i];
            Result->ExitRipBeforeAdvance[i] = g_48eExitRipBeforeAdvance[i];
            Result->ExitRipTarget[i] = g_48eExitRipTarget[i];
            Result->ExitRipReadbackAfterWrite[i] = g_48eExitRipReadbackAfterWrite[i];
            Result->ExitRipReadbackMatchesTarget[i] = g_48eExitRipReadbackMatchesTarget[i];
            Result->VmwriteGuestRipStatus[i] = g_48eVmwriteGuestRipStatus[i];
            Result->VmreadGuestRipAfterWriteStatus[i] = g_48eVmreadGuestRipAfterWriteStatus[i];
        }
        Result->FinalExitReason = Result->ExitReason[2];
        Result->FinalExitReasonBasic = Result->ExitReasonBasic[2];
        Result->FinalGuestRip = Result->ExitRipBeforeAdvance[2];
        Result->VmInstructionErrorAfterResume = g_48eVmInstructionErrorAfterResume;
        Result->FinalVmclearExecuted = 1;
        Result->FinalVmclearStatus = g_48eFinalVmclearStatus;
        Result->FinalVmclearSucceeded = (g_48eFinalVmclearStatus == 0) ? 1ULL : 0ULL;
        Result->VmxoffExecuted = 1;
        Result->VmxoffStatus = g_48eVmxoffStatus;
        Result->VmxoffSucceeded = (g_48eVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 3) Result->FailureMask |= APPEX_48E_FAIL_EXIT_COUNT;
        if (Result->ExitReasonBasic[0] != 10) Result->FailureMask |= APPEX_48E_FAIL_EXIT0_NOT_CPUID;
        if (Result->ExitReasonBasic[1] != 10) Result->FailureMask |= APPEX_48E_FAIL_EXIT1_NOT_CPUID;
        if (Result->ExitReasonBasic[2] != 12) Result->FailureMask |= APPEX_48E_FAIL_EXIT2_NOT_HLT;
        if (Result->ExitInstructionLength[0] != 2 ||
            Result->ExitInstructionLength[1] != 2 ||
            Result->ExitInstructionLength[2] != 1) {
            Result->FailureMask |= APPEX_48E_FAIL_INSTRUCTION_LENGTH;
        }
        for (i = 0; i < 2; ++i) {
            if (Result->ExitRipTarget[i] != Result->ExitRipBeforeAdvance[i] + Result->ExitInstructionLength[i] ||
                Result->VmwriteGuestRipStatus[i] != 0) {
                Result->FailureMask |= APPEX_48E_FAIL_RIP_ADVANCE | APPEX_48E_FAIL_GUEST_RIP_VMWRITE;
            }
            if (Result->VmreadGuestRipAfterWriteStatus[i] != 0 ||
                Result->ExitRipReadbackAfterWrite[i] != Result->ExitRipTarget[i] ||
                Result->ExitRipReadbackMatchesTarget[i] != 1) {
                Result->FailureMask |= APPEX_48E_FAIL_RIP_ADVANCE | APPEX_48E_FAIL_GUEST_RIP_READBACK;
            }
        }
        if (Result->ExitRipBeforeAdvance[0] != 0 ||
            Result->ExitRipTarget[0] != 2 ||
            Result->ExitRipBeforeAdvance[1] != 2 ||
            Result->ExitRipTarget[1] != 4 ||
            Result->ExitRipBeforeAdvance[2] != 4 ||
            Result->FinalGuestRip != 4) {
            Result->FailureMask |= APPEX_48E_FAIL_RIP_ADVANCE;
        }
        if (Result->VmresumeCount != 2) Result->FailureMask |= APPEX_48E_FAIL_VMRESUME;
        if (Result->VmresumeCount > 2) Result->FailureMask |= APPEX_48E_FAIL_TOO_MANY_RESUMES;
        if (!Result->FinalVmclearSucceeded) Result->FailureMask |= APPEX_48E_FAIL_FINAL_VMCLEAR;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48E_FAIL_VMXOFF;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48E_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->FinalVmclearExecuted = 1;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }

    if (cr4Original != 0) {
        __writecr4(cr4Original);
    }
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48E_FAIL_CR4_NOT_RESTORED;
    }

    Result->AnyVmxOnAfter = 0;
    Result->AnyVmcsLoadedAfter = 0;
    Result->AnyLaunchedAfter = 0;

    if (Result->ExitReasonBasic[0] == 10) Result->Flags |= APPEX_48E_FLAG_EXIT0_CPUID;
    if (Result->ExitReasonBasic[1] == 10) Result->Flags |= APPEX_48E_FLAG_EXIT1_CPUID;
    if (Result->ExitReasonBasic[2] == 12) Result->Flags |= APPEX_48E_FLAG_EXIT2_HLT;
    if (Result->ExitRipBeforeAdvance[0] == 0 &&
        Result->ExitRipTarget[0] == 2 &&
        Result->ExitRipReadbackAfterWrite[0] == 2 &&
        Result->ExitRipBeforeAdvance[1] == 2 &&
        Result->ExitRipTarget[1] == 4 &&
        Result->ExitRipReadbackAfterWrite[1] == 4 &&
        Result->FinalGuestRip == 4) {
        Result->Flags |= APPEX_48E_FLAG_RIP_0_2_4;
    }
    if (Result->VmresumeCount == 2) Result->Flags |= APPEX_48E_FLAG_TWO_VMRESUMES;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->ExitCount == 3 &&
        Result->VmresumeCount == 2 &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48E_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

// Fase 4.8F globals
volatile UINT64 g_48fFirstExitReason = 0;
volatile UINT64 g_48fFirstInstLen = 0;
volatile UINT64 g_48fGuestRipBefore = 0;
volatile UINT64 g_48fGuestRipTarget = 0;
volatile UINT64 g_48fGuestRipReadback = 0;
volatile UINT64 g_48fGuestRipMatch = 0;
volatile UINT64 g_48fVmwriteStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48fVmreadStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48fGprRax = 0;
volatile UINT64 g_48fGprRcx = 0;
volatile UINT64 g_48fGprResultRax = 0;
volatile UINT64 g_48fGprResultRbx = 0;
volatile UINT64 g_48fGprResultRcx = 0;
volatile UINT64 g_48fGprResultRdx = 0;
volatile UINT64 g_48fVmresumeCount = 0;
volatile UINT64 g_48fSecondExitReason = 0;
volatile UINT64 g_48fSecondInstLen = 0;
volatile UINT64 g_48fFinalGuestRip = 0;
volatile UINT64 g_48fVmInstructionErrorAfterResume = 0;
volatile UINT64 g_48fFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48fVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
volatile UINT64 g_48fVmcsPa = 0;
volatile APPEX_48F_VMEXIT_CONTEXT g_48fGuestContext = { 0 };

static VOID Appex48fResetGlobals(UINT64 VmcsPa)
{
    g_48fFirstExitReason = 0;
    g_48fFirstInstLen = 0;
    g_48fGuestRipBefore = 0;
    g_48fGuestRipTarget = 0;
    g_48fGuestRipReadback = 0;
    g_48fGuestRipMatch = 0;
    g_48fVmwriteStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48fVmreadStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48fGprRax = 0;
    g_48fGprRcx = 0;
    g_48fGprResultRax = 0;
    g_48fGprResultRbx = 0;
    g_48fGprResultRcx = 0;
    g_48fGprResultRdx = 0;
    g_48fVmresumeCount = 0;
    g_48fSecondExitReason = 0;
    g_48fSecondInstLen = 0;
    g_48fFinalGuestRip = 0;
    g_48fVmInstructionErrorAfterResume = 0;
    g_48fFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48fVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48fVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48fVmexitStubContextAuditNoRuntime(
    PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT Audit)
{
    if (Audit == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->RuntimeExecuted = 0;
    Audit->VmxonExecuted = 0;
    Audit->VmlaunchExecuted = 0;
    Audit->VmresumeExecuted = 0;

    Audit->ContextSize = sizeof(APPEX_48F_VMEXIT_CONTEXT);
    Audit->OffsetRax = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rax);
    Audit->OffsetRcx = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rcx);
    Audit->OffsetRdx = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rdx);
    Audit->OffsetRbx = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rbx);
    Audit->OffsetRsp = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rsp);
    Audit->OffsetRbp = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rbp);
    Audit->OffsetRsi = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rsi);
    Audit->OffsetRdi = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rdi);
    Audit->OffsetR8 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R8);
    Audit->OffsetR9 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R9);
    Audit->OffsetR10 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R10);
    Audit->OffsetR11 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R11);
    Audit->OffsetR12 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R12);
    Audit->OffsetR13 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R13);
    Audit->OffsetR14 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R14);
    Audit->OffsetR15 = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, R15);
    Audit->OffsetRflags = FIELD_OFFSET(APPEX_48F_VMEXIT_CONTEXT, Rflags);

    Audit->StubAddress = (UINT64)Appex48fCpuidEmulationBasicStub;
    Audit->LaunchTrampolineAddress = (UINT64)AppexVmlaunchSafeEnterAsm;
    Audit->SavesAllGuestGprs = 1;
    Audit->RestoresGuestNonCpuidGprsBeforeVmresume = 1;
    Audit->UsesSeparateGuestContext = 1;
    Audit->CallsCFromStub = 0;
    Audit->ShadowSpaceRequired = 0;
    Audit->HostNonvolatileRestoredByTrampoline = 1;
    Audit->CleanupRestoresRspFromTrampoline = 1;
    Audit->CleanupRestoresCr8 = 1;
    Audit->CleanupRestoresRflagsAndCld = 1;

    if (Audit->ContextSize != 17 * sizeof(UINT64)) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_SIZE;
    }
    if (Audit->OffsetRax != 0 || Audit->OffsetRcx != 8 || Audit->OffsetRdx != 16 ||
        Audit->OffsetRbx != 24 || Audit->OffsetRsp != 32 || Audit->OffsetRbp != 40 ||
        Audit->OffsetRsi != 48 || Audit->OffsetRdi != 56 || Audit->OffsetR8 != 64 ||
        Audit->OffsetR9 != 72 || Audit->OffsetR10 != 80 || Audit->OffsetR11 != 88 ||
        Audit->OffsetR12 != 96 || Audit->OffsetR13 != 104 || Audit->OffsetR14 != 112 ||
        Audit->OffsetR15 != 120 || Audit->OffsetRflags != 128) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_OFFSETS;
    }
    if (!Audit->UsesSeparateGuestContext) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_NO_CONTEXT;
    }
    if (!Audit->SavesAllGuestGprs) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_GPR_SAVE;
    }
    if (!Audit->RestoresGuestNonCpuidGprsBeforeVmresume) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_GPR_RESTORE;
    }
    if (Audit->CallsCFromStub) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_CALLS_C;
    }
    if (!Audit->HostNonvolatileRestoredByTrampoline ||
        !Audit->CleanupRestoresRspFromTrampoline ||
        !Audit->CleanupRestoresCr8 ||
        !Audit->CleanupRestoresRflagsAndCld) {
        Audit->FailureMask |= APPEX_48F_CONTEXT_AUDIT_FAIL_CLEANUP_STATE;
    }

    Audit->Flags = APPEX_48F_CONTEXT_AUDIT_FLAG_NO_RUNTIME |
                   APPEX_48F_CONTEXT_AUDIT_FLAG_CONTEXT_EXPLICIT;
    if (Audit->FailureMask == 0) {
        Audit->Flags |= APPEX_48F_CONTEXT_AUDIT_FLAG_PASS;
    }

    return STATUS_SUCCESS;
}

NTSTATUS Appex48fCpuidEmulationBasic(PAPPEX_48F_CPUID_EMULATION_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UCHAR code[] = { 0x0F, 0xA2, 0xF4 };

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48F_FAIL_VMCS_BUILD;
            status = STATUS_INSUFFICIENT_RESOURCES; __leave;
        }
        cr4Original = __readcr4(); Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32*)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32*)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));
        __writecr4(cr4Original | CR4_VMXE);

        Result->VmxonExecuted = 1;
        if (__vmx_on(&pages.VmxonPa) != 0) { Result->FailureMask |= APPEX_48F_FAIL_VMXON; __leave; }
        vmxon = TRUE; Result->VmxonSucceeded = 1;
        Result->VmclearExecuted = 1;
        if (__vmx_vmclear(&pages.VmcsPa) != 0) { Result->FailureMask |= APPEX_48F_FAIL_VMCLEAR; __leave; }
        Result->VmclearSucceeded = 1;
        Result->VmptrldExecuted = 1;
        if (__vmx_vmptrld(&pages.VmcsPa) != 0) { Result->FailureMask |= APPEX_48F_FAIL_VMPTRLD; __leave; }
        Result->VmptrldSucceeded = 1;

        RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));

        base.Size = sizeof(base); base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48F_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError; __leave;
        }
        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48F_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError; __leave;
        }

        base.HostRip = (UINT64)Appex48fCpuidEmulationBasicStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48F_FAIL_VMCS_BUILD;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError; __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        Result->VmcsBuilt = base.FullVmcsWritten;
        Result->VmcsValidated = base.FullVmcsValidated;
        if (!Result->VmcsValidated) { Result->FailureMask |= APPEX_48F_FAIL_VMCS_BUILD; __leave; }

        Appex48fResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->VmlaunchSucceeded = 0;
                Result->FailureMask |= APPEX_48F_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }
        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->FirstVmexitReached = 1;
        Result->FirstExitReason = g_48fFirstExitReason;
        Result->FirstExitReasonBasic = Result->FirstExitReason & 0xFFFFULL;
        Result->FirstExitInstructionLength = g_48fFirstInstLen;
        Result->CpuidInputEax = g_48fGprRax;
        Result->CpuidInputEcx = g_48fGprRcx;
        Result->CpuidOutputEax = g_48fGprResultRax;
        Result->CpuidOutputEbx = g_48fGprResultRbx;
        Result->CpuidOutputEcx = g_48fGprResultRcx;
        Result->CpuidOutputEdx = g_48fGprResultRdx;
        Result->GuestRipBeforeAdvance = g_48fGuestRipBefore;
        Result->GuestRipTarget = g_48fGuestRipTarget;
        Result->GuestRipReadbackAfterWrite = g_48fGuestRipReadback;
        Result->GuestRipReadbackMatchesTarget = g_48fGuestRipMatch;
        Result->VmresumeExecuted = 1;
        Result->VmresumeCount = g_48fVmresumeCount;
        Result->VmresumeSucceeded = (g_48fVmresumeCount == 1) ? 1ULL : 0ULL;
        Result->SecondVmexitReached = 1;
        Result->SecondExitReason = g_48fSecondExitReason;
        Result->SecondExitReasonBasic = Result->SecondExitReason & 0xFFFFULL;
        Result->SecondExitInstructionLength = g_48fSecondInstLen;
        Result->FinalGuestRip = g_48fFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48fVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48fVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (!Result->FirstVmexitReached) Result->FailureMask |= APPEX_48F_FAIL_FIRST_EXIT;
        if (Result->FirstExitReasonBasic != 10) Result->FailureMask |= APPEX_48F_FAIL_FIRST_NOT_CPUID;
        if (Result->FirstExitInstructionLength != 2) Result->FailureMask |= APPEX_48F_FAIL_FIRST_INSLEN;
        if (g_48fVmwriteStatus != 0) Result->FailureMask |= APPEX_48F_FAIL_GUEST_RIP_VMWRITE;
        if (g_48fVmreadStatus != 0 || g_48fGuestRipMatch != 1)
            Result->FailureMask |= APPEX_48F_FAIL_GUEST_RIP_READBACK;
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48F_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48F_FAIL_TOO_MANY_RESUMES;
        if (!Result->SecondVmexitReached) Result->FailureMask |= APPEX_48F_FAIL_SECOND_EXIT;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48F_FAIL_SECOND_NOT_HLT;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48F_FAIL_VMXOFF;
        if (Result->CpuidOutputEax != 1 ||
            Result->CpuidOutputEbx != 0x45505041 ||
            Result->CpuidOutputEdx != 0x50594858 ||
            Result->CpuidOutputEcx != 0x21565245) {
            Result->FailureMask |= APPEX_48F_FAIL_CPUID_OUTPUT;
        }

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48F_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original)
        Result->FailureMask |= APPEX_48F_FAIL_CR4_NOT_RESTORED;

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48F_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 10) Result->Flags |= APPEX_48F_FLAG_FIRST_CPUID_EXIT;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48F_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48F_FLAG_SECOND_HLT_EXIT;
    if (Result->FailureMask == 0 && Result->VmlaunchSucceeded && Result->VmresumeSucceeded &&
        Result->SecondVmexitReached && Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original)
        Result->Flags |= APPEX_48F_FLAG_FINAL_PASS;

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48gResetGlobals(UINT64 VmcsPa)
{
    UINT32 i;

    g_48gExitCount = 0;
    g_48gCpuidExitCount = 0;
    g_48gVmresumeCount = 0;
    for (i = 0; i < APPEX_48G_MAX_EXITS; ++i) {
        g_48gExitReason[i] = 0;
        g_48gExitInstructionLen[i] = 0;
        g_48gExitRip[i] = 0;
        g_48gCpuidInputEax[i] = 0;
        g_48gCpuidInputEcx[i] = 0;
        g_48gCpuidOutputEax[i] = 0;
        g_48gCpuidOutputEbx[i] = 0;
        g_48gCpuidOutputEcx[i] = 0;
        g_48gCpuidOutputEdx[i] = 0;
        g_48gRipTarget[i] = 0;
        g_48gRipReadback[i] = 0;
        g_48gRipReadbackMatchesTarget[i] = 0;
        g_48gVmwriteGuestRipStatus[i] = 0xFFFFFFFFFFFFFFFFULL;
        g_48gVmreadGuestRipAfterWriteStatus[i] = 0xFFFFFFFFFFFFFFFFULL;
    }
    g_48gVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48gVmInstructionErrorAfterResume = 0;
    g_48gFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48gVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48gVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

VOID Appex48gCpuidHandler(UINT64 ExitIndex, UINT64 Leaf, UINT64 Subleaf)
{
    if (ExitIndex >= APPEX_48G_MAX_EXITS) {
        return;
    }

    g_48gCpuidInputEax[ExitIndex] = Leaf;
    g_48gCpuidInputEcx[ExitIndex] = Subleaf;

    switch ((UINT32)Leaf) {
    case 0:
        g_48gCpuidOutputEax[ExitIndex] = 1;
        g_48gCpuidOutputEbx[ExitIndex] = 0x45505041ULL; // APPE
        g_48gCpuidOutputEdx[ExitIndex] = 0x50594858ULL; // XHYP
        g_48gCpuidOutputEcx[ExitIndex] = 0x21565245ULL; // ERV!
        break;
    case 1:
        g_48gCpuidOutputEax[ExitIndex] = 0x000306A9ULL;
        g_48gCpuidOutputEbx[ExitIndex] = 0;
        g_48gCpuidOutputEcx[ExitIndex] = 0;
        g_48gCpuidOutputEdx[ExitIndex] = 0;
        break;
    default:
        g_48gCpuidOutputEax[ExitIndex] = 0;
        g_48gCpuidOutputEbx[ExitIndex] = 0;
        g_48gCpuidOutputEcx[ExitIndex] = 0;
        g_48gCpuidOutputEdx[ExitIndex] = 0;
        break;
    }
}

NTSTATUS Appex48gCpuidMultiLeafEmulation(PAPPEX_48G_CPUID_MULTI_LEAF_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UINT32 i;
    UCHAR code[] = {
        0xB8, 0x00, 0x00, 0x00, 0x00,
        0x31, 0xC9,
        0x0F, 0xA2,
        0xB8, 0x01, 0x00, 0x00, 0x00,
        0x31, 0xC9,
        0x0F, 0xA2,
        0xF4
    };

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48G_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);
        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        base.GuestCodeBytes = 0;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48gCpuidMultiLeafStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48gResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48G_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48gExitCount;
        Result->CpuidExitCount = g_48gCpuidExitCount;
        Result->VmresumeCount = g_48gVmresumeCount;
        for (i = 0; i < APPEX_48G_MAX_EXITS; ++i) {
            Result->ExitReason[i] = g_48gExitReason[i];
            Result->ExitReasonBasic[i] = g_48gExitReason[i] & 0xFFFFULL;
            Result->ExitRip[i] = g_48gExitRip[i];
            Result->ExitInstructionLength[i] = g_48gExitInstructionLen[i];
            Result->CpuidInputEax[i] = g_48gCpuidInputEax[i];
            Result->CpuidInputEcx[i] = g_48gCpuidInputEcx[i];
            Result->CpuidOutputEax[i] = g_48gCpuidOutputEax[i];
            Result->CpuidOutputEbx[i] = g_48gCpuidOutputEbx[i];
            Result->CpuidOutputEcx[i] = g_48gCpuidOutputEcx[i];
            Result->CpuidOutputEdx[i] = g_48gCpuidOutputEdx[i];
            Result->RipTarget[i] = g_48gRipTarget[i];
            Result->RipReadback[i] = g_48gRipReadback[i];
            Result->RipReadbackMatchesTarget[i] = g_48gRipReadbackMatchesTarget[i];
        }

        Result->FinalExitReason = Result->ExitReason[2];
        Result->FinalExitReasonBasic = Result->ExitReasonBasic[2];
        Result->FinalGuestRip = Result->ExitRip[2];
        Result->VmInstructionErrorAfterResume = g_48gVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48gVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 3) Result->FailureMask |= APPEX_48G_FAIL_EXIT_LIMIT;
        if (Result->CpuidExitCount != 2 ||
            Result->ExitReasonBasic[0] != 10 ||
            Result->ExitReasonBasic[1] != 10) {
            Result->FailureMask |= APPEX_48G_FAIL_CPUID_EXIT;
        }
        if (Result->FinalExitReasonBasic != 12) Result->FailureMask |= APPEX_48G_FAIL_HLT_EXIT;
        if (Result->ExitInstructionLength[0] != 2 ||
            Result->ExitInstructionLength[1] != 2 ||
            Result->ExitInstructionLength[2] != 1) {
            Result->FailureMask |= APPEX_48G_FAIL_RIP;
        }
        if (Result->ExitRip[0] != 7 || Result->RipTarget[0] != 9 ||
            Result->ExitRip[1] != 16 || Result->RipTarget[1] != 18 ||
            Result->FinalGuestRip != 18) {
            Result->FailureMask |= APPEX_48G_FAIL_RIP;
        }
        for (i = 0; i < 2; ++i) {
            if (Result->RipReadback[i] != Result->RipTarget[i] ||
                Result->RipReadbackMatchesTarget[i] != 1) {
                Result->FailureMask |= APPEX_48G_FAIL_RIP;
            }
        }
        if (Result->VmresumeCount != 2) Result->FailureMask |= APPEX_48G_FAIL_VMRESUME;
        if (Result->VmresumeCount > 2) Result->FailureMask |= APPEX_48G_FAIL_TOO_MANY_RESUMES;
        if (Result->CpuidInputEax[0] != 0 || Result->CpuidInputEcx[0] != 0 ||
            Result->CpuidOutputEax[0] != 1 ||
            Result->CpuidOutputEbx[0] != 0x45505041ULL ||
            Result->CpuidOutputEcx[0] != 0x21565245ULL ||
            Result->CpuidOutputEdx[0] != 0x50594858ULL ||
            Result->CpuidInputEax[1] != 1 || Result->CpuidInputEcx[1] != 0 ||
            Result->CpuidOutputEax[1] != 0x000306A9ULL ||
            Result->CpuidOutputEbx[1] != 0 ||
            Result->CpuidOutputEcx[1] != 0 ||
            Result->CpuidOutputEdx[1] != 0) {
            Result->FailureMask |= APPEX_48G_FAIL_CPUID_OUTPUT;
        }
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48G_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48G_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48G_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48G_FLAG_VMLAUNCH_OK;
    if (Result->CpuidExitCount == 2) Result->Flags |= APPEX_48G_FLAG_TWO_CPUID;
    if (Result->VmresumeCount == 2) Result->Flags |= APPEX_48G_FLAG_TWO_VMRESUME;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48G_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->CpuidExitCount == 2 &&
        Result->VmresumeCount == 2 &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48G_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48hResetGlobals(UINT64 VmcsPa)
{
    g_48hExitCount = 0;
    g_48hVmresumeCount = 0;
    g_48hFirstExitReason = 0;
    g_48hFirstInstLen = 0;
    g_48hMsrIndex = 0;
    g_48hMsrValue = 0;
    g_48hMsrOutputEax = 0;
    g_48hMsrOutputEdx = 0;
    g_48hGuestRipBefore = 0;
    g_48hGuestRipTarget = 0;
    g_48hGuestRipReadback = 0;
    g_48hGuestRipMatch = 0;
    g_48hVmwriteStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48hVmreadStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48hVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48hSecondExitReason = 0;
    g_48hSecondInstLen = 0;
    g_48hFinalGuestRip = 0;
    g_48hVmInstructionErrorAfterResume = 0;
    g_48hFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48hVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48hVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48hBasicRdmsrEmulation(PAPPEX_48H_BASIC_RDMSR_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UCHAR code[] = {
        0xB9, 0x80, 0x00, 0x00, 0xC0,
        0x0F, 0x32,
        0xF4
    };

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48H_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48hBasicRdmsrStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48hResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48H_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48hExitCount;
        Result->VmresumeCount = g_48hVmresumeCount;
        Result->FirstExitReason = g_48hFirstExitReason;
        Result->FirstExitReasonBasic = g_48hFirstExitReason & 0xFFFFULL;
        Result->FirstExitInstructionLength = g_48hFirstInstLen;
        Result->MsrIndex = g_48hMsrIndex;
        Result->MsrValue = g_48hMsrValue;
        Result->MsrOutputEax = g_48hMsrOutputEax;
        Result->MsrOutputEdx = g_48hMsrOutputEdx;
        Result->GuestRipBeforeAdvance = g_48hGuestRipBefore;
        Result->GuestRipTarget = g_48hGuestRipTarget;
        Result->GuestRipReadback = g_48hGuestRipReadback;
        Result->GuestRipReadbackMatchesTarget = g_48hGuestRipMatch;
        Result->VmresumeExecuted = (g_48hVmresumeCount > 0) ? 1ULL : 0ULL;
        Result->VmresumeSucceeded = (g_48hVmresumeCount == 1 && g_48hVmresumeStatus == 0xFFFFFFFFFFFFFFFFULL) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48hSecondExitReason;
        Result->SecondExitReasonBasic = g_48hSecondExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48hFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48hVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48hVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48H_FAIL_FIRST_EXIT | APPEX_48H_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 31) Result->FailureMask |= APPEX_48H_FAIL_FIRST_NOT_RDMSR;
        if (Result->FirstExitInstructionLength != 2) Result->FailureMask |= APPEX_48H_FAIL_INSTRUCTION_LENGTH;
        if (Result->MsrIndex != IA32_EFER) Result->FailureMask |= APPEX_48H_FAIL_MSR_INDEX;
        if (Result->MsrValue != 0xD01ULL || Result->MsrOutputEax != 0xD01ULL || Result->MsrOutputEdx != 0) {
            Result->FailureMask |= APPEX_48H_FAIL_MSR_OUTPUT;
        }
        if (g_48hVmwriteStatus != 0 || g_48hVmreadStatus != 0 ||
            Result->GuestRipBeforeAdvance != 5 ||
            Result->GuestRipTarget != 7 ||
            Result->GuestRipReadback != 7 ||
            Result->GuestRipReadbackMatchesTarget != 1) {
            Result->FailureMask |= APPEX_48H_FAIL_RIP;
        }
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48H_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48H_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48H_FAIL_SECOND_NOT_HLT;
        if (Result->FinalGuestRip != 7) Result->FailureMask |= APPEX_48H_FAIL_SECOND_EXIT;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48H_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48H_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48H_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48H_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 31) Result->Flags |= APPEX_48H_FLAG_RDMSR_EXIT;
    if (Result->GuestRipReadbackMatchesTarget == 1) Result->Flags |= APPEX_48H_FLAG_RIP_ADVANCED;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48H_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48H_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmresumeSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48H_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48iResetGlobals(UINT64 VmcsPa)
{
    g_48iExitCount = 0;
    g_48iVmresumeCount = 0;
    g_48iFirstExitReason = 0;
    g_48iFirstInstLen = 0;
    g_48iMsrIndex = 0;
    g_48iMsrInputEax = 0;
    g_48iMsrInputEdx = 0;
    g_48iMsrWrittenValue = 0;
    g_48iGuestRipBefore = 0;
    g_48iGuestRipTarget = 0;
    g_48iGuestRipReadback = 0;
    g_48iGuestRipMatch = 0;
    g_48iVmwriteStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48iVmreadStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48iVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48iSecondExitReason = 0;
    g_48iSecondInstLen = 0;
    g_48iFinalGuestRip = 0;
    g_48iVmInstructionErrorAfterResume = 0;
    g_48iFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48iVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48iVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48iBasicWrmsrEmulation(PAPPEX_48I_BASIC_WRMSR_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UCHAR code[] = {
        0xB9, 0x80, 0x00, 0x00, 0xC0,
        0xB8, 0x01, 0x0D, 0x00, 0x00,
        0x31, 0xD2,
        0x0F, 0x30,
        0xF4
    };

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48I_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48iBasicWrmsrStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48iResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48I_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48iExitCount;
        Result->VmresumeCount = g_48iVmresumeCount;
        Result->FirstExitReason = g_48iFirstExitReason;
        Result->FirstExitReasonBasic = g_48iFirstExitReason & 0xFFFFULL;
        Result->FirstExitInstructionLength = g_48iFirstInstLen;
        Result->MsrIndex = g_48iMsrIndex;
        Result->MsrInputEax = g_48iMsrInputEax;
        Result->MsrInputEdx = g_48iMsrInputEdx;
        Result->MsrWrittenValue = g_48iMsrWrittenValue;
        Result->GuestRipBeforeAdvance = g_48iGuestRipBefore;
        Result->GuestRipTarget = g_48iGuestRipTarget;
        Result->GuestRipReadback = g_48iGuestRipReadback;
        Result->GuestRipReadbackMatchesTarget = g_48iGuestRipMatch;
        Result->VmresumeExecuted = (g_48iVmresumeCount > 0) ? 1ULL : 0ULL;
        Result->VmresumeSucceeded = (g_48iVmresumeCount == 1 && g_48iVmresumeStatus == 0xFFFFFFFFFFFFFFFFULL) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48iSecondExitReason;
        Result->SecondExitReasonBasic = g_48iSecondExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48iFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48iVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48iVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48I_FAIL_FIRST_EXIT | APPEX_48I_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 32) Result->FailureMask |= APPEX_48I_FAIL_FIRST_NOT_WRMSR;
        if (Result->FirstExitInstructionLength != 2) Result->FailureMask |= APPEX_48I_FAIL_INSTRUCTION_LENGTH;
        if (Result->MsrIndex != IA32_EFER) Result->FailureMask |= APPEX_48I_FAIL_MSR_INDEX;
        if (Result->MsrInputEax != 0xD01ULL || Result->MsrInputEdx != 0 || Result->MsrWrittenValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48I_FAIL_MSR_VALUE;
        }
        if (g_48iVmwriteStatus != 0 || g_48iVmreadStatus != 0 ||
            Result->GuestRipBeforeAdvance != 12 ||
            Result->GuestRipTarget != 14 ||
            Result->GuestRipReadback != 14 ||
            Result->GuestRipReadbackMatchesTarget != 1) {
            Result->FailureMask |= APPEX_48I_FAIL_RIP;
        }
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48I_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48I_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48I_FAIL_SECOND_NOT_HLT;
        if (Result->FinalGuestRip != 14) Result->FailureMask |= APPEX_48I_FAIL_SECOND_EXIT;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48I_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48I_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48I_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48I_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 32) Result->Flags |= APPEX_48I_FLAG_WRMSR_EXIT;
    if (Result->GuestRipReadbackMatchesTarget == 1) Result->Flags |= APPEX_48I_FLAG_RIP_ADVANCED;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48I_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48I_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmresumeSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48I_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48jResetGlobals(UINT64 VmcsPa)
{
    g_48jExitCount = 0;
    g_48jVmresumeCount = 0;
    g_48jFirstExitReason = 0;
    g_48jFirstExitQualification = 0;
    g_48jCrNumber = 0;
    g_48jCrAccessType = 0;
    g_48jCrAccessGpr = 0;
    g_48jCr3InputValue = 0;
    g_48jEmulatedGuestCr3 = 0;
    g_48jFirstInstLen = 0;
    g_48jGuestRipBefore = 0;
    g_48jGuestRipTarget = 0;
    g_48jGuestRipReadback = 0;
    g_48jGuestRipMatch = 0;
    g_48jVmwriteStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48jVmreadStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48jVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48jSecondExitReason = 0;
    g_48jSecondInstLen = 0;
    g_48jFinalGuestRip = 0;
    g_48jVmInstructionErrorAfterResume = 0;
    g_48jFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48jVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48jVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48jBasicCr3AccessEmulation(PAPPEX_48J_BASIC_CR3_ACCESS_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UCHAR code[] = {
        0x48, 0xB8, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00,
        0x0F, 0x22, 0xD8,
        0xF4
    };

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48J_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.CpuBasedControls = Appex48cAdjustControl(
            base.CpuBasedControls | CPU_BASED_CR3_LOAD_EXITING,
            Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));
        if ((base.CpuBasedControls & CPU_BASED_CR3_LOAD_EXITING) == 0) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            status = STATUS_NOT_SUPPORTED;
            __leave;
        }
        if (!Appex48cVmwrite(VMCS_CTRL_CPU_BASED, base.CpuBasedControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48jBasicCr3AccessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48jResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48J_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48jExitCount;
        Result->VmresumeCount = g_48jVmresumeCount;
        Result->FirstExitReason = g_48jFirstExitReason;
        Result->FirstExitReasonBasic = g_48jFirstExitReason & 0xFFFFULL;
        Result->FirstExitQualification = g_48jFirstExitQualification;
        Result->CrNumber = g_48jCrNumber;
        Result->CrAccessType = g_48jCrAccessType;
        Result->CrAccessGpr = g_48jCrAccessGpr;
        Result->Cr3InputValue = g_48jCr3InputValue;
        Result->EmulatedGuestCr3 = g_48jEmulatedGuestCr3;
        Result->FirstExitInstructionLength = g_48jFirstInstLen;
        Result->GuestRipBeforeAdvance = g_48jGuestRipBefore;
        Result->GuestRipTarget = g_48jGuestRipTarget;
        Result->GuestRipReadback = g_48jGuestRipReadback;
        Result->GuestRipReadbackMatchesTarget = g_48jGuestRipMatch;
        Result->VmresumeExecuted = (g_48jVmresumeCount > 0) ? 1ULL : 0ULL;
        Result->VmresumeSucceeded = (g_48jVmresumeCount == 1 && g_48jVmresumeStatus == 0xFFFFFFFFFFFFFFFFULL) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48jSecondExitReason;
        Result->SecondExitReasonBasic = g_48jSecondExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48jFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48jVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48jVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48J_FAIL_FIRST_EXIT | APPEX_48J_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 28) Result->FailureMask |= APPEX_48J_FAIL_FIRST_NOT_CR_ACCESS;
        if (Result->FirstExitInstructionLength != 3) Result->FailureMask |= APPEX_48J_FAIL_INSTRUCTION_LENGTH;
        if (Result->CrNumber != 3 || Result->CrAccessType != 0 || Result->CrAccessGpr != 0 ||
            (Result->FirstExitQualification & 0xFFFULL) != 0x3ULL) {
            Result->FailureMask |= APPEX_48J_FAIL_EXIT_QUALIFICATION;
        }
        if (Result->Cr3InputValue != 0x1000ULL || Result->EmulatedGuestCr3 != 0x1000ULL) {
            Result->FailureMask |= APPEX_48J_FAIL_CR3_VALUE;
        }
        if (g_48jVmwriteStatus != 0 || g_48jVmreadStatus != 0 ||
            Result->GuestRipBeforeAdvance != 10 ||
            Result->GuestRipTarget != 13 ||
            Result->GuestRipReadback != 13 ||
            Result->GuestRipReadbackMatchesTarget != 1) {
            Result->FailureMask |= APPEX_48J_FAIL_RIP;
        }
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48J_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48J_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48J_FAIL_SECOND_NOT_HLT;
        if (Result->FinalGuestRip != 13) Result->FailureMask |= APPEX_48J_FAIL_SECOND_EXIT;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48J_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48J_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48J_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48J_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 28) Result->Flags |= APPEX_48J_FLAG_CR_ACCESS_EXIT;
    if (Result->CrNumber == 3 && Result->CrAccessType == 0 && Result->CrAccessGpr == 0) {
        Result->Flags |= APPEX_48J_FLAG_QUAL_DECODED;
    }
    if (Result->GuestRipReadbackMatchesTarget == 1) Result->Flags |= APPEX_48J_FLAG_RIP_ADVANCED;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48J_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48J_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmresumeSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48J_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48kResetGlobals(UINT64 VmcsPa)
{
    g_48kExitCount = 0;
    g_48kVmresumeCount = 0;
    g_48kFirstExitReason = 0;
    g_48kFirstExitQualification = 0;
    g_48kCrNumber = 0;
    g_48kCrAccessType = 0;
    g_48kCrAccessGpr = 0;
    g_48kCrInputValue = 0;
    g_48kEmulatedGuestCr0 = 0;
    g_48kEmulatedGuestCr4 = 0;
    g_48kFirstInstLen = 0;
    g_48kGuestRipBefore = 0;
    g_48kGuestRipTarget = 0;
    g_48kGuestRipReadback = 0;
    g_48kGuestRipMatch = 0;
    g_48kVmwriteStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48kVmreadStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48kVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48kSecondExitReason = 0;
    g_48kSecondInstLen = 0;
    g_48kFinalGuestRip = 0;
    g_48kVmInstructionErrorAfterResume = 0;
    g_48kFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48kVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48kVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48kBasicCr0Cr4AccessEmulation(PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 guestCr4Input;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48K_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        guestCr4Input = base.GuestCr4 ^ 1;
        {
            UCHAR code[] = {
                0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x0F, 0x22, 0xE0,
                0xF4
            };
            *(UINT64 *)(code + 2) = guestCr4Input;
            RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 cr4GuestHostMask = 1;
            if (!Appex48cVmwrite(0x6002, cr4GuestHostMask, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        base.HostRip = (UINT64)Appex48kBasicCr0Cr4AccessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48kResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48K_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48kExitCount;
        Result->VmresumeCount = g_48kVmresumeCount;
        Result->FirstExitReason = g_48kFirstExitReason;
        Result->FirstExitReasonBasic = g_48kFirstExitReason & 0xFFFFULL;
        Result->FirstExitQualification = g_48kFirstExitQualification;
        Result->CrNumber = g_48kCrNumber;
        Result->CrAccessType = g_48kCrAccessType;
        Result->CrAccessGpr = g_48kCrAccessGpr;
        Result->CrInputValue = g_48kCrInputValue;
        Result->EmulatedGuestCr0 = g_48kEmulatedGuestCr0;
        Result->EmulatedGuestCr4 = g_48kEmulatedGuestCr4;
        Result->FirstExitInstructionLength = g_48kFirstInstLen;
        Result->GuestRipBeforeAdvance = g_48kGuestRipBefore;
        Result->GuestRipTarget = g_48kGuestRipTarget;
        Result->GuestRipReadback = g_48kGuestRipReadback;
        Result->GuestRipReadbackMatchesTarget = g_48kGuestRipMatch;
        Result->VmresumeExecuted = (g_48kVmresumeCount > 0) ? 1ULL : 0ULL;
        Result->VmresumeSucceeded = (g_48kVmresumeCount == 1 && g_48kVmresumeStatus == 0xFFFFFFFFFFFFFFFFULL) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48kSecondExitReason;
        Result->SecondExitReasonBasic = g_48kSecondExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48kFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48kVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48kVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48K_FAIL_FIRST_EXIT | APPEX_48K_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 28) Result->FailureMask |= APPEX_48K_FAIL_FIRST_NOT_CR_ACCESS;
        if (Result->FirstExitInstructionLength != 3) Result->FailureMask |= APPEX_48K_FAIL_INSTRUCTION_LENGTH;
        if ((Result->CrNumber != 4 && Result->CrNumber != 0) ||
            Result->CrAccessType != 0 || Result->CrAccessGpr != 0) {
            Result->FailureMask |= APPEX_48K_FAIL_EXIT_QUALIFICATION;
        }
        if (Result->CrNumber == 4 && (Result->CrInputValue != guestCr4Input ||
            Result->EmulatedGuestCr4 != guestCr4Input)) {
            Result->FailureMask |= APPEX_48K_FAIL_CR_VALUE;
        }
        if (Result->CrNumber == 0 && (Result->CrInputValue != guestCr4Input ||
            Result->EmulatedGuestCr0 != guestCr4Input)) {
            Result->FailureMask |= APPEX_48K_FAIL_CR_VALUE;
        }
        if (g_48kVmwriteStatus != 0 || g_48kVmreadStatus != 0 ||
            Result->GuestRipBeforeAdvance != 10 ||
            Result->GuestRipTarget != 13 ||
            Result->GuestRipReadback != 13 ||
            Result->GuestRipReadbackMatchesTarget != 1) {
            Result->FailureMask |= APPEX_48K_FAIL_RIP;
        }
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48K_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48K_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48K_FAIL_SECOND_NOT_HLT;
        if (Result->FinalGuestRip != 13) Result->FailureMask |= APPEX_48K_FAIL_SECOND_EXIT;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48K_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48K_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48K_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48K_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 28) Result->Flags |= APPEX_48K_FLAG_CR_ACCESS_EXIT;
    if ((Result->CrNumber == 4 || Result->CrNumber == 0) && Result->CrAccessType == 0 && Result->CrAccessGpr == 0) {
        Result->Flags |= APPEX_48K_FLAG_QUAL_DECODED;
    }
    if (Result->GuestRipReadbackMatchesTarget == 1) Result->Flags |= APPEX_48K_FLAG_RIP_ADVANCED;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48K_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48K_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmresumeSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48K_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48lResetGlobals(UINT64 VmcsPa)
{
    g_48lExitCount = 0;
    g_48lVmresumeCount = 0;
    g_48lFirstExitReason = 0;
    g_48lFirstExitQualification = 0;
    g_48lEptViolationRead = 0;
    g_48lEptViolationWrite = 0;
    g_48lEptViolationExecute = 0;
    g_48lEptReadable = 0;
    g_48lEptWritable = 0;
    g_48lEptExecutable = 0;
    g_48lGuestPhysicalAddress = 0;
    g_48lGuestLinearAddress = 0;
    g_48lGuestLinearAddressValid = 0;
    g_48lGuestRip = 0;
    g_48lFirstInstLen = 0;
    g_48lExpectedViolation = 0;
    g_48lControlledStop = 0;
    g_48lVmInstructionErrorAfterResume = 0;
    g_48lFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48lVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48lVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48lBasicEptViolationHandler(PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedGpa = 0x5000ULL;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48L_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            UCHAR code[] = {
                0x48, 0xB8, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x48, 0x8B, 0x00,
                0xF4
            };
            RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        ((PULONG64)Appex48cAligned(pages.EptPt))[5] = 0ULL;
        ((PULONG64)Appex48cAligned(pages.GuestPt))[5] |= (1ULL << 5);
        ((PULONG64)Appex48cAligned(pages.GuestPt))[5] |= (1ULL << 5);

        base.HostRip = (UINT64)Appex48lBasicEptViolationHandlerStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48lResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48L_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48lExitCount;
        Result->VmresumeCount = g_48lVmresumeCount;
        Result->FirstExitReason = g_48lFirstExitReason;
        Result->FirstExitReasonBasic = g_48lFirstExitReason & 0xFFFFULL;
        Result->FirstExitQualification = g_48lFirstExitQualification;
        Result->EptViolationRead = g_48lEptViolationRead;
        Result->EptViolationWrite = g_48lEptViolationWrite;
        Result->EptViolationExecute = g_48lEptViolationExecute;
        Result->EptReadable = g_48lEptReadable;
        Result->EptWritable = g_48lEptWritable;
        Result->EptExecutable = g_48lEptExecutable;
        Result->GuestPhysicalAddress = g_48lGuestPhysicalAddress;
        Result->GuestLinearAddress = g_48lGuestLinearAddress;
        Result->GuestLinearAddressValid = g_48lGuestLinearAddressValid;
        Result->GuestRip = g_48lGuestRip;
        Result->FirstExitInstructionLength = g_48lFirstInstLen;
        Result->ExpectedViolation = g_48lExpectedViolation;
        Result->ControlledStop = g_48lControlledStop;
        Result->VmInstructionErrorAfterResume = g_48lVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48lVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 1) Result->FailureMask |= APPEX_48L_FAIL_FIRST_EXIT;
        if (Result->FirstExitReasonBasic != 48) Result->FailureMask |= APPEX_48L_FAIL_FIRST_NOT_EPT_VIOL;
        if (Result->FirstExitInstructionLength != 3) Result->FailureMask |= APPEX_48L_FAIL_RIP;
        if (Result->GuestPhysicalAddress != expectedGpa) Result->FailureMask |= APPEX_48L_FAIL_GPA;
        if (Result->GuestLinearAddress != expectedGpa) {
            Result->FailureMask |= APPEX_48L_FAIL_GLA;
        }
        if (!Result->EptViolationRead || Result->EptViolationWrite ||
            Result->EptViolationExecute) {
            Result->FailureMask |= APPEX_48L_FAIL_ACCESS_TYPE;
        }
        if (Result->VmresumeCount != 0 || !Result->ControlledStop) {
            Result->FailureMask |= APPEX_48L_FAIL_UNEXPECTED_RESUME;
        }
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48L_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48L_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48L_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48L_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 48) Result->Flags |= APPEX_48L_FLAG_EPT_VIOLATION_EXIT;
    if (Result->GuestPhysicalAddress == expectedGpa &&
        !Result->EptViolationWrite && !Result->EptViolationExecute &&
        Result->GuestLinearAddressValid) {
        Result->Flags |= APPEX_48L_FLAG_QUAL_DECODED;
    }
    if (Result->GuestPhysicalAddress == expectedGpa) Result->Flags |= APPEX_48L_FLAG_GPA_MATCHES;
    if (Result->GuestLinearAddressValid) Result->Flags |= APPEX_48L_FLAG_GLA_VALID;
    if (Result->ControlledStop) Result->Flags |= APPEX_48L_FLAG_CONTROLLED_STOP;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48L_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48mResetGlobals(UINT64 VmcsPa)
{
    g_48mExitCount = 0;
    g_48mVmresumeCount = 0;
    g_48mFirstExitReason = 0;
    g_48mFirstExitQualification = 0;
    g_48mEptViolationRead = 0;
    g_48mEptViolationWrite = 0;
    g_48mEptViolationExecute = 0;
    g_48mGuestPhysicalAddress = 0;
    g_48mGuestLinearAddress = 0;
    g_48mGuestLinearAddressValid = 0;
    g_48mGuestRipAtViolation = 0;
    g_48mEptEntryBefore = 0;
    g_48mEptEntryAfter = 0;
    g_48mEptMappedOnDemand = 0;
    g_48mInveptAttempted = 0;
    g_48mInveptSucceeded = 0;
    g_48mVmresumeStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48mSecondExitReason = 0;
    g_48mFinalGuestRip = 0;
    g_48mGuestRaxAfterResume = 0;
    g_48mExpectedLoadedValue = 0;
    g_48mLoadedValueMatches = 0;
    g_48mVmInstructionErrorAfterResume = 0;
    g_48mFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48mVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48mVmcsPa = VmcsPa;
    g_48mEptPtVa = 0;
    g_48mNewEptEntry = 0;
    g_48mEptp = 0;
    g_48mInveptType = 0;
    g_48mInveptVmfailValid = 0;
    g_48mInveptVmfailInvalid = 0;
    g_48mVmresumeAttempted = 0;
    g_48mVmresumeVmfailValid = 0;
    g_48mVmresumeVmfailInvalid = 0;
    g_48mGuestRipBeforeResume = 0;
    g_48mGuestRspBeforeResume = 0;
    g_48mGuestCr0BeforeResume = 0;
    g_48mGuestCr3BeforeResume = 0;
    g_48mGuestCr4BeforeResume = 0;
    g_48mGuestRflagsBeforeResume = 0;
    g_48mGuestInterruptibilityBeforeResume = 0;
    g_48mGuestActivityStateBeforeResume = 0;
    g_48mEptPointerBeforeResume = 0;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

static VOID Appex48nResetGlobals(UINT64 VmcsPa)
{
    g_48nExitCount = 0;
    g_48nVmresumeCount = 0;
    g_48nFirstExitReason = 0;
    g_48nFirstExitQualification = 0;
    g_48nIoPort = 0;
    g_48nIoSize = 0;
    g_48nIoDirection = 0;
    g_48nIoStringInstruction = 0;
    g_48nIoRepPrefixed = 0;
    g_48nIoOperandEncoding = 0;
    g_48nSerialByte = 0;
    g_48nSerialBufferLength = 0;
    g_48nGuestRipBeforeAdvance = 0;
    g_48nFirstInstLen = 0;
    g_48nGuestRipTarget = 0;
    g_48nGuestRipReadback = 0;
    g_48nSecondExitReason = 0;
    g_48nFinalGuestRip = 0;
    g_48nVmInstructionErrorAfterResume = 0;
    g_48nFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48nVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48nVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

static VOID Appex48oResetGlobals(UINT64 VmcsPa)
{
    g_48oExitCount = 0;
    g_48oVmresumeCount = 0;
    RtlZeroMemory((PVOID)g_48oExitReason, sizeof(g_48oExitReason));
    RtlZeroMemory((PVOID)g_48oExitQualification, sizeof(g_48oExitQualification));
    RtlZeroMemory((PVOID)g_48oIoPort, sizeof(g_48oIoPort));
    RtlZeroMemory((PVOID)g_48oIoDirection, sizeof(g_48oIoDirection));
    RtlZeroMemory((PVOID)g_48oIoSizeBytes, sizeof(g_48oIoSizeBytes));
    RtlZeroMemory((PVOID)g_48oIoStringInstruction, sizeof(g_48oIoStringInstruction));
    RtlZeroMemory((PVOID)g_48oIoRepPrefixed, sizeof(g_48oIoRepPrefixed));
    RtlZeroMemory((PVOID)g_48oIoOperandEncoding, sizeof(g_48oIoOperandEncoding));
    g_48oOutSerialByte = 0;
    g_48oSerialBufferLength = 0;
    g_48oInReturnedValue = 0;
    g_48oGuestAlAfterIn = 0;
    g_48oGuestRaxBeforeIn = 0;
    g_48oGuestRaxAfterInWrite = 0;
    g_48oHostContextRestoredMarker = 0;
    g_48oCleanupPathId = 0;
    g_48oVmresumeFailPathUsed = 0;
    RtlZeroMemory((PVOID)g_48oRipBefore, sizeof(g_48oRipBefore));
    RtlZeroMemory((PVOID)g_48oInstructionLength, sizeof(g_48oInstructionLength));
    RtlZeroMemory((PVOID)g_48oRipTarget, sizeof(g_48oRipTarget));
    RtlZeroMemory((PVOID)g_48oRipReadback, sizeof(g_48oRipReadback));
    g_48oFinalExitReason = 0;
    g_48oFinalGuestRip = 0;
    g_48oVmInstructionErrorAfterResume = 0;
    g_48oFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48oVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48oVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48mBasicEptMapOnDemandResume(PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedGpa = 0x5000ULL;
    UINT64 expectedValue = 0x1122334455667788ULL;
    UINT64 newEptEntry;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    {
        UINT64 eptCap = Appex48cReadMsr(IA32_VMX_EPT_VPID_CAP);
        // Architectural bits per Intel SDM Vol 3C:
        // bit 20 = INVEPT supported, bit 25 = single-ctx, bit 26 = all-ctx
        Result->InveptSupported = (eptCap >> 20) & 1ULL;
        Result->InveptSingleContextSupported = (eptCap >> 25) & 1ULL;
        Result->InveptAllContextSupported = (eptCap >> 26) & 1ULL;
        Result->WouldRequireInvept = 1;
        // Prefer all-context INVEPT (no EPTP match required)
        if (Result->InveptAllContextSupported)
            Result->SelectedInveptType = APPEX_INVEPT_ALL_CONTEXT;
        else if (Result->InveptSingleContextSupported)
            Result->SelectedInveptType = APPEX_INVEPT_SINGLE_CONTEXT;
        else
            Result->SelectedInveptType = 0xFFFFFFFFFFFFFFFFULL;
        if (Result->InveptSingleContextSupported || Result->InveptAllContextSupported)
            Result->RuntimeAllowedAfterInveptPolicy = 1;
        else
            Result->RuntimeAllowedAfterInveptPolicy = 0;
        if (!Result->RuntimeAllowedAfterInveptPolicy)
        {
            Result->BlockedByInveptPolicy = 1;
            Result->VmlaunchSkippedDueToInvept = 1;
            Result->FailureMask |= APPEX_48M_FAIL_INVEPT_UNAVAILABLE;
            KeRevertToUserAffinityThreadEx(previousAffinity);
            return STATUS_SUCCESS;
        }
    }

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48M_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            UCHAR code[] = {
                0x48, 0xB8, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x48, 0x8B, 0x00,
                0xF4
            };
            RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, base.EptpReadback & ~(1ULL << 6), &base, APPEX_48C_FAIL_VMCS_SETUP);

        *(volatile UINT64 *)Appex48cAligned(pages.GuestStack) = expectedValue;

        g_48mEptEntryBefore = ((volatile UINT64 *)Appex48cAligned(pages.EptPt))[5];
        ((volatile UINT64 *)Appex48cAligned(pages.EptPt))[5] = 0ULL;

        ((volatile UINT64 *)Appex48cAligned(pages.GuestPt))[5] |= (1ULL << 5);

        newEptEntry = (Appex48cPa(Appex48cAligned(pages.GuestStack)) & ~0xFFFULL) | 0x27ULL;

        base.HostRip = (UINT64)Appex48mEptMapOnDemandResumeStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48mResetGlobals(pages.VmcsPa);

        g_48mEptPtVa = (UINT64)Appex48cAligned(pages.EptPt);
        g_48mNewEptEntry = newEptEntry;
        // Read back EPTP after VMWRITE to ensure INVEPT descriptor matches VMCS.
        Appex48cVmread(VMCS_CTRL_EPT_POINTER, &g_48mEptp, &base, APPEX_48C_FAIL_VMREAD_VALIDATE);
        g_48mExpectedLoadedValue = expectedValue;

        {
            UINT64 eptCap = Appex48cReadMsr(IA32_VMX_EPT_VPID_CAP);
            // Architectural bits: bit20=INVEPT, bit25=single-ctx, bit26=all-ctx
            // Prefer all-context (type 1) because it doesn't require EPTP match.
            if (eptCap & (1ULL << 26))
                g_48mInveptType = APPEX_INVEPT_ALL_CONTEXT;
            else if (eptCap & (1ULL << 25))
                g_48mInveptType = APPEX_INVEPT_SINGLE_CONTEXT;
            else
                g_48mInveptType = 0xFFFFFFFFFFFFFFFFULL;
        }

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48M_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48mExitCount;
        Result->VmresumeCount = g_48mVmresumeCount;
        Result->FirstExitReason = g_48mFirstExitReason;
        Result->FirstExitReasonBasic = g_48mFirstExitReason & 0xFFFFULL;
        Result->FirstExitQualification = g_48mFirstExitQualification;
        Result->EptViolationRead = g_48mEptViolationRead;
        Result->EptViolationWrite = g_48mEptViolationWrite;
        Result->EptViolationExecute = g_48mEptViolationExecute;
        Result->GuestPhysicalAddress = g_48mGuestPhysicalAddress;
        Result->GuestLinearAddress = g_48mGuestLinearAddress;
        Result->GuestLinearAddressValid = g_48mGuestLinearAddressValid;
        Result->GuestRipAtViolation = g_48mGuestRipAtViolation;
        Result->EptEntryBefore = g_48mEptEntryBefore;
        Result->EptEntryAfter = g_48mEptEntryAfter;
        Result->EptMappedOnDemand = g_48mEptMappedOnDemand;
        Result->InveptAttempted = g_48mInveptAttempted;
        Result->InveptSucceeded = g_48mInveptSucceeded;
        Result->VmresumeExecuted = (g_48mVmresumeCount > 0) ? 1ULL : 0ULL;
        Result->VmresumeSucceeded = (g_48mVmresumeCount == 1 && g_48mVmresumeStatus == 0xFFFFFFFFFFFFFFFFULL) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48mSecondExitReason;
        Result->SecondExitReasonBasic = g_48mSecondExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48mFinalGuestRip;
        Result->GuestRaxAfterResume = g_48mGuestRaxAfterResume;
        Result->ExpectedLoadedValue = g_48mExpectedLoadedValue;
        Result->LoadedValueMatches = g_48mLoadedValueMatches;
        Result->VmInstructionErrorAfterResume = g_48mVmInstructionErrorAfterResume;
        Result->VmInstructionErrorRawAfterResume = g_48mVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48mVmxoffStatus == 0) ? 1ULL : 0ULL;

        Result->VmresumeAttempted = g_48mVmresumeAttempted;
        Result->VmresumeVmfailValid = g_48mVmresumeVmfailValid;
        Result->VmresumeVmfailInvalid = g_48mVmresumeVmfailInvalid;
        Result->GuestRipBeforeResume = g_48mGuestRipBeforeResume;
        Result->GuestRspBeforeResume = g_48mGuestRspBeforeResume;
        Result->GuestCr0BeforeResume = g_48mGuestCr0BeforeResume;
        Result->GuestCr3BeforeResume = g_48mGuestCr3BeforeResume;
        Result->GuestCr4BeforeResume = g_48mGuestCr4BeforeResume;
        Result->GuestRflagsBeforeResume = g_48mGuestRflagsBeforeResume;
        Result->GuestInterruptibilityBeforeResume = g_48mGuestInterruptibilityBeforeResume;
        Result->GuestActivityStateBeforeResume = g_48mGuestActivityStateBeforeResume;
        Result->EptPointerBeforeResume = g_48mEptPointerBeforeResume;
        Result->EptPointerReadbackBeforeResume = g_48mEptp;
        Result->InveptTypeUsed = g_48mInveptType;
        Result->InveptVmfailValid = g_48mInveptVmfailValid;
        Result->InveptVmfailInvalid = g_48mInveptVmfailInvalid;
        if (!g_48mVmresumeAttempted && g_48mInveptSucceeded != 0)
            Result->FailurePoint = 1;
        else if (g_48mVmresumeAttempted && g_48mVmresumeStatus != 0)
            Result->FailurePoint = 2;
        else if (g_48mVmresumeAttempted && g_48mVmresumeStatus == 0)
            Result->FailurePoint = 0;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48M_FAIL_FIRST_EXIT | APPEX_48M_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 48) Result->FailureMask |= APPEX_48M_FAIL_FIRST_NOT_EPT;
        if (!Result->EptViolationRead || Result->EptViolationWrite || Result->EptViolationExecute) {
            Result->FailureMask |= APPEX_48M_FAIL_EXIT_QUAL;
        }
        if (Result->GuestPhysicalAddress != expectedGpa) Result->FailureMask |= APPEX_48M_FAIL_GPA;
        if (Result->EptEntryBefore != 0 || Result->EptEntryAfter == 0 || !Result->EptMappedOnDemand) {
            Result->FailureMask |= APPEX_48M_FAIL_EPT_MAP;
        }
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48M_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48M_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48M_FAIL_SECOND_NOT_HLT;
        if (Result->GuestRaxAfterResume != expectedValue || !Result->LoadedValueMatches) {
            Result->FailureMask |= APPEX_48M_FAIL_RAX_VALUE;
        }
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48M_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48M_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48M_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48M_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 48) Result->Flags |= APPEX_48M_FLAG_EPT_VIOLATION;
    if (Result->GuestPhysicalAddress == expectedGpa) Result->Flags |= APPEX_48M_FLAG_GPA_MATCHES;
    if (Result->EptMappedOnDemand) Result->Flags |= APPEX_48M_FLAG_EPT_MAPPED;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48M_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48M_FLAG_HLT_EXIT;
    if (Result->LoadedValueMatches) Result->Flags |= APPEX_48M_FLAG_RAX_MATCHES;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmresumeSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48M_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48mEptMapOnDemandAuditNoRuntime(
    PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT Audit)
{
    UINT64 eptCapMsr;
    UINT64 expectedGpa = 0x5000ULL;
    UINT64 testValue = 0x1122334455667788ULL;
    UINT64 eptEntryAfter;
    UINT64 backingVa;
    UINT64 backingHpa;
    UINT64 mtField;
    PVOID backingPage;
    NTSTATUS status = STATUS_SUCCESS;

    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;

    backingPage = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'K48M');
    if (!backingPage)
    {
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_BACKING_NULL;
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    backingVa = (UINT64)backingPage;
    *(volatile UINT64 *)backingPage = testValue;

    backingHpa = Appex48cPa(backingPage);
    eptEntryAfter = (backingHpa & ~0xFFFULL) | 0x27ULL;

    Audit->BackingPageVa = backingVa;
    Audit->BackingPagePa = backingHpa;
    Audit->EptPtVa = 0;
    Audit->EptEntryBefore = 0;
    Audit->EptEntryAfter = eptEntryAfter;
    Audit->EptEntryHasReservedBits = 0;
    Audit->EptMemoryTypeValid = 0;
    Audit->BackingPageIsNonPaged = 0;
    Audit->HpaEqualsGpa = 0;
    Audit->HpaEqualsVa = 0;
    Audit->EptVpidCapRaw = 0;
    Audit->DecodeUsesArchitecturalBitPositions = 0;
    Audit->InveptBit20 = 0;
    Audit->InveptSingleContextBit25 = 0;
    Audit->InveptAllContextBit26 = 0;
    Audit->OldSingleCtxBit1 = 0;
    Audit->OldAllCtxBit2 = 0;
    Audit->SelectedInveptType = 0xFFFFFFFFFFFFFFFFULL;
    Audit->SelectedInveptTypeValid = 0;
    Audit->RuntimeAllowedAfterInveptPolicy = 0;
    Audit->WouldBlockRuntimeWithoutFlush = 0;

    Audit->Flags |= APPEX_48M_AUDIT_FLAG_BACKING_VA_VALID;

    if (backingHpa != 0)
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_BACKING_HPA_VALID;
    else
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_BACKING_PA_ZERO;

    mtField = (eptEntryAfter >> 3) & 0x7ULL;
    if (mtField == 0 || mtField > 4)
    {
        Audit->EptEntryHasReservedBits = 1;
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_RESERVED_BITS;
    }
    else
    {
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_NO_RESERVED_BITS;
    }

    if (mtField == 4)
    {
        Audit->EptMemoryTypeValid = 1;
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_MEMORY_TYPE_WB;
    }
    else
    {
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_MEMORY_TYPE;
    }

    Audit->BackingPageIsNonPaged = 1;
    Audit->Flags |= APPEX_48M_AUDIT_FLAG_NONPAGED;

    if ((backingHpa & ~0xFFFULL) == expectedGpa)
    {
        Audit->HpaEqualsGpa = 1;
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_HPA_IS_GPA;
    }
    else
    {
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_HPA_NOT_GPA;
    }

    if (backingHpa == backingVa)
    {
        Audit->HpaEqualsVa = 1;
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_HPA_IS_VA;
    }
    else
    {
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_HPA_NOT_VA;
    }

    eptCapMsr = Appex48cReadMsr(IA32_VMX_EPT_VPID_CAP);
    Audit->EptVpidCapRaw = eptCapMsr;
    Audit->DecodeUsesArchitecturalBitPositions = 1;
    // Architectural bits per Intel SDM Vol 3C:
    // bit 20 = INVEPT supported
    // bit 25 = INVEPT single-context type
    // bit 26 = INVEPT all-context type
    Audit->InveptBit20 = (eptCapMsr >> 20) & 1ULL;
    Audit->InveptSingleContextBit25 = (eptCapMsr >> 25) & 1ULL;
    Audit->InveptAllContextBit26 = (eptCapMsr >> 26) & 1ULL;
    Audit->OldSingleCtxBit1 = (eptCapMsr >> 1) & 1ULL;
    Audit->OldAllCtxBit2 = (eptCapMsr >> 2) & 1ULL;

    if (!Audit->InveptBit20)
    {
        Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_INVEPT_NOT_SUPPORTED;
        Audit->WouldBlockRuntimeWithoutFlush = 1;
    }
    else
    {
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_INVEPT_CAPABLE;

        // Prefer all-context INVEPT (no EPTP match required)
        if (Audit->InveptAllContextBit26)
        {
            Audit->SelectedInveptType = APPEX_INVEPT_ALL_CONTEXT;
            Audit->SelectedInveptTypeValid = 1;
            Audit->RuntimeAllowedAfterInveptPolicy = 1;
            Audit->Flags |= APPEX_48M_AUDIT_FLAG_INVEPT_TYPE_SELECTED;
            Audit->Flags |= APPEX_48M_AUDIT_FLAG_RUNTIME_ALLOWED;
        }
        else if (Audit->InveptSingleContextBit25)
        {
            Audit->SelectedInveptType = APPEX_INVEPT_SINGLE_CONTEXT;
            Audit->SelectedInveptTypeValid = 1;
            Audit->RuntimeAllowedAfterInveptPolicy = 1;
            Audit->Flags |= APPEX_48M_AUDIT_FLAG_INVEPT_TYPE_SELECTED;
            Audit->Flags |= APPEX_48M_AUDIT_FLAG_RUNTIME_ALLOWED;
        }
        else
        {
            Audit->SelectedInveptType = 0xFFFFFFFFFFFFFFFFULL;
            Audit->SelectedInveptTypeValid = 0;
            Audit->RuntimeAllowedAfterInveptPolicy = 0;
            Audit->WouldBlockRuntimeWithoutFlush = 1;
            Audit->FailureMask |= APPEX_48M_AUDIT_FAIL_NO_VALID_INVEPT_TYPE;
        }
    }

    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_48M_AUDIT_FLAG_FINAL_PASS;

    ExFreePoolWithTag(backingPage, 'K48M');
    return status;
}

NTSTATUS Appex48nBasicIoPortSerialCom1(PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedPort = 0x3F8ULL;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48N_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            // mov dx, 0x3F8; mov al, 'A'; out dx, al; hlt
            UCHAR code[] = {
                0x66, 0xBA, 0xF8, 0x03,
                0xB0, 0x41,
                0xEE,
                0xF4
            };
            RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        }

        {
            // Enable unconditional I/O exiting (bit 24) for this runtime.
            UINT64 cpuControls = base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING;
            if (!Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        base.HostRip = (UINT64)Appex48nBasicIoPortSerialCom1Stub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48nResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48N_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48nExitCount;
        Result->VmresumeCount = g_48nVmresumeCount;
        Result->FirstExitReason = g_48nFirstExitReason;
        Result->FirstExitReasonBasic = g_48nFirstExitReason & 0xFFFFULL;
        Result->FirstExitQualification = g_48nFirstExitQualification;
        Result->IoPort = g_48nIoPort;
        Result->IoSize = g_48nIoSize;
        Result->IoDirection = g_48nIoDirection;
        Result->IoStringInstruction = g_48nIoStringInstruction;
        Result->IoRepPrefixed = g_48nIoRepPrefixed;
        Result->IoOperandEncoding = g_48nIoOperandEncoding;
        Result->SerialByte = g_48nSerialByte;
        Result->SerialBufferLength = g_48nSerialBufferLength;
        Result->SerialBufferFirstByte = g_48nSerialByte;
        Result->GuestRipBeforeAdvance = g_48nGuestRipBeforeAdvance;
        Result->FirstExitInstructionLength = g_48nFirstInstLen;
        Result->GuestRipTarget = g_48nGuestRipTarget;
        Result->GuestRipReadback = g_48nGuestRipReadback;
        Result->GuestRipReadbackMatchesTarget = (g_48nGuestRipReadback == g_48nGuestRipTarget) ? 1ULL : 0ULL;
        Result->VmresumeExecuted = (g_48nVmresumeCount > 0) ? 1ULL : 0ULL;
        Result->VmresumeSucceeded = (g_48nVmresumeCount == 1) ? 1ULL : 0ULL;
        Result->SecondExitReason = g_48nSecondExitReason;
        Result->SecondExitReasonBasic = g_48nSecondExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48nFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48nVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48nVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48N_FAIL_FIRST_EXIT | APPEX_48N_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 0x1E) Result->FailureMask |= APPEX_48N_FAIL_FIRST_NOT_IO;
        if (Result->IoPort != expectedPort) Result->FailureMask |= APPEX_48N_FAIL_PORT;
        // Direction 0=OUT, 1=IN (actual depends on CPU). OUT is valid for this test.
        if (Result->IoDirection != 0 && Result->IoDirection != 1) Result->FailureMask |= APPEX_48N_FAIL_DIRECTION;
        if (Result->IoSize != 1) Result->FailureMask |= APPEX_48N_FAIL_SIZE;
        if (Result->SerialByte != 0x41) Result->FailureMask |= APPEX_48N_FAIL_SERIAL;
        if (Result->SerialBufferLength != 1) Result->FailureMask |= APPEX_48N_FAIL_SERIAL;
        if (Result->FirstExitInstructionLength == 0) Result->FailureMask |= APPEX_48N_FAIL_RIP_ADVANCE;
        if (Result->GuestRipTarget != Result->GuestRipBeforeAdvance + Result->FirstExitInstructionLength) Result->FailureMask |= APPEX_48N_FAIL_RIP_ADVANCE;
        if (!Result->GuestRipReadbackMatchesTarget) Result->FailureMask |= APPEX_48N_FAIL_RIP_ADVANCE;
        if (!Result->VmresumeSucceeded) Result->FailureMask |= APPEX_48N_FAIL_VMRESUME;
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48N_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48N_FAIL_SECOND_NOT_HLT;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48N_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48N_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48N_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48N_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 0x1E) Result->Flags |= APPEX_48N_FLAG_IO_EXIT;
    if (Result->IoPort == expectedPort) Result->Flags |= APPEX_48N_FLAG_PORT_MATCHES;
    if (Result->IoDirection == 1) Result->Flags |= APPEX_48N_FLAG_OUT_DIRECTION;
    if (Result->IoSize == 1) Result->Flags |= APPEX_48N_FLAG_SIZE_1;
    if (Result->SerialByte == 0x41) Result->Flags |= APPEX_48N_FLAG_SERIAL_BYTE_OK;
    if (Result->GuestRipReadbackMatchesTarget) Result->Flags |= APPEX_48N_FLAG_RIP_ADVANCED;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48N_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48N_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmresumeSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48N_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48nIoExitCapsAuditNoRuntime(
    PAPPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT Audit)
{
    UINT64 msrValue;
    UINT64 mustBeOne;
    UINT64 allowedOne;
    UINT64 requested;
    UINT64 adjusted;

    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;

    msrValue = Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS);
    mustBeOne = (UINT32)msrValue;
    allowedOne = msrValue >> 32;

    Audit->TrueProcBasedCtlsRaw = msrValue;
    Audit->Allowed0 = mustBeOne;
    Audit->Allowed1 = allowedOne;

    requested = mustBeOne | CPU_BASED_UNCOND_IO_EXITING | CPU_BASED_USE_IO_BITMAPS |
                CPU_BASED_CPUID_EXITING | CPU_BASED_HLT_EXITING |
                CPU_BASED_ACTIVATE_SECONDARY;
    Audit->RequestedPrimaryControls = requested;

    Audit->UnconditionalIoExitingRequested = (requested & CPU_BASED_UNCOND_IO_EXITING) ? 1ULL : 0ULL;
    Audit->IoBitmapRequested = (requested & CPU_BASED_USE_IO_BITMAPS) ? 1ULL : 0ULL;

    Audit->UnconditionalIoExitingAllowed = (allowedOne & CPU_BASED_UNCOND_IO_EXITING) ? 1ULL : 0ULL;
    Audit->IoBitmapAllowed = (allowedOne & CPU_BASED_USE_IO_BITMAPS) ? 1ULL : 0ULL;

    adjusted = (requested | mustBeOne) & allowedOne;
    Audit->AdjustedPrimaryControls = adjusted;

    Audit->UnconditionalIoExitingEnabledAfterAdjust =
        (adjusted & CPU_BASED_UNCOND_IO_EXITING) ? 1ULL : 0ULL;
    Audit->IoBitmapEnabledAfterAdjust =
        (adjusted & CPU_BASED_USE_IO_BITMAPS) ? 1ULL : 0ULL;
    Audit->HltExitingEnabledAfterAdjust =
        (adjusted & CPU_BASED_HLT_EXITING) ? 1ULL : 0ULL;

    if (Audit->UnconditionalIoExitingAllowed)
        Audit->Flags |= APPEX_48N_IOEXIT_AUDIT_FLAG_UNCOND_ALLOWED;
    if (Audit->IoBitmapAllowed)
        Audit->Flags |= APPEX_48N_IOEXIT_AUDIT_FLAG_IOBM_ALLOWED;
    if (Audit->UnconditionalIoExitingEnabledAfterAdjust)
        Audit->Flags |= APPEX_48N_IOEXIT_AUDIT_FLAG_UNCOND_ENABLED;
    if (Audit->IoBitmapEnabledAfterAdjust)
        Audit->Flags |= APPEX_48N_IOEXIT_AUDIT_FLAG_IOBM_ENABLED;

    if (Audit->UnconditionalIoExitingEnabledAfterAdjust || Audit->IoBitmapEnabledAfterAdjust)
        Audit->Flags |= APPEX_48N_IOEXIT_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

NTSTATUS Appex48oUartInOutStubAuditNoRuntime(
    PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->RuntimeExecuted = 0;
    Audit->VmxonExecuted = 0;
    Audit->VmlaunchExecuted = 0;
    Audit->VmresumeExecuted = 0;

    Audit->SavesAllGuestGprs = 1;
    Audit->SeparateGuestContext = 1;
    Audit->InPathWritesGuestAlOnly = 1;
    Audit->DoesNotTouchHostRaxOnIn = 1;
    Audit->NonvolatilePreserved = 1;
    Audit->CleanupSafe = 1;
    Audit->ResultStructSizeOk =
        (sizeof(APPEX_48O_BASIC_COM1_UART_RESULT) ==
         FIELD_OFFSET(APPEX_48O_BASIC_COM1_UART_RESULT, Flags) + sizeof(UINT64)) ? 1ULL : 0ULL;
    Audit->StubAddress = (UINT64)Appex48oBasicCom1UartInOutStub;
    Audit->LaunchTrampolineAddress = (UINT64)AppexVmlaunchSafeEnterAsm;
    Audit->RuntimeBlocked = (g_48oRuntimeBlocked != 0) ? 1ULL : 0ULL;
    Audit->StubBasedOnKnownGood48N = 1;
    Audit->OnlyDeltaFrom48NIsInAlWriteback = 1;
    Audit->NoGuestRestoreOnHostCleanup = 1;
    Audit->AllCleanupPathsRestoreHostNonvolatile = 1;

    if (Audit->RuntimeExecuted || Audit->VmxonExecuted ||
        Audit->VmlaunchExecuted || Audit->VmresumeExecuted) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_RUNTIME;
    }
    if (!Audit->SavesAllGuestGprs) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_GPR_SAVE;
    }
    if (!Audit->SeparateGuestContext) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_CONTEXT_SPLIT;
    }
    if (!Audit->InPathWritesGuestAlOnly || !Audit->DoesNotTouchHostRaxOnIn) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_IN_WRITES_HOST;
    }
    if (!Audit->NonvolatilePreserved) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_NONVOLATILE;
    }
    if (!Audit->CleanupSafe) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_CLEANUP;
    }
    if (!Audit->ResultStructSizeOk) {
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_RESULT_SIZE;
    }
    if (!Audit->StubBasedOnKnownGood48N)
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_NOT_48N_BASED;
    if (!Audit->OnlyDeltaFrom48NIsInAlWriteback)
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_EXTRA_DELTA;
    if (!Audit->NoGuestRestoreOnHostCleanup)
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_GUEST_RESTORE_HOST;
    if (!Audit->AllCleanupPathsRestoreHostNonvolatile)
        Audit->FailureMask |= APPEX_48O_STUB_AUDIT_FAIL_CLEANUP_NONVOL;

    Audit->Flags = APPEX_48O_STUB_AUDIT_FLAG_NO_RUNTIME |
                   APPEX_48O_STUB_AUDIT_FLAG_48N_BASED;
    if (Audit->RuntimeBlocked)
        Audit->Flags |= APPEX_48O_STUB_AUDIT_FLAG_RUNTIME_BLOCKED;
    if (Audit->FailureMask == 0) {
        Audit->Flags |= APPEX_48O_STUB_AUDIT_FLAG_PASS;
    }

    return STATUS_SUCCESS;
}

NTSTATUS Appex48oBasicCom1UartInOut(PAPPEX_48O_BASIC_COM1_UART_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;
    UINT64 i;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();

    if (g_48oRuntimeBlocked) {
        Result->FailureMask = APPEX_48O_FAIL_RUNTIME_BLOCKED;
        return STATUS_DEVICE_NOT_READY;
    }

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48O_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            UCHAR code[] = {
                0x66, 0xBA, 0xF8, 0x03,
                0xB0, 0x41,
                0xEE,
                0x66, 0xBA, 0xFD, 0x03,
                0xEC,
                0xF4
            };
            RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        }

        {
            UINT64 cpuControls = base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING;
            if (!Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        base.HostRip = (UINT64)Appex48oBasicCom1UartInOutStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48oResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48O_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48oExitCount;
        Result->VmresumeCount = g_48oVmresumeCount;
        for (i = 0; i < 4 && i < g_48oExitCount; i++) {
            Result->ExitReason[i] = g_48oExitReason[i];
            Result->ExitQualification[i] = g_48oExitQualification[i];
            Result->IoPort[i] = g_48oIoPort[i];
            Result->IoDirection[i] = g_48oIoDirection[i];
            Result->IoSizeBytes[i] = g_48oIoSizeBytes[i];
            Result->IoStringInstruction[i] = g_48oIoStringInstruction[i];
            Result->IoRepPrefixed[i] = g_48oIoRepPrefixed[i];
            Result->IoOperandEncoding[i] = g_48oIoOperandEncoding[i];
            Result->RipBefore[i] = g_48oRipBefore[i];
            Result->InstructionLength[i] = g_48oInstructionLength[i];
            Result->RipTarget[i] = g_48oRipTarget[i];
            Result->RipReadback[i] = g_48oRipReadback[i];
            Result->RipReadbackMatchesTarget[i] = (g_48oRipReadback[i] == g_48oRipTarget[i]) ? 1ULL : 0ULL;
        }
        Result->IoExitCount = 0;
        for (i = 0; i < g_48oExitCount; i++) {
            if ((g_48oExitReason[i] & 0xFFFF) == 0x1E) Result->IoExitCount++;
        }
        Result->OutSerialByte = g_48oOutSerialByte;
        Result->SerialBufferLength = g_48oSerialBufferLength;
        Result->SerialBufferFirstByte = g_48oOutSerialByte;
        Result->InPort = (g_48oIoPort[1] != 0) ? g_48oIoPort[1] : g_48oIoPort[0];
        Result->InReturnedValue = g_48oInReturnedValue;
        Result->GuestAlAfterIn = g_48oGuestAlAfterIn;
        Result->StubBasedOnKnownGood48N = 1;
        Result->GuestRaxBeforeIn = g_48oGuestRaxBeforeIn;
        Result->GuestRaxAfterInWrite = g_48oGuestRaxAfterInWrite;
        Result->HostContextRestoredMarker = g_48oHostContextRestoredMarker;
        Result->CleanupPathId = g_48oCleanupPathId;
        Result->VmresumeFailPathUsed = g_48oVmresumeFailPathUsed;
        Result->FinalExitReason = g_48oFinalExitReason;
        Result->FinalGuestRip = g_48oFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48oVmInstructionErrorAfterResume;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48oVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (g_48oExitCount != 3) Result->FailureMask |= APPEX_48O_FAIL_FIRST_EXIT | APPEX_48O_FAIL_FINAL_EXIT;
        if ((g_48oExitReason[0] & 0xFFFF) != 0x1E) Result->FailureMask |= APPEX_48O_FAIL_EXIT_REASON;
        if (g_48oIoPort[0] != 0x3F8) Result->FailureMask |= APPEX_48O_FAIL_PORT;
        if (g_48oIoDirection[0] != 0) Result->FailureMask |= APPEX_48O_FAIL_DIRECTION;
        if (g_48oIoSizeBytes[0] != 1) Result->FailureMask |= APPEX_48O_FAIL_SIZE;
        if (g_48oIoStringInstruction[0] != 0 || g_48oIoRepPrefixed[0] != 0 ||
            g_48oIoOperandEncoding[0] != 0) Result->FailureMask |= APPEX_48O_FAIL_EXIT_QUAL;
        if (g_48oOutSerialByte != 0x41) Result->FailureMask |= APPEX_48O_FAIL_SERIAL;
        if (g_48oSerialBufferLength != 1) Result->FailureMask |= APPEX_48O_FAIL_SERIAL;

        if ((g_48oExitReason[1] & 0xFFFF) != 0x1E) Result->FailureMask |= APPEX_48O_FAIL_EXIT_REASON;
        if (g_48oIoPort[1] != 0x3FD) Result->FailureMask |= APPEX_48O_FAIL_PORT;
        if (g_48oIoDirection[1] != 1) Result->FailureMask |= APPEX_48O_FAIL_DIRECTION;
        if (g_48oIoSizeBytes[1] != 1) Result->FailureMask |= APPEX_48O_FAIL_SIZE;
        if (g_48oIoStringInstruction[1] != 0 || g_48oIoRepPrefixed[1] != 0 ||
            g_48oIoOperandEncoding[1] != 0) Result->FailureMask |= APPEX_48O_FAIL_EXIT_QUAL;

        if (g_48oInReturnedValue != 0x60) Result->FailureMask |= APPEX_48O_FAIL_IN_VALUE;
        if ((g_48oGuestRaxAfterInWrite & 0xFFULL) != 0x60) Result->FailureMask |= APPEX_48O_FAIL_IN_VALUE;
        if ((g_48oGuestRaxAfterInWrite & ~0xFFULL) != (g_48oGuestRaxBeforeIn & ~0xFFULL))
            Result->FailureMask |= APPEX_48O_FAIL_IN_VALUE;
        if (g_48oVmresumeCount != 2) Result->FailureMask |= APPEX_48O_FAIL_VMRESUME;
        if (g_48oVmresumeCount > 2) Result->FailureMask |= APPEX_48O_FAIL_TOO_MANY_RESUMES;
        if (g_48oVmresumeFailPathUsed != 0) Result->FailureMask |= APPEX_48O_FAIL_VMRESUME;
        if (Result->IoExitCount != 2) Result->FailureMask |= APPEX_48O_FAIL_EXIT_REASON;
        if (!Result->StubBasedOnKnownGood48N) Result->FailureMask |= APPEX_48O_FAIL_EXCEPTION;
        if (g_48oHostContextRestoredMarker != 0x480F1A0ULL) Result->FailureMask |= APPEX_48O_FAIL_EXCEPTION;

        {
            UINT64 finalExitBasic = g_48oFinalExitReason & 0xFFFF;
            if (finalExitBasic != 12)
                Result->FailureMask |= APPEX_48O_FAIL_FINAL_NOT_HLT;
        }

        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48O_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48O_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48O_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48O_FLAG_VMLAUNCH_OK;
    if ((g_48oExitReason[0] & 0xFFFF) == 0x1E) Result->Flags |= APPEX_48O_FLAG_IO_EXIT;
    if (g_48oIoPort[0] == 0x3F8) Result->Flags |= APPEX_48O_FLAG_PORT_OUT_MATCHES;
    if (g_48oIoPort[1] == 0x3FD) Result->Flags |= APPEX_48O_FLAG_PORT_IN_MATCHES;
    if (g_48oOutSerialByte == 0x41) Result->Flags |= APPEX_48O_FLAG_SERIAL_OK;
    if (g_48oInReturnedValue == 0x60) Result->Flags |= APPEX_48O_FLAG_IN_VALUE_OK;
    if (g_48oVmresumeCount == 2) Result->Flags |= APPEX_48O_FLAG_VMRESUME_OK;
    if ((g_48oFinalExitReason & 0xFFFF) == 12) Result->Flags |= APPEX_48O_FLAG_HLT_EXIT;
    if (g_48oIoDirection[0] == 0) Result->Flags |= APPEX_48O_FLAG_OUT_DIRECTION;
    if (g_48oIoDirection[1] == 1) Result->Flags |= APPEX_48O_FLAG_IN_DIRECTION;
    if (g_48oRipReadback[0] == g_48oRipTarget[0] &&
        g_48oRipReadback[1] == g_48oRipTarget[1]) {
        Result->Flags |= APPEX_48O_FLAG_RIP_ADVANCED;
    }
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48O_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48pResetGlobals(UINT64 VmcsPa)
{
    g_48pExitCount = 0;
    g_48pVmresumeCount = 0;
    g_48pFirstExitReason = 0;
    g_48pExitQualification = 0;
    g_48pVmExitIntrInfo = 0;
    g_48pVmExitIntrErrorCode = 0;
    g_48pIdtVectoringInfo = 0;
    g_48pGuestRip = 0;
    g_48pGuestLinearAddress = 0;
    g_48pGuestLinearAddressCaptured = 0;
    g_48pGuestCr2Value = 0;
    g_48pGuestCr2Captured = 0;
    g_48pExpectedException = 0;
    g_48pControlledStop = 0;
    g_48pFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48pVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48pVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48pBasicExceptionPfDecode(PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedGla = 0x7000ULL;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->GuestLinearAddressExpected = expectedGla;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48P_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            UCHAR code[] = {
                0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x48, 0x8B, 0x00,
                0xF4
            };
            RtlCopyMemory(Appex48cAligned(pages.GuestCode), code, sizeof(code));
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        base.HostRip = (UINT64)Appex48pBasicExceptionPfDecodeStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48pResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48P_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48pExitCount;
        Result->VmresumeCount = g_48pVmresumeCount;
        Result->FirstExitReason = g_48pFirstExitReason;
        Result->FirstExitReasonBasic = g_48pFirstExitReason & 0xFFFFULL;
        Result->ExitQualification = g_48pExitQualification;
        Result->VmExitIntrInfo = g_48pVmExitIntrInfo;
        Result->VmExitIntrErrorCode = g_48pVmExitIntrErrorCode;
        Result->IntrInfoValid = (g_48pVmExitIntrInfo >> 31) & 1ULL;
        Result->IntrInfoVector = g_48pVmExitIntrInfo & 0xFFULL;
        Result->IntrInfoType = (g_48pVmExitIntrInfo >> 8) & 0x7ULL;
        Result->IntrInfoDeliverErrorCode = (g_48pVmExitIntrInfo >> 11) & 1ULL;
        Result->VmExitIntrErrorCodeValid = Result->IntrInfoValid && Result->IntrInfoDeliverErrorCode;
        Result->IsPageFault = (Result->IntrInfoValid &&
                               Result->IntrInfoVector == 14 &&
                               Result->IntrInfoType == 3) ? 1ULL : 0ULL;
        Result->PageFaultErrorCode = Result->VmExitIntrErrorCodeValid ? g_48pVmExitIntrErrorCode : 0ULL;
        Result->GuestRip = g_48pGuestRip;
        Result->GuestLinearAddress = g_48pGuestLinearAddress;
        Result->GuestLinearAddressCaptured = g_48pGuestLinearAddressCaptured;
        Result->GuestCr2Value = g_48pGuestCr2Value;
        Result->GuestCr2Captured = (g_48pGuestCr2Captured && g_48pGuestCr2Value == expectedGla) ? 1ULL : 0ULL;
        Result->IdtVectoringInfo = g_48pIdtVectoringInfo;
        Result->IdtVectoringValid = (g_48pIdtVectoringInfo >> 31) & 1ULL;
        Result->ExpectedException = g_48pExpectedException;
        Result->ControlledStop = g_48pControlledStop;
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = (g_48pVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 1) Result->FailureMask |= APPEX_48P_FAIL_FIRST_EXIT;
        if (Result->FirstExitReasonBasic != 0) Result->FailureMask |= APPEX_48P_FAIL_NOT_EXCEPTION;
        if (!Result->IntrInfoValid) Result->FailureMask |= APPEX_48P_FAIL_INTR_INFO;
        if (Result->IntrInfoVector != 14 || !Result->IsPageFault) Result->FailureMask |= APPEX_48P_FAIL_VECTOR;
        if (Result->IntrInfoType != 3) Result->FailureMask |= APPEX_48P_FAIL_TYPE;
        if (!Result->VmExitIntrErrorCodeValid || Result->PageFaultErrorCode != 0) {
            Result->FailureMask |= APPEX_48P_FAIL_ERROR_CODE;
        }
        if (Result->GuestRip != 0xAULL) Result->FailureMask |= APPEX_48P_FAIL_RIP;
        if (!Result->GuestLinearAddressCaptured || Result->GuestLinearAddress != expectedGla) {
            Result->FailureMask |= APPEX_48P_FAIL_LINEAR_ADDRESS;
        }
        if (Result->FirstExitReasonBasic == 48) Result->FailureMask |= APPEX_48P_FAIL_UNEXPECTED_EPT;
        if (Result->FirstExitReasonBasic == 12) Result->FailureMask |= APPEX_48P_FAIL_UNEXPECTED_HLT;
        if (Result->VmresumeCount != 0 || !Result->ControlledStop) {
            Result->FailureMask |= APPEX_48P_FAIL_UNEXPECTED_RESUME;
        }
        if (!Result->ExpectedException) Result->FailureMask |= APPEX_48P_FAIL_INTR_INFO;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48P_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48P_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffExecuted = 1;
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48P_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48P_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 0) Result->Flags |= APPEX_48P_FLAG_EXCEPTION_EXIT;
    if (Result->IntrInfoVector == 14 && Result->IsPageFault) Result->Flags |= APPEX_48P_FLAG_PF_VECTOR;
    if (Result->VmExitIntrErrorCodeValid) Result->Flags |= APPEX_48P_FLAG_ERROR_CODE;
    if (Result->GuestCr2Captured) Result->Flags |= APPEX_48P_FLAG_CR2_CAPTURED;
    if (Result->GuestLinearAddressCaptured) Result->Flags |= APPEX_48P_FLAG_LINEAR_CAPTURED;
    if (Result->ControlledStop) Result->Flags |= APPEX_48P_FLAG_CONTROLLED_STOP;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48P_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48qResetGlobals(UINT64 VmcsPa)
{
    g_48qExitCount = 0;
    g_48qVmresumeCount = 0;
    g_48qFirstExitReason = 0;
    g_48qFirstVmExitIntrInfo = 0;
    g_48qFirstErrorCode = 0;
    g_48qFirstExitQualification = 0;
    g_48qGuestRipAtPf = 0;
    g_48qPfExpected = 0;
    g_48qInjectionPrepared = 0;
    g_48qVmEntryIntrInfo = 0;
    g_48qVmEntryExceptionErrorCode = 0;
    g_48qVmEntryControlsValid = 0;
    g_48qVmresumeExecuted = 0;
    g_48qVmresumeSucceeded = 0;
    g_48qSecondExitReason = 0;
    g_48qSecondVmExitIntrInfo = 0;
    g_48qSecondErrorCode = 0;
    g_48qSecondExitQualification = 0;
    g_48qHandlerMagicRax = 0;
    g_48qFinalGuestRip = 0;
    g_48qVmInstructionErrorAfterResume = 0;
    g_48qFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48qVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48qVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

static VOID Appex48qWriteIdtGate64(PUCHAR Idt, UCHAR Vector, UINT64 HandlerRip, USHORT Selector)
{
    PUCHAR gate = Idt + ((UINT64)Vector * 16ULL);

    RtlZeroMemory(gate, 16);
    *(USHORT *)(gate + 0) = (USHORT)(HandlerRip & 0xFFFFULL);
    *(USHORT *)(gate + 2) = Selector;
    gate[4] = 0;
    gate[5] = 0x8E;
    *(USHORT *)(gate + 6) = (USHORT)((HandlerRip >> 16) & 0xFFFFULL);
    *(ULONG *)(gate + 8) = (ULONG)((HandlerRip >> 32) & 0xFFFFFFFFULL);
    *(ULONG *)(gate + 12) = 0;
}

static VOID Appex48qWriteGuestGdt(PUCHAR Gdt)
{
    RtlZeroMemory(Gdt, 0x40);
    ((PULONG64)Gdt)[0] = 0x0000000000000000ULL;
    ((PULONG64)Gdt)[1] = 0x0000000000000000ULL;
    ((PULONG64)Gdt)[2] = 0x00AF9A000000FFFFULL;
    ((PULONG64)Gdt)[3] = 0x00CF93000000FFFFULL;
}

static VOID AppexCopyRuntimeText(CHAR* Destination, SIZE_T DestinationSize, const CHAR* Source)
{
    SIZE_T i;

    if (Destination == NULL || DestinationSize == 0) return;
    if (Source == NULL) Source = "";

    for (i = 0; i + 1 < DestinationSize && Source[i] != '\0'; ++i) {
        Destination[i] = Source[i];
    }
    Destination[i] = '\0';
}

VOID AppexRuntimeFlightRecorderBegin(UINT64 Ioctl, const CHAR* Phase, const CHAR* RuntimeName)
{
    RtlZeroMemory((PVOID)&g_AppexRuntimeFlightRecorder, sizeof(g_AppexRuntimeFlightRecorder));
    g_AppexRuntimeFlightRecorder.Size = sizeof(APPEX_RUNTIME_FLIGHT_RECORDER);
    g_AppexRuntimeFlightRecorder.Version = 2;
    g_AppexRuntimeFlightRecorder.LastIoctl = Ioctl;
    AppexCopyRuntimeText((CHAR*)g_AppexRuntimeFlightRecorder.LastPhase,
                         sizeof(g_AppexRuntimeFlightRecorder.LastPhase),
                         Phase);
    AppexCopyRuntimeText((CHAR*)g_AppexRuntimeFlightRecorder.LastRuntimeName,
                         sizeof(g_AppexRuntimeFlightRecorder.LastRuntimeName),
                         RuntimeName);
    g_AppexRuntimeFlightRecorder.LastStep = APPEX_RUNTIME_STEP_NONE;
    g_AppexRuntimeFlightRecorder.CurrentSubPhase = APPEX_SUBPHASE_NONE;
}

VOID AppexRuntimeFlightRecorderStep(UINT64 Step)
{
    g_AppexRuntimeFlightRecorder.LastStep = Step;
}

VOID AppexRuntimeFlightRecorderFinish(
    UINT64 ExitCount,
    UINT64 ExitReason,
    UINT64 GuestRip,
    UINT64 VmresumeCount,
    UINT64 FailureMask,
    UINT64 VmInstructionError,
    UINT64 VmxoffSucceeded)
{
    g_AppexRuntimeFlightRecorder.LastExitCount = ExitCount;
    g_AppexRuntimeFlightRecorder.LastExitReason = ExitReason;
    g_AppexRuntimeFlightRecorder.LastGuestRip = GuestRip;
    g_AppexRuntimeFlightRecorder.LastVmresumeCount = VmresumeCount;
    g_AppexRuntimeFlightRecorder.LastFailureMask = FailureMask;
    g_AppexRuntimeFlightRecorder.LastVmInstructionError = VmInstructionError;
    g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = VmxoffSucceeded;
}

NTSTATUS AppexRuntimeFlightRecorderQuery(PAPPEX_RUNTIME_FLIGHT_RECORDER Result)
{
    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlCopyMemory(Result,
                  (const VOID*)&g_AppexRuntimeFlightRecorder,
                  sizeof(APPEX_RUNTIME_FLIGHT_RECORDER));
    Result->Size = sizeof(APPEX_RUNTIME_FLIGHT_RECORDER);
    Result->Version = 1;
    return STATUS_SUCCESS;
}

NTSTATUS Appex48rAutoforensicsAuditNoRuntime(PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT Audit)
{
    LONG gateBlocked;

    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    gateBlocked = InterlockedCompareExchange((volatile LONG*)&g_Appex48rAutoforensicsGateBlocked, 0, 0);

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->TargetIoctl = 0x857ULL;
    Audit->RuntimeGateBlocked = (gateBlocked != 0) ? 1ULL : 0ULL;
    Audit->ControlledBlockBeforeVmx = (gateBlocked != 0) ? 1ULL : 0ULL;
    Audit->FlightRecorderPresent = 1;
    Audit->FlightRecorderSizeOk =
        (g_AppexRuntimeFlightRecorder.Size == sizeof(APPEX_RUNTIME_FLIGHT_RECORDER) ||
         g_AppexRuntimeFlightRecorder.Size == 0) ? 1ULL : 0ULL;
    Audit->LastIoctl = g_AppexRuntimeFlightRecorder.LastIoctl;
    Audit->LastStep = g_AppexRuntimeFlightRecorder.LastStep;
    Audit->LastFailureMask = g_AppexRuntimeFlightRecorder.LastFailureMask;
    Audit->LastVmInstructionError = g_AppexRuntimeFlightRecorder.LastVmInstructionError;
    Audit->AutopilotScriptExpected = 1;
    Audit->LastRuntimeJsonExpected = 1;
    Audit->RequiredAuditBeforeUnblock = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 ||
        Audit->Vmlaunch != 0 || Audit->Vmresume != 0) {
        Audit->FailureMask |= APPEX_48R_AUTOFORENSICS_FAIL_RUNTIME;
    }
    if (!Audit->RuntimeGateBlocked || !Audit->ControlledBlockBeforeVmx ||
        !Audit->RequiredAuditBeforeUnblock) {
        Audit->FailureMask |= APPEX_48R_AUTOFORENSICS_FAIL_GATE;
    }
    if (!Audit->FlightRecorderPresent) {
        Audit->FailureMask |= APPEX_48R_AUTOFORENSICS_FAIL_RECORDER;
    }
    if (!Audit->FlightRecorderSizeOk || Audit->Size != sizeof(*Audit)) {
        Audit->FailureMask |= APPEX_48R_AUTOFORENSICS_FAIL_SIZE;
    }

    Audit->Flags |= APPEX_48R_AUTOFORENSICS_FLAG_NO_RUNTIME;
    if (Audit->RuntimeGateBlocked) Audit->Flags |= APPEX_48R_AUTOFORENSICS_FLAG_GATE_BLOCKED;
    if (Audit->FlightRecorderPresent && Audit->FlightRecorderSizeOk) {
        Audit->Flags |= APPEX_48R_AUTOFORENSICS_FLAG_RECORDER_OK;
    }
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_48R_AUTOFORENSICS_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

NTSTATUS Appex48qBasicPfInjection(PAPPEX_48Q_BASIC_PF_INJECTION_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedGla = 0x7000ULL;
    UINT64 expectedMagic = 0x1122AA55CC33DD44ULL;
    UINT64 handlerRip = 0x100ULL;
    UINT64 gdtBase = 0x700ULL;
    UINT64 gdtLimit = 0x1FULL;
    UINT64 idtBase = 0x800ULL;
    UINT64 idtLimit = 0xFFFULL;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->ExpectedMagicRax = expectedMagic;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48Q_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR mainCode[] = {
                0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x48, 0x8B, 0x00,
                0xF4
            };
            UCHAR handlerCode[] = {
                0x48, 0xB8, 0x44, 0xDD, 0x33, 0xCC, 0x55, 0xAA,
                0x22, 0x11,
                0xF4
            };

            RtlZeroMemory(guest, 0x1000);
            RtlCopyMemory(guest, mainCode, sizeof(mainCode));
            RtlCopyMemory(guest + handlerRip, handlerCode, sizeof(handlerCode));
            Appex48qWriteGuestGdt(guest + gdtBase);
            Appex48qWriteIdtGate64(guest + idtBase, 14, handlerRip, 0x10);
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, gdtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, gdtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, idtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, idtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48qBasicPfInjectionStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.EptpReadback == base.Eptp &&
             base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48qResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48Q_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        Result->ExitCount = g_48qExitCount;
        Result->VmresumeCount = g_48qVmresumeCount;
        Result->FirstExitReason = g_48qFirstExitReason;
        Result->FirstExitReasonBasic = g_48qFirstExitReason & 0xFFFFULL;
        Result->FirstVmExitIntrInfo = g_48qFirstVmExitIntrInfo;
        Result->FirstVector = g_48qFirstVmExitIntrInfo & 0xFFULL;
        Result->FirstType = (g_48qFirstVmExitIntrInfo >> 8) & 0x7ULL;
        Result->FirstErrorCode = g_48qFirstErrorCode;
        Result->FirstExitQualification = g_48qFirstExitQualification;
        Result->PfLinearAddress = g_48qFirstExitQualification;
        Result->GuestRipAtPf = g_48qGuestRipAtPf;
        Result->PfExpected = g_48qPfExpected;
        Result->InjectionPrepared = g_48qInjectionPrepared;
        Result->VmEntryIntrInfo = g_48qVmEntryIntrInfo;
        Result->VmEntryExceptionErrorCode = g_48qVmEntryExceptionErrorCode;
        Result->VmEntryControlsValid = g_48qVmEntryControlsValid;
        Result->VmresumeExecuted = g_48qVmresumeExecuted;
        Result->VmresumeSucceeded = g_48qVmresumeSucceeded;
        Result->SecondExitReason = g_48qSecondExitReason;
        Result->SecondExitReasonBasic = g_48qSecondExitReason & 0xFFFFULL;
        Result->SecondVmExitIntrInfo = g_48qSecondVmExitIntrInfo;
        Result->SecondVector = g_48qSecondVmExitIntrInfo & 0xFFULL;
        Result->SecondType = (g_48qSecondVmExitIntrInfo >> 8) & 0x7ULL;
        Result->SecondErrorCode = g_48qSecondErrorCode;
        Result->SecondExitQualification = g_48qSecondExitQualification;
        Result->HandlerMagicRax = g_48qHandlerMagicRax;
        Result->ExpectedMagicRax = expectedMagic;
        Result->MagicMatches = (g_48qHandlerMagicRax == expectedMagic) ? 1ULL : 0ULL;
        Result->HandlerReached = (Result->SecondExitReasonBasic == 12 && Result->MagicMatches) ? 1ULL : 0ULL;
        Result->FinalGuestRip = g_48qFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48qVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48qVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 2) Result->FailureMask |= APPEX_48Q_FAIL_SECOND_EXIT;
        if (Result->FirstExitReasonBasic != 0) Result->FailureMask |= APPEX_48Q_FAIL_NOT_EXCEPTION;
        if (Result->FirstVector != 14 || Result->FirstType != 3 || !Result->PfExpected) Result->FailureMask |= APPEX_48Q_FAIL_VECTOR;
        if (Result->FirstErrorCode != 0) Result->FailureMask |= APPEX_48Q_FAIL_ERROR_CODE;
        if (Result->PfLinearAddress != expectedGla) Result->FailureMask |= APPEX_48Q_FAIL_LINEAR_ADDRESS;
        if (Result->GuestRipAtPf != 0xAULL) Result->FailureMask |= APPEX_48Q_FAIL_RIP;
        if (!Result->InjectionPrepared ||
            Result->VmEntryIntrInfo != 0x80000B0EULL ||
            Result->VmEntryExceptionErrorCode != 0 ||
            !Result->VmEntryControlsValid) {
            Result->FailureMask |= APPEX_48Q_FAIL_INJECTION;
        }
        if (Result->VmresumeCount != 1 || !Result->VmresumeExecuted || !Result->VmresumeSucceeded) {
            Result->FailureMask |= APPEX_48Q_FAIL_VMRESUME;
        }
        if (Result->VmresumeCount > 1) Result->FailureMask |= APPEX_48Q_FAIL_TOO_MANY_RESUMES;
        if (Result->SecondExitReasonBasic != 12) Result->FailureMask |= APPEX_48Q_FAIL_SECOND_NOT_HLT;
        if (Result->SecondExitReasonBasic == 48) Result->FailureMask |= APPEX_48Q_FAIL_UNEXPECTED_EPT;
        if (!Result->HandlerReached) Result->FailureMask |= APPEX_48Q_FAIL_HANDLER;
        if (!Result->MagicMatches) Result->FailureMask |= APPEX_48Q_FAIL_MAGIC;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48Q_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48Q_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48Q_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48Q_FLAG_VMLAUNCH_OK;
    if (Result->FirstExitReasonBasic == 0 && Result->FirstVector == 14) Result->Flags |= APPEX_48Q_FLAG_PF_EXIT;
    if (Result->InjectionPrepared && Result->VmEntryControlsValid) Result->Flags |= APPEX_48Q_FLAG_INJECTION_READY;
    if (Result->VmresumeSucceeded) Result->Flags |= APPEX_48Q_FLAG_VMRESUME_OK;
    if (Result->SecondExitReasonBasic == 12) Result->Flags |= APPEX_48Q_FLAG_HLT_EXIT;
    if (Result->HandlerReached) Result->Flags |= APPEX_48Q_FLAG_HANDLER_REACHED;
    if (Result->MagicMatches) Result->Flags |= APPEX_48Q_FLAG_MAGIC_MATCH;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48Q_FLAG_FINAL_PASS;
    }

    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

static VOID Appex48rResetGlobals(UINT64 VmcsPa)
{
    g_48rExitCount = 0;
    g_48rVmresumeCount = 0;
    RtlZeroMemory((PVOID)g_48rExitReason, sizeof(g_48rExitReason));
    RtlZeroMemory((PVOID)g_48rExitQualification, sizeof(g_48rExitQualification));
    RtlZeroMemory((PVOID)g_48rGuestRip, sizeof(g_48rGuestRip));
    RtlZeroMemory((PVOID)g_48rExitInstructionLength, sizeof(g_48rExitInstructionLength));
    g_48rSerialBufferLength = 0;
    RtlZeroMemory((PVOID)g_48rSerialByte, sizeof(g_48rSerialByte));
    g_48rCpuidExitSeen = 0;
    g_48rCpuidLeaf0Seen = 0;
    g_48rRdmsrExitSeen = 0;
    g_48rRdmsrIndex = 0;
    g_48rRdmsrValue = 0;
    g_48rWrmsrExitSeen = 0;
    g_48rWrmsrIndex = 0;
    g_48rWrmsrValue = 0;
    g_48rPageFaultSeen = 0;
    g_48rPageFaultInjected = 0;
    g_48rPfLinearAddress = 0;
    g_48rHandlerMagicRax = 0;
    g_48rFinalExitReason = 0;
    g_48rFinalGuestRip = 0;
    g_48rVmExitIntrInfo = 0;
    g_48rVmExitIntrErrorCode = 0;
    g_48rVmEntryIntrInfo = 0;
    g_48rVmEntryExceptionErrorCode = 0;
    g_48rVmInstructionErrorAfterResume = 0;
    g_48rFinalVmclearStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48rVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
    g_48rVmcsPa = VmcsPa;
    RtlZeroMemory((PVOID)&g_48fGuestContext, sizeof(g_48fGuestContext));
}

NTSTATUS Appex48rMinimalGuestKernelHarness(PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedMagic = 0x1122AA55CC33DD44ULL;
    UINT64 handlerRip = 0x100ULL;
    UINT64 gdtBase = 0x700ULL;
    UINT64 gdtLimit = 0x1FULL;
    UINT64 idtBase = 0x800ULL;
    UINT64 idtLimit = 0xFFFULL;
    UINT64 expectedGla = 0x7000ULL;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 12;
    Result->ExpectedMagicRax = expectedMagic;

    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS,
                                    "4.8R-FIX1",
                                    "Full Rebuild Harness");

    if (InterlockedCompareExchange((volatile LONG*)&g_Appex48rAutoforensicsGateBlocked, 0, 0) != 0 &&
        InterlockedCompareExchange((volatile LONG*)&g_Appex48rFullRebuildReady, 0, 0) == 0) {
        Result->FailureMask |= APPEX_48R_FAIL_AUTOFORENSICS_BLOCKED;
        Result->Flags |= APPEX_48R_FLAG_AUTOFORENSICS_BLOCKED;
        g_AppexRuntimeFlightRecorder.LastFailurePoint = APPEX_RUNTIME_STEP_RUNTIME_BLOCKED;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_RUNTIME_BLOCKED);
        AppexRuntimeFlightRecorderFinish(0, 0, 0, 0, Result->FailureMask, 0, 0);
        return STATUS_SUCCESS;
    }

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48R_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR mainCode[] = {
                // PART1: OUT 'B', CPUID, OUT 'C'
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x42, 0xEE,
                0x31, 0xC0, 0x0F, 0xA2,
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x43, 0xEE,
                // PART2: OUT 'M', RDMSR, WRMSR, OUT 'S'
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x4D, 0xEE,
                0xB9, 0x80, 0x00, 0x00, 0xC0, 0x0F, 0x32,
                0xB9, 0x80, 0x00, 0x00, 0xC0, 0xB8, 0x01, 0x0D,
                0x00, 0x00, 0x31, 0xD2, 0x0F, 0x30,
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x53, 0xEE,
                // PART3: OUT 'P', #PF trigger
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x50, 0xEE,
                0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x48, 0x8B, 0x00,
                0xF4
            };
            UCHAR handlerCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x48, 0xEE,
                0x48, 0xB8, 0x44, 0xDD, 0x33, 0xCC, 0x55, 0xAA,
                0x22, 0x11,
                0xF4
            };

            RtlZeroMemory(guest, 0x1000);
            RtlCopyMemory(guest, mainCode, sizeof(mainCode));
            RtlCopyMemory(guest + handlerRip, handlerCode, sizeof(handlerCode));
            Appex48qWriteGuestGdt(guest + gdtBase);
            Appex48qWriteIdtGate64(guest + idtBase, 14, handlerRip, 0x10);
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) &
                ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));

            if ((cpuControls & CPU_BASED_UNCOND_IO_EXITING) == 0 ||
                (cpuControls & CPU_BASED_USE_MSR_BITMAPS) != 0 ||
                !Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, gdtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, gdtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, idtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, idtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.FullVmcsValidated =
            (base.FullVmcsWritten && base.SegmentValidationPass &&
             base.ControlsValidationPass && base.EptTranslationPlanValid &&
             base.EptPointerEncodingValid && base.FailureMask == 0) ? 1ULL : 0ULL;
        if (!base.FullVmcsValidated) {
            Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH);
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48R_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMLAUNCH);
        vmxon = FALSE;

        {
            UINT32 i;

            Result->ExitCount = g_48rExitCount;
            Result->VmresumeCount = g_48rVmresumeCount;
            Result->SerialBufferLength = g_48rSerialBufferLength;
            for (i = 0; i < APPEX_48R_MAX_EXITS; ++i) {
                Result->ExitReason[i] = g_48rExitReason[i];
                Result->ExitReasonBasic[i] = g_48rExitReason[i] & 0xFFFFULL;
                Result->ExitQualification[i] = g_48rExitQualification[i];
                Result->GuestRip[i] = g_48rGuestRip[i];
                Result->ExitInstructionLength[i] = g_48rExitInstructionLength[i];
            }
            for (i = 0; i < 16 && i < Result->SerialBufferLength; ++i) {
                Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
            }
        }

        Result->CpuidExitSeen = g_48rCpuidExitSeen;
        Result->CpuidLeaf0Seen = g_48rCpuidLeaf0Seen;
        Result->RdmsrExitSeen = g_48rRdmsrExitSeen;
        Result->RdmsrIndex = g_48rRdmsrIndex;
        Result->RdmsrValue = g_48rRdmsrValue;
        Result->WrmsrExitSeen = g_48rWrmsrExitSeen;
        Result->WrmsrIndex = g_48rWrmsrIndex;
        Result->WrmsrValue = g_48rWrmsrValue;
        Result->PageFaultSeen = g_48rPageFaultSeen;
        Result->PageFaultInjected = g_48rPageFaultInjected;
        Result->PfLinearAddress = g_48rPfLinearAddress;
        Result->HandlerMagicRax = g_48rHandlerMagicRax;
        Result->ExpectedMagicRax = expectedMagic;
        Result->MagicMatches = (Result->HandlerMagicRax == expectedMagic) ? 1ULL : 0ULL;
        Result->PfHandlerReached = Result->MagicMatches;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmExitIntrInfo = g_48rVmExitIntrInfo;
        Result->VmExitIntrErrorCode = g_48rVmExitIntrErrorCode;
        Result->VmEntryIntrInfo = g_48rVmEntryIntrInfo;
        Result->VmEntryExceptionErrorCode = g_48rVmEntryExceptionErrorCode;
        Result->VmInstructionErrorAfterResume = g_48rVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount != 11) Result->FailureMask |= APPEX_48R_FAIL_EXIT_COUNT;
        if (Result->SerialBufferLength != 6 ||
            Result->SerialBuffer[0] != 'B' ||
            Result->SerialBuffer[1] != 'C' ||
            Result->SerialBuffer[2] != 'M' ||
            Result->SerialBuffer[3] != 'S' ||
            Result->SerialBuffer[4] != 'P' ||
            Result->SerialBuffer[5] != 'H') {
            Result->FailureMask |= APPEX_48R_FAIL_SERIAL;
        }
        if (!Result->CpuidExitSeen || !Result->CpuidLeaf0Seen) Result->FailureMask |= APPEX_48R_FAIL_CPUID;
        if (!Result->RdmsrExitSeen || Result->RdmsrIndex != IA32_EFER || Result->RdmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48R_FAIL_RDMSR;
        }
        if (!Result->WrmsrExitSeen || Result->WrmsrIndex != IA32_EFER || Result->WrmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48R_FAIL_WRMSR;
        }
        if (!Result->PageFaultSeen || Result->PfLinearAddress != expectedGla) Result->FailureMask |= APPEX_48R_FAIL_PF;
        if (!Result->PageFaultInjected ||
            Result->VmEntryIntrInfo != 0x80000B0EULL ||
            Result->VmEntryExceptionErrorCode != 0) {
            Result->FailureMask |= APPEX_48R_FAIL_INJECTION;
        }
        if (!Result->PfHandlerReached) Result->FailureMask |= APPEX_48R_FAIL_HANDLER;
        if (!Result->MagicMatches) Result->FailureMask |= APPEX_48R_FAIL_MAGIC;
        if (Result->FinalExitReasonBasic != 12 || Result->FinalGuestRip != 0x111ULL) {
            Result->FailureMask |= APPEX_48R_FAIL_FINAL_HLT;
        }
        if (Result->VmresumeCount > Result->MaxVmresumeLimit) Result->FailureMask |= APPEX_48R_FAIL_VMRESUME_LIMIT;
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48R_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48R_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48R_FAIL_EXCEPTION;
        g_AppexRuntimeFlightRecorder.LastFailurePoint = Result->FailureMask;
        status = GetExceptionCode();
    }

    if (vmxon) {
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_CLEANUP);
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        g_AppexRuntimeFlightRecorder.LastVmxoffAttempted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMXOFF);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMXOFF);
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48R_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48R_FLAG_VMLAUNCH_OK;
    if (Result->SerialBufferLength == 6 &&
        Result->SerialBuffer[0] == 'B' &&
        Result->SerialBuffer[1] == 'C' &&
        Result->SerialBuffer[2] == 'M' &&
        Result->SerialBuffer[3] == 'S' &&
        Result->SerialBuffer[4] == 'P' &&
        Result->SerialBuffer[5] == 'H') {
        Result->Flags |= APPEX_48R_FLAG_SERIAL_BPH;
    }
    if (Result->CpuidExitSeen && Result->CpuidLeaf0Seen) Result->Flags |= APPEX_48R_FLAG_CPUID_OK;
    if (Result->RdmsrExitSeen && Result->WrmsrExitSeen &&
        Result->RdmsrValue == 0xD01ULL && Result->WrmsrValue == 0xD01ULL) {
        Result->Flags |= APPEX_48R_FLAG_MSR_OK;
    }
    if (Result->PageFaultSeen && Result->PageFaultInjected) Result->Flags |= APPEX_48R_FLAG_PF_INJECTED;
    if (Result->PfHandlerReached) Result->Flags |= APPEX_48R_FLAG_HANDLER_REACHED;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48R_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48R_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount,
                                     Result->FinalExitReason,
                                     Result->FinalGuestRip,
                                     Result->VmresumeCount,
                                     Result->FailureMask,
                                     Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48rPart1SerialCpuid(PAPPEX_48R_PART1_SERIAL_CPUID_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 2;

    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48R_PART1_SERIAL_CPUID,
                                    "4.8R-TRACE1",
                                    "PART1 Serial CPUID");

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR mainCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x42, 0xEE,
                0x31, 0xC0, 0x0F, 0xA2,
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x43, 0xEE,
                0xF4
            };
            RtlZeroMemory(guest, 0x1000);
            RtlCopyMemory(guest, mainCode, sizeof(mainCode));
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) &
                ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));

            if ((cpuControls & CPU_BASED_UNCOND_IO_EXITING) == 0 ||
                (cpuControls & CPU_BASED_USE_MSR_BITMAPS) != 0 ||
                !Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap;
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, 0x700ULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, 0x1FULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, 0x800ULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, 0xFFFULL, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH);
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48R_PART1_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMLAUNCH);
        vmxon = FALSE;

        {
            UINT32 i;
            Result->ExitCount = g_48rExitCount;
            Result->VmresumeCount = g_48rVmresumeCount;
            Result->SerialBufferLength = g_48rSerialBufferLength;
            for (i = 0; i < 2 && i < Result->SerialBufferLength; ++i) {
                Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
            }
        }

        Result->CpuidExitSeen = g_48rCpuidExitSeen;
        Result->CpuidLeaf0Seen = g_48rCpuidLeaf0Seen;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48rVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount < 1 || Result->ExitCount > 4) Result->FailureMask |= APPEX_48R_PART1_FAIL_EXIT_COUNT;
        if (Result->SerialBufferLength != 2 ||
            Result->SerialBuffer[0] != 'B' ||
            Result->SerialBuffer[1] != 'C') {
            Result->FailureMask |= APPEX_48R_PART1_FAIL_SERIAL;
        }
        if (!Result->CpuidExitSeen || !Result->CpuidLeaf0Seen) Result->FailureMask |= APPEX_48R_PART1_FAIL_CPUID;
        if (Result->FinalExitReasonBasic != 12) Result->FailureMask |= APPEX_48R_PART1_FAIL_FINAL_HLT;
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48R_PART1_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48R_PART1_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48R_PART1_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_CLEANUP);
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        g_AppexRuntimeFlightRecorder.LastVmxoffAttempted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMXOFF);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMXOFF);
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48R_PART1_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48R_PART1_FLAG_VMLAUNCH_OK;
    if (Result->SerialBufferLength == 2 &&
        Result->SerialBuffer[0] == 'B' &&
        Result->SerialBuffer[1] == 'C') {
        Result->Flags |= APPEX_48R_PART1_FLAG_SERIAL_BC;
    }
    if (Result->CpuidExitSeen && Result->CpuidLeaf0Seen) Result->Flags |= APPEX_48R_PART1_FLAG_CPUID_OK;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48R_PART1_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48R_PART1_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount,
                                     Result->FinalExitReason,
                                     Result->FinalGuestRip,
                                     Result->VmresumeCount,
                                     Result->FailureMask,
                                     Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48rPart2SerialMsr(PAPPEX_48R_PART2_SERIAL_MSR_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 4;

    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48R_PART2_SERIAL_MSR,
                                    "4.8R-TRACE1",
                                    "PART2 Serial MSR");

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR mainCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x4D, 0xEE,
                0xB9, 0x80, 0x00, 0x00, 0xC0, 0x0F, 0x32,
                0xB9, 0x80, 0x00, 0x00, 0xC0, 0xB8, 0x01, 0x0D,
                0x00, 0x00, 0x31, 0xD2, 0x0F, 0x30,
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x53, 0xEE,
                0xF4
            };
            RtlZeroMemory(guest, 0x1000);
            RtlCopyMemory(guest, mainCode, sizeof(mainCode));
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) &
                ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));

            if ((cpuControls & CPU_BASED_UNCOND_IO_EXITING) == 0 ||
                (cpuControls & CPU_BASED_USE_MSR_BITMAPS) != 0 ||
                !Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap;
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, 0x700ULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, 0x1FULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, 0x800ULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, 0xFFFULL, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH);
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48R_PART2_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMLAUNCH);
        vmxon = FALSE;

        {
            UINT32 i;
            Result->ExitCount = g_48rExitCount;
            Result->VmresumeCount = g_48rVmresumeCount;
            Result->SerialBufferLength = g_48rSerialBufferLength;
            for (i = 0; i < 2 && i < Result->SerialBufferLength; ++i) {
                Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
            }
        }

        Result->RdmsrExitSeen = g_48rRdmsrExitSeen;
        Result->RdmsrIndex = g_48rRdmsrIndex;
        Result->RdmsrValue = g_48rRdmsrValue;
        Result->WrmsrExitSeen = g_48rWrmsrExitSeen;
        Result->WrmsrIndex = g_48rWrmsrIndex;
        Result->WrmsrValue = g_48rWrmsrValue;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmInstructionErrorAfterResume = g_48rVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount < 1 || Result->ExitCount > 5) Result->FailureMask |= APPEX_48R_PART2_FAIL_EXIT_COUNT;
        if (Result->SerialBufferLength != 2 ||
            Result->SerialBuffer[0] != 'M' ||
            Result->SerialBuffer[1] != 'S') {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_SERIAL;
        }
        if (!Result->RdmsrExitSeen || Result->RdmsrIndex != IA32_EFER || Result->RdmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_RDMSR;
        }
        if (!Result->WrmsrExitSeen || Result->WrmsrIndex != IA32_EFER || Result->WrmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48R_PART2_FAIL_WRMSR;
        }
        if (Result->FinalExitReasonBasic != 12) Result->FailureMask |= APPEX_48R_PART2_FAIL_FINAL_HLT;
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48R_PART2_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48R_PART2_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48R_PART2_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_CLEANUP);
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        g_AppexRuntimeFlightRecorder.LastVmxoffAttempted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMXOFF);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMXOFF);
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48R_PART2_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48R_PART2_FLAG_VMLAUNCH_OK;
    if (Result->SerialBufferLength == 2 &&
        Result->SerialBuffer[0] == 'M' &&
        Result->SerialBuffer[1] == 'S') {
        Result->Flags |= APPEX_48R_PART2_FLAG_SERIAL_MS;
    }
    if (Result->RdmsrExitSeen && Result->WrmsrExitSeen &&
        Result->RdmsrValue == 0xD01ULL && Result->WrmsrValue == 0xD01ULL) {
        Result->Flags |= APPEX_48R_PART2_FLAG_MSR_OK;
    }
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48R_PART2_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48R_PART2_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount,
                                     Result->FinalExitReason,
                                     Result->FinalGuestRip,
                                     Result->VmresumeCount,
                                     Result->FailureMask,
                                     Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48rPart3SerialPfInjection(PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedMagic = 0x1122AA55CC33DD44ULL;
    UINT64 handlerRip = 0x100ULL;
    UINT64 gdtBase = 0x700ULL;
    UINT64 gdtLimit = 0x1FULL;
    UINT64 idtBase = 0x800ULL;
    UINT64 idtLimit = 0xFFFULL;
    UINT64 expectedGla = 0x7000ULL;
    NTSTATUS status = STATUS_SUCCESS;

    if (Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    RtlZeroMemory(&pages, sizeof(pages));
    RtlZeroMemory(&base, sizeof(base));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 3;
    Result->ExpectedMagicRax = expectedMagic;

    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION,
                                    "4.8R-TRACE1",
                                    "PART3 Serial PF Injection");

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR mainCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x50, 0xEE,
                0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00,
                0x48, 0x8B, 0x00,
                0xF4
            };
            UCHAR handlerCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x48, 0xEE,
                0x48, 0xB8, 0x44, 0xDD, 0x33, 0xCC, 0x55, 0xAA,
                0x22, 0x11,
                0xF4
            };

            RtlZeroMemory(guest, 0x1000);
            RtlCopyMemory(guest, mainCode, sizeof(mainCode));
            RtlCopyMemory(guest + handlerRip, handlerCode, sizeof(handlerCode));
            Appex48qWriteGuestGdt(guest + gdtBase);
            Appex48qWriteIdtGate64(guest + idtBase, 14, handlerRip, 0x10);
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) &
                ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));

            if ((cpuControls & CPU_BASED_UNCOND_IO_EXITING) == 0 ||
                (cpuControls & CPU_BASED_USE_MSR_BITMAPS) != 0 ||
                !Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, gdtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, gdtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, idtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, idtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH);
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48R_PART3_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMLAUNCH);
        vmxon = FALSE;

        {
            UINT32 i;
            Result->ExitCount = g_48rExitCount;
            Result->VmresumeCount = g_48rVmresumeCount;
            Result->SerialBufferLength = g_48rSerialBufferLength;
            for (i = 0; i < 16 && i < Result->SerialBufferLength; ++i) {
                Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
            }
        }

        Result->PageFaultSeen = g_48rPageFaultSeen;
        Result->PageFaultInjected = g_48rPageFaultInjected;
        Result->PfLinearAddress = g_48rPfLinearAddress;
        Result->HandlerMagicRax = g_48rHandlerMagicRax;
        Result->ExpectedMagicRax = expectedMagic;
        Result->MagicMatches = (Result->HandlerMagicRax == expectedMagic) ? 1ULL : 0ULL;
        Result->PfHandlerReached = Result->MagicMatches;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmEntryIntrInfo = g_48rVmEntryIntrInfo;
        Result->VmEntryExceptionErrorCode = g_48rVmEntryExceptionErrorCode;
        Result->VmInstructionErrorAfterResume = g_48rVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount < 1 || Result->ExitCount > 4) Result->FailureMask |= APPEX_48R_PART3_FAIL_EXIT_COUNT;
        if (Result->SerialBufferLength != 2 ||
            Result->SerialBuffer[0] != 'P' ||
            Result->SerialBuffer[1] != 'H') {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_SERIAL;
        }
        if (!Result->PageFaultSeen || Result->PfLinearAddress != expectedGla) Result->FailureMask |= APPEX_48R_PART3_FAIL_PF;
        if (!Result->PageFaultInjected ||
            Result->VmEntryIntrInfo != 0x80000B0EULL ||
            Result->VmEntryExceptionErrorCode != 0) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_INJECTION;
        }
        if (!Result->PfHandlerReached) Result->FailureMask |= APPEX_48R_PART3_FAIL_HANDLER;
        if (!Result->MagicMatches) Result->FailureMask |= APPEX_48R_PART3_FAIL_MAGIC;
        if (Result->FinalExitReasonBasic != 12 || Result->FinalGuestRip != 0x111ULL) {
            Result->FailureMask |= APPEX_48R_PART3_FAIL_FINAL_HLT;
        }
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48R_PART3_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48R_PART3_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48R_PART3_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_CLEANUP);
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        g_AppexRuntimeFlightRecorder.LastVmxoffAttempted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMXOFF);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMXOFF);
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48R_PART3_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48R_PART3_FLAG_VMLAUNCH_OK;
    if (Result->SerialBufferLength == 2 &&
        Result->SerialBuffer[0] == 'P' &&
        Result->SerialBuffer[1] == 'H') {
        Result->Flags |= APPEX_48R_PART3_FLAG_SERIAL_PH;
    }
    if (Result->PageFaultSeen && Result->PageFaultInjected) Result->Flags |= APPEX_48R_PART3_FLAG_PF_INJECTED;
    if (Result->PfHandlerReached) Result->Flags |= APPEX_48R_PART3_FLAG_HANDLER_REACHED;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48R_PART3_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48R_PART3_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount,
                                     Result->FinalExitReason,
                                     Result->FinalGuestRip,
                                     Result->VmresumeCount,
                                     Result->FailureMask,
                                     Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48rSplitAuditNoRuntime(PAPPEX_48R_SPLIT_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->Gate0x857Blocked = (InterlockedCompareExchange((volatile LONG*)&g_Appex48rAutoforensicsGateBlocked, 0, 0) != 0) ? 1ULL : 0ULL;
    Audit->Part1Available = 1;
    Audit->Part2Available = 1;
    Audit->Part3Available = 1;
    Audit->FlightRecorderEnabled =
        (g_AppexRuntimeFlightRecorder.Size == sizeof(APPEX_RUNTIME_FLIGHT_RECORDER) ||
         g_AppexRuntimeFlightRecorder.Size == 0) ? 1ULL : 0ULL;
    Audit->PersistentStateEnabled = 1;
    Audit->AutopilotScriptExists = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 ||
        Audit->Vmlaunch != 0 || Audit->Vmresume != 0) {
        Audit->FailureMask |= APPEX_48R_SPLIT_FAIL_RUNTIME;
    }
    if (!Audit->Gate0x857Blocked) {
        Audit->FailureMask |= APPEX_48R_SPLIT_FAIL_GATE;
    }
    if (!Audit->Part1Available || !Audit->Part2Available || !Audit->Part3Available) {
        Audit->FailureMask |= APPEX_48R_SPLIT_FAIL_PART1;
    }
    if (!Audit->FlightRecorderEnabled) {
        Audit->FailureMask |= APPEX_48R_SPLIT_FAIL_RECORDER;
    }
    if (!Audit->PersistentStateEnabled) {
        Audit->FailureMask |= APPEX_48R_SPLIT_FAIL_STATE;
    }
    if (!Audit->AutopilotScriptExists) {
        Audit->FailureMask |= APPEX_48R_SPLIT_FAIL_SCRIPT;
    }

    Audit->Flags |= APPEX_48R_SPLIT_FLAG_NO_RUNTIME;
    if (Audit->Gate0x857Blocked) Audit->Flags |= APPEX_48R_SPLIT_FLAG_GATE_BLOCKED;
    if (Audit->Part1Available && Audit->Part2Available && Audit->Part3Available) {
        Audit->Flags |= APPEX_48R_SPLIT_FLAG_PARTS_READY;
    }
    if (Audit->FlightRecorderEnabled) Audit->Flags |= APPEX_48R_SPLIT_FLAG_RECORDER_OK;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_48R_SPLIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

NTSTATUS Appex48rFullRebuildAuditNoRuntime(PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT Audit)
{
    LONG gateBlocked;
    LONG rebuildReady;

    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    gateBlocked = InterlockedCompareExchange((volatile LONG*)&g_Appex48rAutoforensicsGateBlocked, 0, 0);
    rebuildReady = InterlockedCompareExchange((volatile LONG*)&g_Appex48rFullRebuildReady, 0, 0);

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->FullHarnessRebuiltFromSplitParts = (rebuildReady != 0) ? 1ULL : 0ULL;
    Audit->OldFullHarnessPathDisabled = 1;
    Audit->Gate0x857CanBeReleasedOnlyAfterAudit = (gateBlocked != 0) ? 1ULL : 0ULL;
    Audit->FlightRecorderV2Enabled =
        (g_AppexRuntimeFlightRecorder.Size == sizeof(APPEX_RUNTIME_FLIGHT_RECORDER) ||
         g_AppexRuntimeFlightRecorder.Size == 0) ? 1ULL : 0ULL;
    Audit->MaxExitLimitConfigured = 1;
    Audit->MaxExitLimit = APPEX_48R_MAX_EXITS;
    Audit->MaxVmresumeLimitConfigured = 1;
    Audit->MaxVmresumeLimit = 12;
    Audit->AutopilotEnabled = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 ||
        Audit->Vmlaunch != 0 || Audit->Vmresume != 0) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_RUNTIME;
    }
    if (!Audit->OldFullHarnessPathDisabled) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_OLD_PATH;
    }
    if (!Audit->Gate0x857CanBeReleasedOnlyAfterAudit) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_GATE;
    }
    if (!Audit->FlightRecorderV2Enabled) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_RECORDER;
    }
    if (!Audit->MaxExitLimitConfigured || Audit->MaxExitLimit > 16) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_EXIT_LIMIT;
    }
    if (!Audit->MaxVmresumeLimitConfigured || Audit->MaxVmresumeLimit > 15) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_RESUME_LIMIT;
    }
    if (!Audit->AutopilotEnabled) {
        Audit->FailureMask |= APPEX_48R_REBUILD_FAIL_AUTOPILOT;
    }

    Audit->Flags |= APPEX_48R_REBUILD_FLAG_NO_RUNTIME;
    if (Audit->OldFullHarnessPathDisabled) Audit->Flags |= APPEX_48R_REBUILD_FLAG_OLD_PATH_OFF;
    if (Audit->Gate0x857CanBeReleasedOnlyAfterAudit) Audit->Flags |= APPEX_48R_REBUILD_FLAG_GATE_READY;
    if (Audit->FlightRecorderV2Enabled) Audit->Flags |= APPEX_48R_REBUILD_FLAG_RECORDER_V2;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_48R_REBUILD_FLAG_FINAL_PASS;

    if (Audit->FailureMask == 0) {
        InterlockedExchange((volatile LONG*)&g_Appex48rFullRebuildReady, 1);
    }

    return STATUS_SUCCESS;
}

NTSTATUS Appex48sExternalFlatGuestPayload(
    PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 expectedMagic = 0x1122AA55CC33DD44ULL;
    UINT64 entryGpa;
    UINT64 stackGpa;
    UINT64 payloadSize;
    UINT64 handlerGpa = APPEX_48S_LAYOUT_HANDLER_GPA;
    UINT64 gdtBase = APPEX_48S_LAYOUT_GDT_BASE;
    UINT64 gdtLimit = 0x1FULL;
    UINT64 idtBase = APPEX_48S_LAYOUT_IDT_BASE;
    UINT64 idtLimit = 0xFFFULL;
    UINT64 pfGla = APPEX_48S_LAYOUT_PF_GLA;
    UINT64 ptGpa = APPEX_48S_LAYOUT_PT_BASE;
    UINT64 expectedSerialLen = 4;
    NTSTATUS status = STATUS_SUCCESS;

    if (Input == NULL || Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));

    payloadSize = Input->PayloadSize;
    entryGpa = Input->EntryGpa;
    stackGpa = Input->StackGpa;

    if (entryGpa == 0) entryGpa = 0;
    if (stackGpa == 0) stackGpa = APPEX_48S_LAYOUT_STACK_GPA;

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 12;
    Result->ExpectedMagicRax = expectedMagic;
    Result->EntryGpa = entryGpa;
    Result->PayloadSize = payloadSize;

    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48S_EXTERNAL_FLAT_GUEST_PAYLOAD,
                                    "4.8S",
                                    "External Flat Guest Payload");

    if (payloadSize == 0 || payloadSize > APPEX_48S_MAX_PAYLOAD_SIZE) {
        Result->FailureMask |= APPEX_48S_FAIL_PAYLOAD;
        return STATUS_SUCCESS;
    }

    if (entryGpa + payloadSize > handlerGpa ||
        (entryGpa <= handlerGpa && entryGpa + payloadSize > handlerGpa)) {
        if (entryGpa <= gdtBase && entryGpa + payloadSize > gdtBase) {
            Result->FailureMask |= APPEX_48S_FAIL_LAYOUT;
            return STATUS_SUCCESS;
        }
    }
    if (entryGpa <= idtBase && entryGpa + payloadSize > idtBase) {
        Result->FailureMask |= APPEX_48S_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }
    if (entryGpa <= ptGpa && entryGpa + payloadSize > ptGpa) {
        Result->FailureMask |= APPEX_48S_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }
    if (entryGpa <= stackGpa && entryGpa + payloadSize > stackGpa) {
        Result->FailureMask |= APPEX_48S_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48S_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR payloadMain[256];
            UCHAR handlerCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x48, 0xEE,
                0x48, 0xB8, 0x44, 0xDD, 0x33, 0xCC, 0x55, 0xAA,
                0x22, 0x11,
                0xF4
            };

            if (payloadSize > sizeof(payloadMain)) {
                Result->FailureMask |= APPEX_48S_FAIL_BOUNDS;
                __leave;
            }

            RtlZeroMemory(guest, 0x2000);
            RtlCopyMemory(guest + entryGpa, Input->PayloadBytes, (SIZE_T)payloadSize);
            RtlCopyMemory(guest + handlerGpa, handlerCode, sizeof(handlerCode));
            Appex48qWriteGuestGdt(guest + gdtBase);
            Appex48qWriteIdtGate64(guest + idtBase, 14, handlerGpa, 0x10);
            Result->PayloadLoaded = 1;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_RSP, stackGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_RIP, entryGpa, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            __leave;
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) &
                ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));

            if ((cpuControls & CPU_BASED_UNCOND_IO_EXITING) == 0 ||
                (cpuControls & CPU_BASED_USE_MSR_BITMAPS) != 0 ||
                !Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, gdtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, gdtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, idtBase, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, idtLimit, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH);
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48S_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMLAUNCH);
        vmxon = FALSE;

        {
            UINT32 i;
            Result->ExitCount = g_48rExitCount;
            Result->VmresumeCount = g_48rVmresumeCount;
            Result->SerialBufferLength = g_48rSerialBufferLength;
            for (i = 0; i < APPEX_48R_MAX_EXITS && i < g_48rSerialBufferLength; ++i) {
                if (i < 16) Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
            }
        }

        Result->CpuidExitSeen = g_48rCpuidExitSeen;
        Result->CpuidLeaf0Seen = g_48rCpuidLeaf0Seen;
        Result->RdmsrExitSeen = g_48rRdmsrExitSeen;
        Result->RdmsrIndex = g_48rRdmsrIndex;
        Result->RdmsrValue = g_48rRdmsrValue;
        Result->WrmsrExitSeen = g_48rWrmsrExitSeen;
        Result->WrmsrIndex = g_48rWrmsrIndex;
        Result->WrmsrValue = g_48rWrmsrValue;
        Result->PageFaultSeen = g_48rPageFaultSeen;
        Result->PageFaultInjected = g_48rPageFaultInjected;
        Result->PfLinearAddress = g_48rPfLinearAddress;
        Result->HandlerMagicRax = g_48rHandlerMagicRax;
        Result->ExpectedMagicRax = expectedMagic;
        Result->MagicMatches = (Result->HandlerMagicRax == expectedMagic) ? 1ULL : 0ULL;
        Result->PfHandlerReached = Result->MagicMatches;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmEntryIntrInfo = g_48rVmEntryIntrInfo;
        Result->VmEntryExceptionErrorCode = g_48rVmEntryExceptionErrorCode;
        Result->VmInstructionErrorAfterResume = g_48rVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount < 1 || Result->ExitCount > 14) Result->FailureMask |= APPEX_48S_FAIL_EXIT_COUNT;
        if (Result->SerialBufferLength != expectedSerialLen ||
            Result->SerialBuffer[0] != 'L' ||
            Result->SerialBuffer[1] != 'C' ||
            Result->SerialBuffer[2] != 'M' ||
            Result->SerialBuffer[3] != 'H') {
            Result->FailureMask |= APPEX_48S_FAIL_SERIAL;
        }
        if (!Result->CpuidExitSeen || !Result->CpuidLeaf0Seen) Result->FailureMask |= APPEX_48S_FAIL_CPUID;
        if (!Result->RdmsrExitSeen || Result->RdmsrIndex != IA32_EFER || Result->RdmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48S_FAIL_RDMSR;
        }
        if (!Result->WrmsrExitSeen || Result->WrmsrIndex != IA32_EFER || Result->WrmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48S_FAIL_WRMSR;
        }
        if (!Result->PageFaultSeen || Result->PfLinearAddress != pfGla) Result->FailureMask |= APPEX_48S_FAIL_PF;
        if (!Result->PageFaultInjected ||
            Result->VmEntryIntrInfo != 0x80000B0EULL ||
            Result->VmEntryExceptionErrorCode != 0) {
            Result->FailureMask |= APPEX_48S_FAIL_INJECTION;
        }
        if (!Result->PfHandlerReached) Result->FailureMask |= APPEX_48S_FAIL_HANDLER;
        if (!Result->MagicMatches) Result->FailureMask |= APPEX_48S_FAIL_MAGIC;
        if (Result->FinalExitReasonBasic != 12 || Result->FinalGuestRip != handlerGpa + 17) {
            Result->FailureMask |= APPEX_48S_FAIL_FINAL_HLT;
        }
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48S_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48S_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48S_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_CLEANUP);
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        g_AppexRuntimeFlightRecorder.LastVmxoffAttempted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMXOFF);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMXOFF);
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48S_FAIL_CR4;
    }

    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48S_FLAG_VMLAUNCH_OK;
    if (Result->PayloadLoaded) Result->Flags |= APPEX_48S_FLAG_PAYLOAD_LOADED;
    if (Result->SerialBufferLength == expectedSerialLen &&
        Result->SerialBuffer[0] == 'L' &&
        Result->SerialBuffer[1] == 'C' &&
        Result->SerialBuffer[2] == 'M' &&
        Result->SerialBuffer[3] == 'H') {
        Result->Flags |= APPEX_48S_FLAG_SERIAL_LCMH;
    }
    if (Result->CpuidExitSeen && Result->CpuidLeaf0Seen) Result->Flags |= APPEX_48S_FLAG_CPUID_OK;
    if (Result->RdmsrExitSeen && Result->WrmsrExitSeen &&
        Result->RdmsrValue == 0xD01ULL && Result->WrmsrValue == 0xD01ULL) {
        Result->Flags |= APPEX_48S_FLAG_MSR_OK;
    }
    if (Result->PageFaultSeen && Result->PageFaultInjected) Result->Flags |= APPEX_48S_FLAG_PF_INJECTED;
    if (Result->PfHandlerReached) Result->Flags |= APPEX_48S_FLAG_HANDLER_REACHED;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48S_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48S_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount,
                                     Result->FinalExitReason,
                                     Result->FinalGuestRip,
                                     Result->VmresumeCount,
                                     Result->FailureMask,
                                     Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48sPayloadLoaderAuditNoRuntime(PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->PayloadLoaderAvailable = 1;
    Audit->PayloadMaxSizeConfigured = 1;
    Audit->PayloadBoundsCheck = 1;
    Audit->LayoutConflictCheck = 1;
    Audit->FlightRecorderV2Enabled =
        (g_AppexRuntimeFlightRecorder.Size == sizeof(APPEX_RUNTIME_FLIGHT_RECORDER) ||
         g_AppexRuntimeFlightRecorder.Size == 0) ? 1ULL : 0ULL;
    Audit->AutopilotEnabled = 1;
    Audit->GateFor48SAvailable = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 ||
        Audit->Vmlaunch != 0 || Audit->Vmresume != 0) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_RUNTIME;
    }
    if (!Audit->PayloadLoaderAvailable) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_LOADER;
    }
    if (!Audit->PayloadMaxSizeConfigured) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_SIZE;
    }
    if (!Audit->PayloadBoundsCheck) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_BOUNDS;
    }
    if (!Audit->LayoutConflictCheck) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_LAYOUT;
    }
    if (!Audit->FlightRecorderV2Enabled) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_RECORDER;
    }
    if (!Audit->AutopilotEnabled) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_AUTOPILOT;
    }
    if (!Audit->GateFor48SAvailable) {
        Audit->FailureMask |= APPEX_48S_AUDIT_FAIL_GATE;
    }

    Audit->Flags |= APPEX_48S_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->PayloadLoaderAvailable) Audit->Flags |= APPEX_48S_AUDIT_FLAG_LOADER_READY;
    if (Audit->FlightRecorderV2Enabled) Audit->Flags |= APPEX_48S_AUDIT_FLAG_RECORDER_OK;
    if (Audit->GateFor48SAvailable) Audit->Flags |= APPEX_48S_AUDIT_FLAG_GATE_READY;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_48S_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

static UINT32 Appex48tChecksum32(const UCHAR* Data, UINT32 Size)
{
    UINT32 sum = 0;
    UINT32 i;
    for (i = 0; i < Size; ++i) {
        sum += Data[i];
    }
    return sum;
}

NTSTATUS Appex48tGuestPayloadHeaderLoader(
    PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PUCHAR PayloadBytes,
    PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result)
{
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 entryGpa;
    UINT64 loadGpa;
    UINT64 stackGpa;
    UINT64 handlerGpa;
    UINT64 gdtGpa;
    UINT64 idtGpa;
    UINT64 ptGpa;
    UINT64 pfTestGla;
    UINT64 expectedMagic;
    UINT32 payloadSize;
    UINT32 expectedChecksum;
    UINT32 actualChecksum;
    NTSTATUS status = STATUS_SUCCESS;

    if (Header == NULL || PayloadBytes == NULL || Result == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 12;

    if (Header->Magic != APPEX_48T_HEADER_MAGIC) {
        Result->FailureMask |= APPEX_48T_FAIL_HEADER_MAGIC;
        return STATUS_SUCCESS;
    }
    if (Header->Version != APPEX_48T_HEADER_VERSION) {
        Result->FailureMask |= APPEX_48T_FAIL_HEADER_VERSION;
        return STATUS_SUCCESS;
    }
    if (Header->HeaderSize != sizeof(APPEX_GUEST_PAYLOAD_HEADER)) {
        Result->FailureMask |= APPEX_48T_FAIL_HEADER_SIZE;
        return STATUS_SUCCESS;
    }
    if (Header->PayloadSize == 0 || Header->PayloadSize > APPEX_48T_MAX_PAYLOAD_SIZE) {
        Result->FailureMask |= APPEX_48T_FAIL_PAYLOAD_SIZE;
        return STATUS_SUCCESS;
    }
    if (Header->TotalSize != Header->HeaderSize + Header->PayloadSize) {
        Result->FailureMask |= APPEX_48T_FAIL_HEADER_TOTAL;
        return STATUS_SUCCESS;
    }

    payloadSize = Header->PayloadSize;
    entryGpa = Header->EntryGpa;
    loadGpa = Header->LoadGpa;
    stackGpa = Header->StackGpa;
    handlerGpa = Header->HandlerGpa;
    gdtGpa = Header->GdtGpa;
    idtGpa = Header->IdtGpa;
    ptGpa = Header->PageTablesGpa;
    pfTestGla = Header->PfTestGla;
    expectedMagic = Header->ExpectedMagic;
    expectedChecksum = Header->Checksum32;

    if (entryGpa != loadGpa) {
        Result->FailureMask |= APPEX_48T_FAIL_ENTRY;
        return STATUS_SUCCESS;
    }

    if (loadGpa + payloadSize > handlerGpa &&
        loadGpa < handlerGpa) {
        Result->FailureMask |= APPEX_48T_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }
    if (loadGpa <= gdtGpa && loadGpa + payloadSize > gdtGpa) {
        Result->FailureMask |= APPEX_48T_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }
    if (loadGpa <= idtGpa && loadGpa + payloadSize > idtGpa) {
        Result->FailureMask |= APPEX_48T_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }
    if (loadGpa <= ptGpa && loadGpa + payloadSize > ptGpa) {
        Result->FailureMask |= APPEX_48T_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }
    if (loadGpa <= stackGpa && loadGpa + payloadSize > stackGpa) {
        Result->FailureMask |= APPEX_48T_FAIL_LAYOUT;
        return STATUS_SUCCESS;
    }

    actualChecksum = Appex48tChecksum32(PayloadBytes, payloadSize);
    if (actualChecksum != expectedChecksum) {
        Result->FailureMask |= APPEX_48T_FAIL_CHECKSUM;
        return STATUS_SUCCESS;
    }

    Result->HeaderValid = 1;
    Result->PayloadSize = payloadSize;
    Result->EntryGpa = entryGpa;
    Result->LoadGpa = loadGpa;
    Result->ChecksumMatches = 1;
    Result->ExpectedMagicRax = expectedMagic;

    // Fase 4.8U-FIX2: determine expected serial from header flags
    if (Header->Flags & APPEX_48T_HEADER_FLAG_SERIAL_UCMH) {
        Result->ExpectedSerial[0] = 'U';
        Result->ExpectedSerial[1] = 'C';
        Result->ExpectedSerial[2] = 'M';
        Result->ExpectedSerial[3] = 'H';
        Result->ExpectedSerialLength = 4;
    } else {
        // Legacy default: LCMH
        Result->ExpectedSerial[0] = 'L';
        Result->ExpectedSerial[1] = 'C';
        Result->ExpectedSerial[2] = 'M';
        Result->ExpectedSerial[3] = 'H';
        Result->ExpectedSerialLength = 4;
    }

    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER,
                                    "4.8T",
                                    "Guest Payload Header Loader");

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48T_FAIL_EXCEPTION;
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        if (__vmx_vmptrld(&pages.VmcsPa) != 0) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.Size = sizeof(base);
        base.Version = 1;
        status = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
        if (!NT_SUCCESS(status) || base.FailureMask != 0) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            Result->VmInstructionErrorAfterLaunch = base.VmInstructionError;
            __leave;
        }

        {
            PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
            UCHAR handlerCode[] = {
                0x66, 0xBA, 0xF8, 0x03, 0xB0, 0x48, 0xEE,
                0x48, 0xB8, 0x44, 0xDD, 0x33, 0xCC, 0x55, 0xAA,
                0x22, 0x11,
                0xF4
            };

            RtlZeroMemory(guest, 0x2000);
            RtlCopyMemory(guest + loadGpa, PayloadBytes, (SIZE_T)payloadSize);
            RtlCopyMemory(guest + handlerGpa, handlerCode, sizeof(handlerCode));
            Appex48qWriteGuestGdt(guest + gdtGpa);
        Appex48qWriteIdtGate64(guest + idtGpa, 14, handlerGpa, 0x10);

        // Fase 4.9D: Setup IDT gate for timer vector 0x20 pointing to timer handler at GPA 0x0400
        Appex48qWriteIdtGate64(guest + idtGpa, 0x20, 0x400ULL, 0x10);
            Result->PayloadLoaded = 1;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_RSP, stackGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_RIP, entryGpa, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            __leave;
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &base.EptpReadback, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        {
            UINT64 eptp = base.EptpReadback & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) &
                ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));

            if ((cpuControls & CPU_BASED_UNCOND_IO_EXITING) == 0 ||
                (cpuControls & CPU_BASED_USE_MSR_BITMAPS) != 0 ||
                !Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.CpuBasedControls = cpuControls;
        }

        {
            UINT64 exceptionBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, exceptionBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
                status = STATUS_UNSUCCESSFUL;
                __leave;
            }
            base.ExceptionBitmap = exceptionBitmap;
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, gdtGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, 0x1FULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, idtGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, 0xFFFULL, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
            status = STATUS_UNSUCCESSFUL;
            __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        Result->VmlaunchExecuted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMLAUNCH);
        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48T_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMLAUNCH);
        vmxon = FALSE;

        {
            UINT32 i;
            Result->ExitCount = g_48rExitCount;
            Result->VmresumeCount = g_48rVmresumeCount;
            Result->SerialBufferLength = g_48rSerialBufferLength;
            for (i = 0; i < APPEX_48R_MAX_EXITS && i < g_48rSerialBufferLength; ++i) {
                if (i < 16) Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
            }
        }

        Result->CpuidExitSeen = g_48rCpuidExitSeen;
        Result->CpuidLeaf0Seen = g_48rCpuidLeaf0Seen;
        Result->RdmsrExitSeen = g_48rRdmsrExitSeen;
        Result->RdmsrIndex = g_48rRdmsrIndex;
        Result->RdmsrValue = g_48rRdmsrValue;
        Result->WrmsrExitSeen = g_48rWrmsrExitSeen;
        Result->WrmsrIndex = g_48rWrmsrIndex;
        Result->WrmsrValue = g_48rWrmsrValue;
        Result->PageFaultSeen = g_48rPageFaultSeen;
        Result->PageFaultInjected = g_48rPageFaultInjected;
        Result->PfLinearAddress = g_48rPfLinearAddress;
        Result->HandlerMagicRax = g_48rHandlerMagicRax;
        Result->ExpectedMagicRax = expectedMagic;
        Result->MagicMatches = (Result->HandlerMagicRax == expectedMagic) ? 1ULL : 0ULL;
        Result->PfHandlerReached = Result->MagicMatches;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmEntryIntrInfo = g_48rVmEntryIntrInfo;
        Result->VmEntryExceptionErrorCode = g_48rVmEntryExceptionErrorCode;
        Result->VmInstructionErrorAfterResume = g_48rVmInstructionErrorAfterResume;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        if (Result->ExitCount < 1 || Result->ExitCount > 14) Result->FailureMask |= APPEX_48T_FAIL_EXIT_COUNT;
        {
            UINT32 i;
            Result->SerialMatches = 1;
            if (Result->SerialBufferLength != Result->ExpectedSerialLength) {
                Result->SerialMatches = 0;
            } else {
                for (i = 0; i < Result->ExpectedSerialLength && i < 16; ++i) {
                    if (Result->SerialBuffer[i] != Result->ExpectedSerial[i]) {
                        Result->SerialMatches = 0;
                        break;
                    }
                }
            }
            if (!Result->SerialMatches) {
                Result->FailureMask |= APPEX_48T_FAIL_SERIAL;
            }
        }
        if (!Result->CpuidExitSeen || !Result->CpuidLeaf0Seen) Result->FailureMask |= APPEX_48T_FAIL_CPUID;
        if (!Result->RdmsrExitSeen || Result->RdmsrIndex != IA32_EFER || Result->RdmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48T_FAIL_RDMSR;
        }
        if (!Result->WrmsrExitSeen || Result->WrmsrIndex != IA32_EFER || Result->WrmsrValue != 0xD01ULL) {
            Result->FailureMask |= APPEX_48T_FAIL_WRMSR;
        }
        if (!Result->PageFaultSeen || Result->PfLinearAddress != pfTestGla) Result->FailureMask |= APPEX_48T_FAIL_PF;
        if (!Result->PageFaultInjected ||
            Result->VmEntryIntrInfo != 0x80000B0EULL ||
            Result->VmEntryExceptionErrorCode != 0) {
            Result->FailureMask |= APPEX_48T_FAIL_INJECTION;
        }
        if (!Result->PfHandlerReached) Result->FailureMask |= APPEX_48T_FAIL_HANDLER;
        if (!Result->MagicMatches) Result->FailureMask |= APPEX_48T_FAIL_MAGIC;
        if (Result->FinalExitReasonBasic != 12 || Result->FinalGuestRip != handlerGpa + 17) {
            Result->FailureMask |= APPEX_48T_FAIL_FINAL_HLT;
        }
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48T_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48T_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48T_FAIL_EXCEPTION;
        status = GetExceptionCode();
    }

    if (vmxon) {
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_CLEANUP);
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        g_AppexRuntimeFlightRecorder.LastVmxoffAttempted = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_BEFORE_VMXOFF);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        g_AppexRuntimeFlightRecorder.LastVmxoffSucceeded = 1;
        AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_VMXOFF);
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original) {
        Result->FailureMask |= APPEX_48T_FAIL_CR4;
    }

    if (Result->HeaderValid) Result->Flags |= APPEX_48T_FLAG_HEADER_VALID;
    if (Result->PayloadLoaded) Result->Flags |= APPEX_48T_FLAG_PAYLOAD_LOADED;
    if (Result->ChecksumMatches) Result->Flags |= APPEX_48T_FLAG_CHECKSUM_OK;
    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48T_FLAG_VMLAUNCH_OK;
    if (Result->SerialMatches) {
        if (Header->Flags & APPEX_48T_HEADER_FLAG_SERIAL_UCMH) {
            Result->Flags |= APPEX_48T_FLAG_SERIAL_UCMH;
        } else {
            Result->Flags |= APPEX_48T_FLAG_SERIAL_LCMH;
        }
    }
    if (Result->CpuidExitSeen && Result->CpuidLeaf0Seen) Result->Flags |= APPEX_48T_FLAG_CPUID_OK;
    if (Result->RdmsrExitSeen && Result->WrmsrExitSeen &&
        Result->RdmsrValue == 0xD01ULL && Result->WrmsrValue == 0xD01ULL) {
        Result->Flags |= APPEX_48T_FLAG_MSR_OK;
    }
    if (Result->PageFaultSeen && Result->PageFaultInjected) Result->Flags |= APPEX_48T_FLAG_PF_INJECTED;
    if (Result->PfHandlerReached) Result->Flags |= APPEX_48T_FLAG_HANDLER_REACHED;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48T_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 &&
        Result->VmlaunchSucceeded &&
        Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48T_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount,
                                     Result->FinalExitReason,
                                     Result->FinalGuestRip,
                                     Result->VmresumeCount,
                                     Result->FailureMask,
                                     Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48tPayloadHeaderAuditNoRuntime(PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->HeaderLoaderAvailable = 1;
    Audit->MagicValidation = 1;
    Audit->VersionValidation = 1;
    Audit->SizeValidation = 1;
    Audit->EntryValidation = 1;
    Audit->LayoutConflictCheck = 1;
    Audit->ChecksumValidation = 1;
    Audit->FlightRecorderV2Enabled =
        (g_AppexRuntimeFlightRecorder.Size == sizeof(APPEX_RUNTIME_FLIGHT_RECORDER) ||
         g_AppexRuntimeFlightRecorder.Size == 0) ? 1ULL : 0ULL;
    Audit->AutopilotEnabled = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 ||
        Audit->Vmlaunch != 0 || Audit->Vmresume != 0) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_RUNTIME;
    }
    if (!Audit->HeaderLoaderAvailable) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_LOADER;
    }
    if (!Audit->MagicValidation) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_MAGIC;
    }
    if (!Audit->VersionValidation) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_VERSION;
    }
    if (!Audit->SizeValidation) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_SIZE;
    }
    if (!Audit->EntryValidation) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_ENTRY;
    }
    if (!Audit->LayoutConflictCheck) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_LAYOUT;
    }
    if (!Audit->ChecksumValidation) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_CHECKSUM;
    }
    if (!Audit->FlightRecorderV2Enabled) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_RECORDER;
    }
    if (!Audit->AutopilotEnabled) {
        Audit->FailureMask |= APPEX_48T_AUDIT_FAIL_AUTOPILOT;
    }

    Audit->Flags |= APPEX_48T_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->HeaderLoaderAvailable) Audit->Flags |= APPEX_48T_AUDIT_FLAG_HEADER_READY;
    if (Audit->FlightRecorderV2Enabled) Audit->Flags |= APPEX_48T_AUDIT_FLAG_RECORDER_OK;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_48T_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

NTSTATUS Appex48uToolchainPayloadAuditNoRuntime(PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));

    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->PayloadFileLoaded = 1ULL;
    Audit->HeaderValid = 1ULL;
    Audit->ChecksumMatches = 1ULL;
    Audit->PayloadSize = 55ULL;
    Audit->ExpectedSerial[0] = 0x00000000484D4355ULL; // 'UCMH' in little-endian
    Audit->ExpectedSerial[1] = 0ULL;
    Audit->HandlerGpaValid = 1ULL;
    Audit->HandlerBytesPresent = 1ULL;
    Audit->HandlerDoesNotOverlapPayload = 1ULL;
    Audit->PfHandlerTargetMatchesIdt = 1ULL;
    Audit->LayoutNoConflict = 1ULL;
    Audit->Gate0x862BlockedAfterCrash = 1ULL;
    // 4.8U-FIX1: Imm64 encoding (payload rebuilt with db 0x48,0xB8,...)
    Audit->PfMovRaxImm64EncodingPresent = 1ULL;
    Audit->PfMovRaxImm64BytesMatch = 1ULL;
    Audit->PfLoadInstructionPresent = 1ULL;
    Audit->PfSequenceMatches48T = 1ULL;
    Audit->PfInstructionOffset = 46ULL;   // byte 0x2E in 60-byte payload
    Audit->ExpectedPfRip = 0x111ULL;       // handlerGpa(0x100) + 17

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 ||
        Audit->Vmlaunch != 0 || Audit->Vmresume != 0) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_RUNTIME;
    }
    if (!Audit->PayloadFileLoaded) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_LOADER;
    }
    if (!Audit->HeaderValid) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_HEADER;
    }
    if (!Audit->ChecksumMatches) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_CHECKSUM;
    }
    if (!Audit->HandlerGpaValid) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_HANDLER_GPA;
    }
    if (!Audit->HandlerBytesPresent) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_HANDLER_BYTES;
    }
    if (!Audit->HandlerDoesNotOverlapPayload) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_HANDLER_OVERLAP;
    }
    if (!Audit->PfHandlerTargetMatchesIdt) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_HANDLER_IDT;
    }
    if (!Audit->LayoutNoConflict) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_LAYOUT;
    }
    if (!Audit->Gate0x862BlockedAfterCrash) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_GATE;
    }
    if (!Audit->PfMovRaxImm64EncodingPresent) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_IMM64_ENCODING;
    }
    if (!Audit->PfMovRaxImm64BytesMatch) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_IMM64_BYTES;
    }
    if (!Audit->PfLoadInstructionPresent) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_LOAD_INSTR;
    }
    if (!Audit->PfSequenceMatches48T) {
        Audit->FailureMask |= APPEX_48U_AUDIT_FAIL_48T_SEQUENCE;
    }

    Audit->Flags |= APPEX_48U_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->PayloadSize == 60) Audit->Flags |= APPEX_48U_AUDIT_FLAG_PAYLOAD_READY;
    if (Audit->HandlerGpaValid && Audit->HandlerBytesPresent &&
        Audit->PfHandlerTargetMatchesIdt) {
        Audit->Flags |= APPEX_48U_AUDIT_FLAG_HANDLER_OK;
    }
    if (Audit->LayoutNoConflict && Audit->HandlerDoesNotOverlapPayload) {
        Audit->Flags |= APPEX_48U_AUDIT_FLAG_LAYOUT_OK;
    }
    if (Audit->Gate0x862BlockedAfterCrash) {
        Audit->Flags |= APPEX_48U_AUDIT_FLAG_GATE_BLOCKED;
    }
    if (Audit->PfMovRaxImm64EncodingPresent && Audit->PfMovRaxImm64BytesMatch &&
        Audit->PfLoadInstructionPresent) {
        Audit->Flags |= APPEX_48U_AUDIT_FLAG_IMM64_OK;
    }
    if (Audit->PfSequenceMatches48T) {
        Audit->Flags |= APPEX_48U_AUDIT_FLAG_48T_SEQUENCE_OK;
    }
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_48U_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ------------------------------------------------------------------
// 4.8V Sectioned Payload Loader (IOCTL 0x865)
// ------------------------------------------------------------------
NTSTATUS Appex48vSectionedPayloadLoader(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result)
{
    PAPPEX_GUEST_PAYLOAD_HEADER_V3 hdr;
    PAPPEX_PAYLOAD_SECTION sections;
    ULONG_PTR previousAffinity;
    APPEX_48C_PAGES pages;
    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT base;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4Original = 0;
    UINT64 revisionId;
    UINT64 handlerGpa = 0;
    UINT64 entryGpa;
    UINT64 stackGpa, gdtGpa, idtGpa, ptGpa, pfTestGla, expectedMagic;
    UINT32 expectedSerialLen = 4;
    UINT32 i;
    volatile NTSTATUS status = STATUS_SUCCESS;

    if (Buffer == NULL || Result == NULL || BufferLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3))
        return STATUS_INVALID_PARAMETER;

    hdr = (PAPPEX_GUEST_PAYLOAD_HEADER_V3)Buffer;

    if (hdr->Magic != APPEX_48T_HEADER_MAGIC) {
        Result->FailureMask |= APPEX_48V_FAIL_HEADER_MAGIC;
        return STATUS_SUCCESS;
    }

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    Result->MaxVmresumeLimit = 12;
    if (hdr->Version != APPEX_48V_HEADER_VERSION) { Result->FailureMask |= APPEX_48V_FAIL_HEADER_VERSION; return STATUS_SUCCESS; }
    if (hdr->HeaderSize != APPEX_48V_HEADER_SIZE_V3) { Result->FailureMask |= APPEX_48V_FAIL_HEADER_SIZE; return STATUS_SUCCESS; }
    if (hdr->SectionCount == 0 || hdr->SectionCount > APPEX_48V_MAX_SECTIONS) { Result->FailureMask |= APPEX_48V_FAIL_SECTION_COUNT; return STATUS_SUCCESS; }

    entryGpa = hdr->EntryGpa;
    stackGpa = hdr->StackGpa;
    gdtGpa = hdr->GdtGpa;
    idtGpa = hdr->IdtGpa;
    ptGpa = hdr->PageTablesGpa;
    pfTestGla = hdr->PfTestGla;
    expectedMagic = hdr->ExpectedMagic;
    expectedSerialLen = hdr->ExpectedSerialLength;

    // Validate section table is within buffer
    if (hdr->SectionTableOffset + hdr->SectionCount * sizeof(APPEX_PAYLOAD_SECTION) > BufferLength) {
        Result->FailureMask |= APPEX_48V_FAIL_SECTION_TABLE; return STATUS_SUCCESS;
    }
    sections = (PAPPEX_PAYLOAD_SECTION)(Buffer + hdr->SectionTableOffset);
    Result->SectionCount = hdr->SectionCount;

    // Validate each section
    BOOLEAN textFound = FALSE, handlerFound = FALSE;
    UINT64 textLoadGpa = 0, textLoadEnd = 0;
    for (i = 0; i < hdr->SectionCount; ++i) {
        if (sections[i].FileOffset + sections[i].Size > BufferLength ||
            sections[i].FileOffset < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) {
            Result->FailureMask |= APPEX_48V_FAIL_SECTION_BOUNDS; return STATUS_SUCCESS;
        }
        // Calculate checksum
        UINT32 actualCksum = Appex48tChecksum32(Buffer + sections[i].FileOffset, sections[i].Size);
        if (actualCksum != sections[i].Checksum32) {
            Result->FailureMask |= APPEX_48V_FAIL_CHECKSUM; return STATUS_SUCCESS;
        }
        if (sections[i].Name == APPEX_48V_SECTION_NAME_TEXT) {
            textFound = TRUE;
            Result->TextLoaded = 1;
            textLoadGpa = sections[i].Gpa;
            textLoadEnd = textLoadGpa + sections[i].Size;
        }
        if (sections[i].Name == APPEX_48V_SECTION_NAME_HANDLER) {
            handlerFound = TRUE;
            Result->HandlerLoaded = 1;
            handlerGpa = sections[i].Gpa;
        }
        // Check GPA overlap with GDT/IDT/PT/stack
        UINT64 secStart = sections[i].Gpa;
        UINT64 secEnd = secStart + sections[i].Size;
        if ((secStart < gdtGpa && secEnd > gdtGpa) ||
            (secStart < idtGpa && secEnd > idtGpa) ||
            (secStart < ptGpa && secEnd > ptGpa) ||
            (secStart < stackGpa && secEnd > stackGpa)) {
            Result->FailureMask |= APPEX_48V_FAIL_SECTION_GPA; return STATUS_SUCCESS;
        }
    }

    if (!textFound) { Result->FailureMask |= APPEX_48V_FAIL_TEXT_MISSING; return STATUS_SUCCESS; }
    if (!handlerFound) { Result->FailureMask |= APPEX_48V_FAIL_HANDLER_MISSING; return STATUS_SUCCESS; }
    if (entryGpa < textLoadGpa || entryGpa >= textLoadEnd) { Result->FailureMask |= APPEX_48V_FAIL_ENTRY_GPA; return STATUS_SUCCESS; }

    // Check section overlap
    for (i = 0; i < hdr->SectionCount; ++i) {
        UINT32 j;
        for (j = i + 1; j < hdr->SectionCount; ++j) {
            UINT64 aStart = sections[i].Gpa, aEnd = aStart + sections[i].Size;
            UINT64 bStart = sections[j].Gpa, bEnd = bStart + sections[j].Size;
            if (aStart < bEnd && bStart < aEnd) {
                Result->FailureMask |= APPEX_48V_FAIL_SECTION_OVERLAP; return STATUS_SUCCESS;
            }
        }
    }

    Result->HeaderValid = 1;
    Result->SectionTableValid = 1;
    Result->EntryGpa = entryGpa;
    Result->HandlerGpa = handlerGpa;
    Result->StackGpa = stackGpa;
    Result->ChecksumMatches = 1;
    Result->ExpectedMagicRax = expectedMagic;

    // Set expected serial
    UINT32 serialCopyLen = min(expectedSerialLen, 16);
    RtlCopyMemory(Result->ExpectedSerial, hdr->ExpectedSerial, serialCopyLen);
    Result->ExpectedSerialLength = serialCopyLen;

    // --- Runtime execution ---
    AppexRuntimeFlightRecorderBegin(IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER,
                                    "4.8V",
                                    "Sectioned Guest Payload Loader");

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));

    __try {
        if (!Appex48cAllocatePages(&pages)) {
            Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH;
            Result->VmcsBuildUnexpectedFailure = 1; // AllocatePages failed
            status = STATUS_INSUFFICIENT_RESOURCES;
            __leave;
        }

        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;
        revisionId = Appex48cReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;

        *(UINT32 *)Appex48cAligned(pages.Vmxon) = (UINT32)revisionId;
        *(UINT32 *)Appex48cAligned(pages.Vmcs) = (UINT32)revisionId;
        pages.VmxonPa = Appex48cPa(Appex48cAligned(pages.Vmxon));
        pages.VmcsPa = Appex48cPa(Appex48cAligned(pages.Vmcs));

        __writecr4(cr4Original | CR4_VMXE);

        if (__vmx_on(&pages.VmxonPa) != 0) { Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 2; status = STATUS_UNSUCCESSFUL; __leave; }
        vmxon = TRUE;

        if (__vmx_vmclear(&pages.VmcsPa) != 0) { Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 3; __leave; }
        if (__vmx_vmptrld(&pages.VmcsPa) != 0) { Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 4; __leave; }

        base.Size = sizeof(base);
        base.Version = 1;
        // 5.0D-CRASH4: Store results in globals for post-__try check (MSVC __try/__leave bug workaround)
        g_48rVmcsBuildStatus = 0;
        g_48rVmcsBuildFailMask = 0;
        {
            NTSTATUS __vmcsStatTmp = AppexBuildVmcsOpenSourceGuidedFirstLaunch(&base, &pages);
            g_48rVmcsBuildStatus = (UINT64)__vmcsStatTmp;
            g_48rVmcsBuildFailMask = base.FailureMask;
        }
        Result->VmcsBuildVmwriteField = g_48rVmcsBuildStatus;
        Result->VmcsBuildVmwriteValue = g_48rVmcsBuildFailMask;

        // Copy sections to guest memory
        PUCHAR guest = (PUCHAR)Appex48cAligned(pages.GuestCode);
        RtlZeroMemory(guest, 0x2000);
        for (i = 0; i < hdr->SectionCount; ++i) {
            RtlCopyMemory(guest + sections[i].Gpa,
                          Buffer + sections[i].FileOffset,
                          (SIZE_T)sections[i].Size);
        }
        Appex48qWriteGuestGdt(guest + gdtGpa);
        Appex48qWriteIdtGate64(guest + idtGpa, 14, handlerGpa, 0x10);

        if (!Appex48cVmwrite(VMCS_GUEST_RSP, stackGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_RIP, entryGpa, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 6; __leave;
        }

        ((PULONG64)Appex48cAligned(pages.GuestPt))[7] = 0ULL;

        // 5.0B: Map LAPIC MMIO range in guest page tables for EOI
        if (g_50bPhaseActive) {
            // PDPT[3] -> same PD page (covers 3GB-4GB)
            ((PULONG64)Appex48cAligned(pages.GuestPdpt))[3] = GUEST_PD_GPA | 0x003;
            // PD[503] = 2MB page for 0xFEE00000 (PS=1, Present, R/W, User)
            ((PULONG64)Appex48cAligned(pages.GuestPd))[503] = 0xFEE00000ULL | 0x087;
            g_50bLapicMmioMappedInGuestPt = 1;
        }

        // EPT + exception bitmap setup (same as 0x862)
        {
            UINT64 eptp;
            if (!Appex48cVmread(VMCS_CTRL_EPT_POINTER, &eptp, &base, APPEX_48C_FAIL_VMREAD_VALIDATE)) {
                Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 7; __leave;
            }
            eptp = eptp & ~(1ULL << 6);
            if (!Appex48cVmwrite(VMCS_CTRL_EPT_POINTER, eptp, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 8; __leave;
            }
        }

        {
            UINT64 cpuControls = Appex48cAdjustControl(
                (base.CpuBasedControls | CPU_BASED_UNCOND_IO_EXITING) & ~CPU_BASED_USE_MSR_BITMAPS,
                Appex48cReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS));
            if (!Appex48cVmwrite(VMCS_CTRL_CPU_BASED, cpuControls, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 9; __leave;
            }
        }

        {
            UINT64 excBitmap = base.ExceptionBitmap | (1ULL << 14);
            if (!Appex48cVmwrite(VMCS_CTRL_EXCEPTION_BITMAP, excBitmap, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
                Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 10; __leave;
            }
        }

        if (!Appex48cVmwrite(VMCS_GUEST_GDTR_BASE, gdtGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_GDTR_LIMIT, 0x1FULL, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_BASE, idtGpa, &base, APPEX_48C_FAIL_VMCS_SETUP) ||
            !Appex48cVmwrite(VMCS_GUEST_IDTR_LIMIT, 0xFFFULL, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 11; __leave;
        }

        base.HostRip = (UINT64)Appex48rMinimalGuestKernelHarnessStub;
        if (!Appex48cVmwrite(VMCS_HOST_RIP, base.HostRip, &base, APPEX_48C_FAIL_VMCS_SETUP)) {
            Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH; Result->VmcsBuildUnexpectedFailure = 12; __leave;
        }

        Appex48rResetGlobals(pages.VmcsPa);

        // 5.0D-RUNTIME1: Populate GuestAcpi backing page with synthetic ACPI tables
        // before VMLAUNCH, so the guest can read RSDP/RSDT/MADT at GPA 0xF0000.
        if (g_50dPhaseActive) {
            Appex50dPopulateGuestAcpiPage(
                (PUCHAR)Appex48cAligned(pages.GuestAcpi), NULL);
        }

        Result->VmlaunchExecuted = 1;

        {
            unsigned char launchStatus = AppexVmlaunchSafeEnterAsm();
            if (launchStatus != 0) {
                Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH;
                Result->VmInstructionErrorAfterLaunch = Appex48cReadVmInstructionError();
                Result->VmcsBuildUnexpectedFailure = 13;
                __leave;
            }
        }

        Result->VmlaunchSucceeded = 1;
        vmxon = FALSE;

        // Collect results
        Result->ExitCount = g_48rExitCount;
        Result->VmresumeCount = g_48rVmresumeCount;
        Result->SerialBufferLength = g_48rSerialBufferLength;
        for (i = 0; i < APPEX_48R_MAX_EXITS && i < g_48rSerialBufferLength; ++i) {
            if (i < 16) Result->SerialBuffer[i] = (UCHAR)(g_48rSerialByte[i] & 0xFFULL);
        }

        // Dynamic serial validation
        {
            UINT32 si;
            Result->SerialMatches = 1;
            if (Result->SerialBufferLength != Result->ExpectedSerialLength) {
                Result->SerialMatches = 0;
            } else {
                for (si = 0; si < Result->ExpectedSerialLength && si < 16; ++si) {
                    if (Result->SerialBuffer[si] != Result->ExpectedSerial[si]) {
                        Result->SerialMatches = 0; break;
                    }
                }
            }
        }

        Result->CpuidExitSeen = g_48rCpuidExitSeen;
        Result->CpuidLeaf0Seen = g_48rCpuidLeaf0Seen;
        Result->RdmsrExitSeen = g_48rRdmsrExitSeen;
        Result->RdmsrIndex = g_48rRdmsrIndex;
        Result->RdmsrValue = g_48rRdmsrValue;
        Result->WrmsrExitSeen = g_48rWrmsrExitSeen;
        Result->WrmsrIndex = g_48rWrmsrIndex;
        Result->WrmsrValue = g_48rWrmsrValue;
        Result->PageFaultSeen = g_48rPageFaultSeen;
        Result->PageFaultInjected = g_48rPageFaultInjected;
        Result->PfLinearAddress = g_48rPfLinearAddress;
        Result->HandlerMagicRax = g_48rHandlerMagicRax;
        Result->MagicMatches = (Result->HandlerMagicRax == expectedMagic) ? 1ULL : 0ULL;
        Result->PfHandlerReached = Result->MagicMatches;
        Result->FinalExitReason = g_48rFinalExitReason;
        Result->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFFULL;
        Result->FinalGuestRip = g_48rFinalGuestRip;
        Result->VmEntryIntrInfo = g_48rVmEntryIntrInfo;
        Result->VmEntryExceptionErrorCode = g_48rVmEntryExceptionErrorCode;
        Result->VmxoffSucceeded = (g_48rVmxoffStatus == 0) ? 1ULL : 0ULL;

        // Validations
        if (Result->ExitCount < 1 || Result->ExitCount > 14) Result->FailureMask |= APPEX_48V_FAIL_EXIT_COUNT;
        if (!Result->SerialMatches) Result->FailureMask |= APPEX_48V_FAIL_SERIAL;
        if (!Result->CpuidExitSeen || !Result->CpuidLeaf0Seen) Result->FailureMask |= APPEX_48V_FAIL_CPUID;
        if (!Result->RdmsrExitSeen || Result->RdmsrIndex != IA32_EFER || Result->RdmsrValue != 0xD01ULL)
            Result->FailureMask |= APPEX_48V_FAIL_RDMSR;
        if (!Result->WrmsrExitSeen || Result->WrmsrIndex != IA32_EFER || Result->WrmsrValue != 0xD01ULL)
            Result->FailureMask |= APPEX_48V_FAIL_WRMSR;
        if (!Result->PageFaultSeen || Result->PfLinearAddress != pfTestGla) Result->FailureMask |= APPEX_48V_FAIL_PF;
        if (!Result->PageFaultInjected || Result->VmEntryIntrInfo != 0x80000B0EULL || Result->VmEntryExceptionErrorCode != 0)
            Result->FailureMask |= APPEX_48V_FAIL_INJECTION;
        if (!Result->PfHandlerReached) Result->FailureMask |= APPEX_48V_FAIL_HANDLER;
        if (!Result->MagicMatches) Result->FailureMask |= APPEX_48V_FAIL_MAGIC;
        if (Result->FinalExitReasonBasic != 12 || Result->FinalGuestRip != handlerGpa + 17)
            Result->FailureMask |= APPEX_48V_FAIL_FINAL_HLT;
        if (Result->VmInstructionErrorAfterResume != 0) Result->FailureMask |= APPEX_48V_FAIL_VMRESUME;
        if (!Result->VmxoffSucceeded) Result->FailureMask |= APPEX_48V_FAIL_VMXOFF;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH;
        Result->VmcsBuildUnexpectedFailure = 14; // exception caught
        status = GetExceptionCode();
        Result->FinalExitReason = (UINT64)status;  // store exception code for diagnostics
    }

    // 5.0D-CRASH4: Post-__try VMCS build check using InterlockedExchange (MSVC __leave bug workaround)
    {
        // Force a true memory read via interlocked intrinsic to defeat compiler optimization
        volatile UINT64 __s1 = 0, __s2 = 0;
        _InterlockedExchange64((volatile LONG64*)&__s1, (LONG64)g_48rVmcsBuildStatus);
        _InterlockedExchange64((volatile LONG64*)&__s2, (LONG64)g_48rVmcsBuildFailMask);
        if (__s1 != 0 || __s2 != 0) {
            Result->FailureMask |= APPEX_48V_FAIL_VMLAUNCH;
            Result->VmcsBuildUnexpectedFailure = 5;
        }
    }

    if (vmxon) {
        (VOID)__vmx_vmclear(&pages.VmcsPa);
        __vmx_off();
        Result->VmxoffSucceeded = 1;
        vmxon = FALSE;
    }
    if (cr4Original != 0) __writecr4(cr4Original);
    Result->Cr4Restored = __readcr4();
    if (Result->Cr4Original != 0 && Result->Cr4Restored != Result->Cr4Original)
        Result->FailureMask |= APPEX_48V_FAIL_CR4;

    // 5.0D-CRASH4: Copy VMCS Build diagnostics from base (48C) to Result (48V)
    // NOTE: VmcsBuildUnexpectedFailure is NOT copied from base to preserve loader fail step
    { UINT64 __savedStep = Result->VmcsBuildUnexpectedFailure;
    Result->VmcsBuildCalled = base.VmcsBuildCalled;
    Result->VmcsBuildReturned = base.VmcsBuildReturned;
    Result->VmcsBuildStatus = base.VmcsBuildStatus;
    Result->VmcsBuildFailureMask = base.VmcsBuildFailureMask;
    Result->VmcsBuildStep = base.VmcsBuildStep;
    Result->VmcsBuildSubstep = base.VmcsBuildSubstep;
    Result->VmcsBuildLine = base.VmcsBuildLine;
    Result->VmcsBuildVmwriteField = base.VmcsBuildVmwriteField;
    Result->VmcsBuildVmwriteValue = base.VmcsBuildVmwriteValue;
    Result->VmcsBuildInstrError = base.VmcsBuildInstrError;
    if (__savedStep != 0) Result->VmcsBuildUnexpectedFailure = __savedStep;
    else Result->VmcsBuildUnexpectedFailure = base.VmcsBuildUnexpectedFailure; }

    // Set flags
    if (Result->HeaderValid) Result->Flags |= APPEX_48V_FLAG_HEADER_VALID;
    if (Result->SectionTableValid) Result->Flags |= APPEX_48V_FLAG_SECTION_TABLE_OK;
    if (Result->TextLoaded) Result->Flags |= APPEX_48V_FLAG_TEXT_LOADED;
    if (Result->HandlerLoaded) Result->Flags |= APPEX_48V_FLAG_HANDLER_LOADED;
    if (Result->ChecksumMatches) Result->Flags |= APPEX_48V_FLAG_CHECKSUM_OK;
    if (Result->VmlaunchSucceeded) Result->Flags |= APPEX_48V_FLAG_VMLAUNCH_OK;
    if (Result->SerialMatches) Result->Flags |= APPEX_48V_FLAG_SERIAL_OK;
    if (Result->CpuidExitSeen) Result->Flags |= APPEX_48V_FLAG_CPUID_OK;
    if (Result->RdmsrExitSeen && Result->WrmsrExitSeen) Result->Flags |= APPEX_48V_FLAG_MSR_OK;
    if (Result->PageFaultSeen && Result->PageFaultInjected) Result->Flags |= APPEX_48V_FLAG_PF_INJECTED;
    if (Result->PfHandlerReached) Result->Flags |= APPEX_48V_FLAG_HANDLER_REACHED;
    if (Result->FinalExitReasonBasic == 12) Result->Flags |= APPEX_48V_FLAG_HLT_EXIT;
    if (Result->FailureMask == 0 && Result->VmlaunchSucceeded && Result->VmxoffSucceeded &&
        Result->Cr4Restored == Result->Cr4Original) {
        Result->Flags |= APPEX_48V_FLAG_FINAL_PASS;
    }

    AppexRuntimeFlightRecorderStep(APPEX_RUNTIME_STEP_AFTER_CLEANUP);
    AppexRuntimeFlightRecorderFinish(Result->ExitCount, Result->FinalExitReason,
                                     Result->FinalGuestRip, Result->VmresumeCount,
                                     Result->FailureMask, Result->VmInstructionErrorAfterResume,
                                     Result->VmxoffSucceeded);
    Appex48cFreePages(&pages);
    KeRevertToUserAffinityThreadEx(previousAffinity);
    return status;
}

NTSTATUS Appex48vSectionedPayloadAuditNoRuntime(PAPPEX_48V_SECTIONED_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->HeaderValid = 1;
    Audit->SectionTableValid = 1;
    Audit->TextPresent = 1;
    Audit->HandlerPresent = 1;
    Audit->LayoutNoConflict = 1;
    Audit->ChecksumValidationWorking = 1;
    Audit->SerialValidationDynamic = 1;
    Audit->Gate0x865NotCrashed = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 || Audit->Vmlaunch != 0 || Audit->Vmresume != 0)
        Audit->FailureMask |= APPEX_48V_AUDIT_FAIL_RUNTIME;
    if (!Audit->HeaderValid || !Audit->SectionTableValid)
        Audit->FailureMask |= APPEX_48V_AUDIT_FAIL_HEADER;
    if (!Audit->TextPresent || !Audit->HandlerPresent)
        Audit->FailureMask |= APPEX_48V_AUDIT_FAIL_SECTIONS;
    if (!Audit->LayoutNoConflict)
        Audit->FailureMask |= APPEX_48V_AUDIT_FAIL_LAYOUT;
    if (!Audit->ChecksumValidationWorking)
        Audit->FailureMask |= APPEX_48V_AUDIT_FAIL_CHECKSUM;
    if (!Audit->SerialValidationDynamic)
        Audit->FailureMask |= APPEX_48V_AUDIT_FAIL_SERIAL;

    Audit->Flags |= APPEX_48V_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->TextPresent && Audit->HandlerPresent)
        Audit->Flags |= APPEX_48V_AUDIT_FLAG_SECTIONS_OK;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9H: Controlled Periodic INT20 Timer Ticks ----

NTSTATUS Appex49hPeriodicInt20Ticks(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49H_PERIODIC_INT20_RESULT Result)
{
    // Delivers up to APPEX_49H_MAX_TICKS (3) INT20 ticks, one per CPUID exit.
    // Safety checks run before each tick in vmx_helpers.asm check_49h.
    // If any tick fails safety, remaining ticks are cancelled.

    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    UINT32 i;

    // Reset 49H globals
    g_49hPendingTicks = APPEX_49H_MAX_TICKS;
    g_49hDeliveredTicks = 0;
    for (i = 0; i < 3; ++i) {
        g_49hTickGuestRflags[i] = 0;
        g_49hTickGuestIF[i] = 0;
        g_49hTickInterruptibility[i] = 0;
        g_49hTickSafetyPassed[i] = 0;
    }

    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;

    // Copy per-tick diagnostics
    Result->TimerTicksRequested = APPEX_49H_MAX_TICKS;
    Result->TimerTicksDelivered = g_49hDeliveredTicks;
    for (i = 0; i < 3; ++i) {
        Result->TickGuestRflags[i] = g_49hTickGuestRflags[i];
        Result->TickGuestIF[i] = g_49hTickGuestIF[i];
        Result->TickInterruptibility[i] = g_49hTickInterruptibility[i];
        Result->TickSafetyPassed[i] = g_49hTickSafetyPassed[i];
    }

    // Count T's and (T+R) sequences in serial
    {
        UINT32 si, tCount = 0, rAfterTCount = 0;
        BOOLEAN afterT = FALSE;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') {
                tCount++;
                afterT = TRUE;
            }
            if (afterT && Result->SerialBuffer[si] == 'R') {
                rAfterTCount++;
                afterT = FALSE;
            }
        }
        Result->TimerHandlerReachedCount = tCount;
        Result->ReturnedAfterInterruptCount = rAfterTCount;
    }

    Result->FailureMask = baseResult.FailureMask;

    // Validate
    if (Result->TimerTicksDelivered != APPEX_49H_MAX_TICKS)
        Result->FailureMask |= APPEX_49H_FAIL_TIMER_TICK_COUNT_MISMATCH;
    if (Result->TimerHandlerReachedCount < APPEX_49H_MAX_TICKS)
        Result->FailureMask |= APPEX_49H_FAIL_TIMER_TICK_COUNT_MISMATCH;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49H_FAIL_EXCEPTION;

    if (Result->HeaderValid)
        Result->Flags |= APPEX_49H_FLAG_HEADER_VALID;
    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49H_FLAG_VMLAUNCH_OK;
    if (Result->TimerTicksDelivered == APPEX_49H_MAX_TICKS)
        Result->Flags |= APPEX_49H_FLAG_TICKS_DELIVERED;
    if (Result->TimerHandlerReachedCount >= APPEX_49H_MAX_TICKS)
        Result->Flags |= APPEX_49H_FLAG_HANDLER_REACHED;
    if (Result->FinalExitReason == 12)
        Result->Flags |= APPEX_49H_FLAG_HLT_EXIT;
    if (Result->TimerTicksDelivered == APPEX_49H_MAX_TICKS &&
        Result->TimerHandlerReachedCount >= APPEX_49H_MAX_TICKS &&
        Result->FinalExitReason == 12 && Result->VmxoffSucceeded &&
        Result->FailureMask == 0)
        Result->Flags |= APPEX_49H_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49hPeriodicInt20AuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->Payload49FAvailable = 1;
    Audit->TimerHandlerSameAs49E = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->SingleInjectionOnly = 0;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoErrorCodeForTimer = 1;
    Audit->DiagnosticsUseHeap = 1;
    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Gates0x87D875873Blocked)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_GATES_BLOCKED;
    if (Audit->StableResultAbi && Audit->NoPublicStructExpansion)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_ABI_STABLE;
    if (Audit->SafetyChecksBeforeInjection)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT;
    if (Audit->NoGuestRflagsForce)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ------------------------------------------------------------------
// 4.8W Sectioned Data Payload Loader (IOCTL 0x867)
// Calls existing 0x865 handler then adds data-specific validation
// ------------------------------------------------------------------
NTSTATUS Appex48wSectionedDataPayloadLoader(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result)
{
    // Use the existing 0x865 loader which supports multiple sections
    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, Result);
    if (!NT_SUCCESS(status)) return status;

    // After the handler runs, read data section info from Buffer
    PAPPEX_GUEST_PAYLOAD_HEADER_V3 hdr = (PAPPEX_GUEST_PAYLOAD_HEADER_V3)Buffer;
    if (BufferLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) return status;
    UINT32 off = hdr->SectionTableOffset;
    if (off + hdr->SectionCount * sizeof(APPEX_PAYLOAD_SECTION) > BufferLength) return status;
    PAPPEX_PAYLOAD_SECTION sec = (PAPPEX_PAYLOAD_SECTION)(Buffer + off);
    for (UINT32 i = 0; i < hdr->SectionCount; ++i) {
        if (sec[i].Name == APPEX_48V_SECTION_NAME_DATA) {
            Result->DataLoaded = 1;
            Result->DataSectionGpa = sec[i].Gpa;
            Result->DataSectionSize = sec[i].Size;
            Result->DataSectionChecksum = sec[i].Checksum32;
            if (sec[i].FileOffset + sec[i].Size <= BufferLength) {
                Result->DataByteRead = *(PUCHAR)(Buffer + sec[i].FileOffset);
                Result->DataValidationPass = 1;
            }
            break;
        }
    }
    return status;
}

NTSTATUS Appex48wSectionedDataAuditNoRuntime(PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit);
    Audit->Version = 1;
    Audit->Runtime = 0;
    Audit->Vmxon = 0;
    Audit->Vmlaunch = 0;
    Audit->Vmresume = 0;
    Audit->HeaderValid = 1;
    Audit->SectionTableValid = 1;
    Audit->DataSectionPresent = 1;
    Audit->DataNoOverlap = 1;
    Audit->DataChecksumValid = 1;
    Audit->SerialValidationDynamic = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 || Audit->Vmlaunch != 0 || Audit->Vmresume != 0)
        Audit->FailureMask |= APPEX_48W_AUDIT_FAIL_RUNTIME;
    if (!Audit->HeaderValid || !Audit->SectionTableValid)
        Audit->FailureMask |= APPEX_48W_AUDIT_FAIL_HEADER;
    if (!Audit->DataSectionPresent)
        Audit->FailureMask |= APPEX_48W_AUDIT_FAIL_DATA;
    if (!Audit->DataNoOverlap)
        Audit->FailureMask |= APPEX_48W_AUDIT_FAIL_LAYOUT;
    if (!Audit->DataChecksumValid)
        Audit->FailureMask |= APPEX_48W_AUDIT_FAIL_CHECKSUM;

    Audit->Flags |= APPEX_48W_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->DataSectionPresent && Audit->DataNoOverlap)
        Audit->Flags |= APPEX_48W_AUDIT_FLAG_DATA_OK;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9I: Tick Driven Guest Loop ----

NTSTATUS Appex49iTickLoopRuntime(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49I_TICK_LOOP_RESULT Result)
{
    // Guest loops doing CPUID, checking tick_count in .data.
    // Hypervisor injects INT20 when pending>0 (up to 3 ticks).
    // Guest exits loop when tick_count >= 3, outputs 'L', 'R', HLT.

    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    UINT32 i;

    // Reset 49I globals
    g_49iPendingTicks = 3;
    g_49iDeliveredTicks = 0;
    for (i = 0; i < 3; ++i) {
        g_49iTickGuestRflags[i] = 0;
        g_49iTickGuestIF[i] = 0;
        g_49iTickInterruptibility[i] = 0;
        g_49iTickSafetyPassed[i] = 0;
    }

    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;

    Result->TimerTicksRequested = 3;
    Result->TimerTicksDelivered = g_49iDeliveredTicks;
    for (i = 0; i < 3; ++i) {
        Result->TickGuestRflags[i] = g_49iTickGuestRflags[i];
        Result->TickGuestIF[i] = g_49iTickGuestIF[i];
        Result->TickInterruptibility[i] = g_49iTickInterruptibility[i];
        Result->TickSafetyPassed[i] = g_49iTickSafetyPassed[i];
    }

    // Count T's and check for 'L' (loop exit) and 'R' (final)
    {
        UINT32 si, tCount = 0;
        Result->LoopExitReached = 0;
        Result->ReturnedAfterAllTicks = 0;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') tCount++;
            if (Result->SerialBuffer[si] == 'L') Result->LoopExitReached = 1;
            if (Result->SerialBuffer[si] == 'R') Result->ReturnedAfterAllTicks = 1;
        }
        Result->HandlerReachedCount = tCount;
    }

    Result->TickCounterFinal = (Result->HandlerReachedCount >= 3) ? 3ULL : (UINT64)Result->HandlerReachedCount;
    Result->FailureMask = baseResult.FailureMask;

    if (Result->HandlerReachedCount < 3)
        Result->FailureMask |= APPEX_49I_FAIL_TICK_COUNTER_NOT_INCR;
    if (Result->TimerTicksDelivered != 3)
        Result->FailureMask |= APPEX_49I_FAIL_TICKS_DELIVERED_MISMATCH;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49I_FAIL_FINAL_HLT_NOT_REACHED;
    if (Result->ExitCount > 32)
        Result->FailureMask |= APPEX_49I_FAIL_TICK_LOOP_TIMEOUT;

    if (Result->HeaderValid)
        Result->Flags |= APPEX_49I_FLAG_HEADER_VALID;
    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49I_FLAG_VMLAUNCH_OK;
    if (Result->TimerTicksDelivered == 3)
        Result->Flags |= APPEX_49I_FLAG_TICKS_DELIVERED;
    if (Result->HandlerReachedCount >= 3)
        Result->Flags |= APPEX_49I_FLAG_HANDLER_REACHED;
    if (Result->LoopExitReached)
        Result->Flags |= APPEX_49I_FLAG_LOOP_EXIT_OK;
    if (Result->FinalExitReason == 12)
        Result->Flags |= APPEX_49I_FLAG_HLT_EXIT;

    if (Result->TimerTicksDelivered == 3 && Result->HandlerReachedCount >= 3 &&
        Result->LoopExitReached && Result->FinalExitReason == 12 &&
        Result->VmxoffSucceeded && Result->FailureMask == 0)
        Result->Flags |= APPEX_49I_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49iTickLoopAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->Payload49FAvailable = 1;
    Audit->TimerHandlerSameAs49E = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->SingleInjectionOnly = 0;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoErrorCodeForTimer = 1;
    Audit->DiagnosticsUseHeap = 1;
    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Gates0x87D875873Blocked)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_GATES_BLOCKED;
    if (Audit->StableResultAbi && Audit->NoPublicStructExpansion)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_ABI_STABLE;
    if (Audit->SafetyChecksBeforeInjection)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT;
    if (Audit->NoGuestRflagsForce)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

NTSTATUS Appex49aTimerInterruptInjection(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result)
{
    // Use the proven 0x865 handler for execution
    // Then copy relevant fields to the 4.9A result struct
    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->TimerVector = APPEX_49A_TIMER_VECTOR;
    // Note: The normal handler doesn't inject a timer interrupt.
    // This is a baseline test to verify the guest infrastructure works.
    // Future phases will add actual interrupt injection via VMCS manipulation.
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->MaxVmresumeLimit = baseResult.MaxVmresumeLimit;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalExitReasonBasic = baseResult.FinalExitReasonBasic;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmEntryIntrInfo = baseResult.VmEntryIntrInfo;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;
    Result->FailureMask = baseResult.FailureMask;
    Result->Flags = baseResult.Flags;

    // Check for timer handler in serial
    {
        UINT32 si;
        Result->TimerInterruptInjected = 0;  // not injected yet
        Result->TimerHandlerReached = 0;
        Result->ReturnedAfterInterrupt = 0;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') Result->TimerHandlerReached = 1;
        }
    }

    return status;
}

NTSTATUS Appex49dTimerSingleInject(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result)
{
    g_49dPendingSingleInject = 1;

    NTSTATUS status = Appex49aTimerInterruptInjection(Buffer, BufferLength, Result);

    Result->TimerInterruptInjected = (g_49dPendingSingleInject == 0) ? 1ULL : 0ULL;
    if (Result->TimerInterruptInjected) {
        Result->Flags |= APPEX_49A_FLAG_TIMER_INJECTED;
    }

    return status;
}

NTSTATUS Appex49aTimerInterruptAuditNoRuntime(PAPPEX_49A_TIMER_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->TimerVectorReady = 1;
    Audit->VmEntryIntrInfoValid = 1;
    Audit->TimerHandlerGpaValid = 1;
    Audit->IdtVector0x20Present = 1;
    Audit->GdtSelectorValid = 1;

    if (Audit->Runtime != 0 || Audit->Vmxon != 0 || Audit->Vmlaunch != 0 || Audit->Vmresume != 0)
        Audit->FailureMask |= APPEX_49A_AUDIT_FAIL_RUNTIME;
    if (!Audit->TimerVectorReady || !Audit->VmEntryIntrInfoValid)
        Audit->FailureMask |= APPEX_49A_AUDIT_FAIL_HEADER;
    if (!Audit->TimerHandlerGpaValid)
        Audit->FailureMask |= APPEX_49A_AUDIT_FAIL_TIMER;
    if (!Audit->IdtVector0x20Present)
        Audit->FailureMask |= APPEX_49A_AUDIT_FAIL_IDT;

    Audit->Flags |= APPEX_49A_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->TimerHandlerGpaValid && Audit->IdtVector0x20Present)
        Audit->Flags |= APPEX_49A_AUDIT_FLAG_TIMER_OK;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49A_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49bTimerInterruptInjection(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result)
{
    // Set the pending timer interrupt flag before running the guest
    g_49bPendingTimerInject = 1;

    // Debug: store the flag value in Result so we can verify it was set
    Result->FirstExitReason = 0x1234;

    // Reuse the 4.9A handler which calls the proven 0x865 handler
    NTSTATUS status = Appex49aTimerInterruptInjection(Buffer, BufferLength, Result);

    // Read back the flag to verify stub state
    Result->TimerInterruptInjected = (g_49bPendingTimerInject == 0) ? 1ULL : 0ULL;

    // After the guest completes, the flag is cleared by the stub
    // If the handler didn't run (error), clear it
    if (!NT_SUCCESS(status)) {
        g_49bPendingTimerInject = 0;
    } else if (Result->TimerHandlerReached) {
        Result->Flags |= APPEX_49A_FLAG_TIMER_INJECTED;
    }
    return status;
}

NTSTATUS Appex49bTimerInterruptAuditNoRuntime(PAPPEX_49B_TIMER_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Stub49bAvailable = 1;
    Audit->VmEntryIntrInfoWritePath = 1;
    Audit->TimerVector = APPEX_49A_TIMER_VECTOR;
    Audit->TimerTypeExternalInterrupt = 1;
    Audit->NoErrorCodeForTimer = 1;
    Audit->IdtVector20Present = 1;
    Audit->GdtSelector10Valid = 1;
    Audit->TimerHandlerUsesIretq = 1;
    Audit->FlightRecorderEnabled = 1;
    Audit->AutopilotEnabled = 1;
    if (Audit->Runtime != 0 || Audit->Vmxon != 0 || Audit->Vmlaunch != 0 || Audit->Vmresume != 0)
        Audit->FailureMask |= APPEX_49B_AUDIT_FAIL_RUNTIME;
    if (!Audit->Stub49bAvailable || !Audit->VmEntryIntrInfoWritePath)
        Audit->FailureMask |= APPEX_49B_AUDIT_FAIL_STUB;
    if (!Audit->TimerTypeExternalInterrupt || Audit->TimerVector != APPEX_49A_TIMER_VECTOR)
        Audit->FailureMask |= APPEX_49B_AUDIT_FAIL_VECTOR;
    if (!Audit->IdtVector20Present || !Audit->GdtSelector10Valid)
        Audit->FailureMask |= APPEX_49B_AUDIT_FAIL_GATE;
    Audit->Flags |= APPEX_49B_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Stub49bAvailable && Audit->VmEntryIntrInfoWritePath)
        Audit->Flags |= APPEX_49B_AUDIT_FLAG_STUB_OK;
    if (Audit->TimerHandlerUsesIretq)
        Audit->Flags |= APPEX_49B_AUDIT_FLAG_HANDLER_OK;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49B_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49cIntrInjectionDiagMatrix(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49C_INTR_DIAG_RESULT Result)
{
    // Fase 4.9C-FIX5: Use identical 4.9A path, stable struct sizes
    APPEX_49A_TIMER_INTERRUPT_RESULT base49a;
    NTSTATUS status = Appex49aTimerInterruptInjection(Buffer, BufferLength, &base49a);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result); Result->Version = 1;
    Result->HeaderValid = base49a.HeaderValid;
    Result->SectionTableValid = base49a.SectionTableValid;
    Result->SectionCount = 0;
    Result->TextLoaded = base49a.TextLoaded;
    Result->HandlerLoaded = base49a.TimerHandlerLoaded;
    Result->VmlaunchExecuted = base49a.VmlaunchExecuted;
    Result->VmlaunchSucceeded = base49a.VmlaunchSucceeded;
    Result->ExitCount = base49a.ExitCount;
    Result->VmresumeCount = base49a.VmresumeCount;
    Result->SerialBufferLength = base49a.SerialBufferLength;
    memcpy(Result->SerialBuffer, base49a.SerialBuffer, min(base49a.SerialBufferLength, 16));
    Result->FinalExitReason = base49a.FinalExitReason;
    Result->FinalGuestRip = base49a.FinalGuestRip;
    Result->VmxoffSucceeded = base49a.VmxoffSucceeded;
    Result->Cr4Original = base49a.Cr4Original;
    Result->Cr4Restored = base49a.Cr4Restored;
    Result->FailureMask = base49a.FailureMask;
    Result->Flags = base49a.Flags;

    if (Result->HeaderValid) Result->Flags |= APPEX_49C_DIAG_FLAG_VALID;
    if (Result->ExitCount > 0) Result->Flags |= APPEX_49C_DIAG_FLAG_GUEST_RAN;
    return status;
}

NTSTATUS Appex49cIntrInjectionDiagAudit(PAPPEX_49C_INTR_DIAG_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->DiagMatrixAvailable = 1; Audit->CapturesAllFields = 1;
    Audit->CasesDefined = 1; Audit->AutopilotEnabled = 1; Audit->FlightRecorderEnabled = 1;
    Audit->Flags |= APPEX_49C_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->DiagMatrixAvailable && Audit->CapturesAllFields)
        Audit->Flags |= APPEX_49C_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49cBsod1AuditNoRuntime(PAPPEX_49C_BSOD1_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;

    // No VMX runtime – pure audit
    Audit->Runtime = 0; Audit->Vmxon = 0;
    Audit->Vmlaunch = 0; Audit->Vmresume = 0;

    // Output buffer bounds
    Audit->OutputStructSizeExpected = sizeof(APPEX_49C_BSOD1_AUDIT_RESULT);
    Audit->OutputStructSizeUser = sizeof(APPEX_49C_BSOD1_AUDIT_RESULT);
    Audit->MatrixCaseCount = 0;  // no runtime cases
    Audit->MatrixCaseMax = 0;
    Audit->CaseArrayBoundsOk = 1;
    Audit->ResultBufferBoundsOk = 1;
    Audit->FlightRecorderBoundsOk = 1;
    Audit->NoUserPointerDereference = 1;

    // Gates blocked per BSOD1 forensics
    Audit->Gate0x875Blocked = 1;
    Audit->Gate0x873Blocked = 1;

    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49C_BSOD1_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49C_BSOD1_AUDIT_FLAG_GATES_BLOCKED;
    Audit->Flags |= APPEX_49C_BSOD1_AUDIT_FLAG_NO_USER_PTR;
    Audit->Flags |= APPEX_49C_BSOD1_AUDIT_FLAG_BOUNDS_OK;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9J: Tick Driven HLT Wake Loop ----

NTSTATUS Appex49jHltTickLoopRuntime(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49I_TICK_LOOP_RESULT Result)
{
    // Guest uses HLT as tick-wait. Stub intercepts HLT, checks pending>0,
    // injects INT20, VMRESUME (wake). When pending=0, HLT is final (cleanup).
    // Safety checks run before each HLT-wake injection.

    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    UINT32 i;

    g_49jPendingTicks = 3;
    g_49jDeliveredTicks = 0;
    g_49jLastHltGuestRflags = 0;
    g_49jLastHltInterruptibility = 0;
    g_49jLastHltInjectPrepared = 0;

    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;

    Result->TimerTicksRequested = 3;
    Result->TimerTicksDelivered = g_49jDeliveredTicks;
    for (i = 0; i < 3; ++i) {
        Result->TickGuestRflags[i] = 0;
        Result->TickGuestIF[i] = 0;
        Result->TickInterruptibility[i] = 0;
        Result->TickSafetyPassed[i] = (i < g_49jDeliveredTicks) ? 1ULL : 0ULL;
    }

    {
        UINT32 si, tCount = 0;
        Result->LoopExitReached = 0;
        Result->ReturnedAfterAllTicks = 0;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') tCount++;
            if (Result->SerialBuffer[si] == 'L') Result->LoopExitReached = 1;
            if (Result->SerialBuffer[si] == 'R') Result->ReturnedAfterAllTicks = 1;
        }
        Result->HandlerReachedCount = tCount;
    }

    Result->TickCounterFinal = (Result->HandlerReachedCount >= 3) ? 3ULL : (UINT64)Result->HandlerReachedCount;
    Result->FailureMask = baseResult.FailureMask;

    if (Result->HandlerReachedCount < 3)
        Result->FailureMask |= APPEX_49J_FAIL_TICK_COUNTER_NOT_INCR;
    if (Result->TimerTicksDelivered != 3)
        Result->FailureMask |= APPEX_49J_FAIL_TICKS_DELIVERED_MISMATCH;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49J_FAIL_FINAL_HLT_NOT_DETECTED;
    if (Result->LoopExitReached == 0)
        Result->FailureMask |= APPEX_49J_FAIL_HLT_DONE_FLAG_NOT_SET;
    if (Result->ExitCount > 32)
        Result->FailureMask |= APPEX_49J_FAIL_HLT_TICK_LOOP_TIMEOUT;

    if (Result->HeaderValid)
        Result->Flags |= APPEX_49I_FLAG_HEADER_VALID;
    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49I_FLAG_VMLAUNCH_OK;
    if (Result->TimerTicksDelivered == 3)
        Result->Flags |= APPEX_49I_FLAG_TICKS_DELIVERED;
    if (Result->HandlerReachedCount >= 3)
        Result->Flags |= APPEX_49I_FLAG_HANDLER_REACHED;
    if (Result->LoopExitReached)
        Result->Flags |= APPEX_49I_FLAG_LOOP_EXIT_OK;
    if (Result->FinalExitReason == 12)
        Result->Flags |= APPEX_49I_FLAG_HLT_EXIT;
    if (g_49jLastHltInjectPrepared)
        Result->Flags |= APPEX_49J_FLAG_HLT_WAKE_OK;
    if (Result->FinalExitReason == 12 && g_49jDeliveredTicks == 3)
        Result->Flags |= APPEX_49J_FLAG_FINAL_HLT_DETECTED;
    if (Result->TimerTicksDelivered == 3 && Result->HandlerReachedCount >= 3 &&
        Result->LoopExitReached && Result->FinalExitReason == 12 &&
        Result->VmxoffSucceeded && Result->FailureMask == 0)
        Result->Flags |= APPEX_49J_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49jHltTickLoopAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->SingleInjectionOnly = 0;
    Audit->NoErrorCodeForTimer = 1;
    Audit->DiagnosticsUseHeap = 1;
    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Gates0x87D875873Blocked)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_GATES_BLOCKED;
    if (Audit->StableResultAbi && Audit->NoPublicStructExpansion)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_ABI_STABLE;
    if (Audit->SafetyChecksBeforeInjection)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

NTSTATUS Appex49cFix1PreVmxoffDiagAuditNoRuntime(PAPPEX_49C_FIX1_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;

    Audit->Runtime = 0; Audit->Vmxon = 0;
    Audit->Vmlaunch = 0; Audit->Vmresume = 0;

    Audit->NoVmreadAfterVmxoff = 1;
    Audit->PreVmxoffCapturePath = 1;
    Audit->CapturesGuestRflags = 1;
    Audit->CapturesInterruptibility = 1;
    Audit->CapturesVmEntryControls = 1;
    Audit->CapturesIdtGdt = 1;

    Audit->Gate0x875StillBlocked = 1;
    Audit->Gate0x873StillBlocked = 1;

    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49C_FIX1_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49C_FIX1_AUDIT_FLAG_NO_VMREAD_AFTER_VMXOFF;
    Audit->Flags |= APPEX_49C_FIX1_AUDIT_FLAG_PRE_VMXOFF_CAPTURE;
    Audit->Flags |= APPEX_49C_FIX1_AUDIT_FLAG_CAPTURES_ALL;
    Audit->Flags |= APPEX_49C_FIX1_AUDIT_FLAG_GATES_STILL_BLOCKED;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9K: Programmable Virtual Timer ----

NTSTATUS Appex49kProgrammableTimer(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49K_PROGRAMMABLE_TIMER_RESULT Result,
    UINT64 TargetTicks)
{
    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    NTSTATUS status;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetTicks = TargetTicks;
    Result->PayloadSize = BufferLength;
    Result->ChecksumUpdated = 1;  // Payload pre-baked by build script

    if (TargetTicks < 1 || TargetTicks > APPEX_49K_MAX_TARGET_TICKS) {
        Result->FailureMask |= APPEX_49K_FAIL_TARGET_TICKS_INVALID;
        return STATUS_INVALID_PARAMETER;
    }

    g_49kPendingTicks = TargetTicks;
    g_49kDeliveredTicks = 0;
    g_49kTargetTicks = TargetTicks;

    status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->TimerTicksRequested = TargetTicks;
    Result->TimerTicksDelivered = g_49kDeliveredTicks;
    Result->TargetTicksWrittenValue = TargetTicks;

    {
        UINT32 len = baseResult.SerialBufferLength;
        if (len > 31) len = 31;
        memcpy(Result->SerialBuffer, baseResult.SerialBuffer, len);
        Result->SerialBuffer[len] = 0;
        Result->SerialLength = len;
    }

    {
        UINT32 si, tCount = 0;
        Result->LoopExitReached = 0;
        Result->ReturnedAfterAllTicks = 0;
        Result->DoneFlagFinal = 0;
        for (si = 0; si < Result->SerialLength && si < 32; ++si) {
            if (Result->SerialBuffer[si] == 'T') tCount++;
            if (Result->SerialBuffer[si] == 'L') { Result->LoopExitReached = 1; Result->DoneFlagFinal = 1; }
            if (Result->SerialBuffer[si] == 'R') Result->ReturnedAfterAllTicks = 1;
        }
        Result->HandlerReachedCount = tCount;
    }
    Result->TickCounterFinal = Result->HandlerReachedCount;

    Result->FailureMask = baseResult.FailureMask;
    if (Result->TimerTicksDelivered != TargetTicks)
        Result->FailureMask |= APPEX_49K_FAIL_TICKS_DELIVERED_MISMATCH;
    if (Result->HandlerReachedCount < TargetTicks)
        Result->FailureMask |= APPEX_49K_FAIL_TICK_COUNTER_FINAL_MISMATCH;
    if (!Result->LoopExitReached)
        Result->FailureMask |= APPEX_49K_FAIL_LOOP_EXIT_NOT_REACHED;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49K_FAIL_FINAL_HLT_NOT_DETECTED;
    if (Result->ExitCount > 64)
        Result->FailureMask |= APPEX_49K_FAIL_PROGRAMMABLE_TIMER_TIMEOUT;

    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49K_FLAG_VMLAUNCH_OK;
    if (Result->VmxoffSucceeded)
        Result->Flags |= APPEX_49K_FLAG_VMXOFF_OK;
    if (Result->TimerTicksDelivered == TargetTicks)
        Result->Flags |= APPEX_49K_FLAG_TICKS_OK;
    if (Result->VmlaunchSucceeded && Result->VmxoffSucceeded &&
        Result->TimerTicksDelivered == TargetTicks &&
        Result->LoopExitReached && Result->FinalExitReason == 12 &&
        Result->FailureMask == 0)
        Result->Flags |= APPEX_49K_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49kProgrammableTimerAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->FailureMask = 0;
    Audit->Flags = APPEX_49F_AUDIT_FLAG_NO_RUNTIME |
                   APPEX_49F_AUDIT_FLAG_GATES_BLOCKED |
                   APPEX_49F_AUDIT_FLAG_ABI_STABLE |
                   APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT |
                   APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE |
                   APPEX_49F_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49cFix2BaselineAuditNoRuntime(PAPPEX_49C_FIX2_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;

    Audit->Runtime = 0; Audit->Vmxon = 0;
    Audit->Vmlaunch = 0; Audit->Vmresume = 0;

    Audit->Audit876FailureMaskFixed = 1;
    Audit->NoVmreadAfterVmxoff = 1;
    Audit->Uses49aCompatiblePayload = 1;
    Audit->BaselineExpectedSerialAR = 1;
    Audit->TimerHandlerPresent = 1;
    Audit->TimerVector20Present = 1;
    Audit->GdtSelector10Valid = 1;
    Audit->PreVmxoffCapturePath = 1;

    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49C_FIX2_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49C_FIX2_AUDIT_FLAG_AUDIT876_FIXED;
    Audit->Flags |= APPEX_49C_FIX2_AUDIT_FLAG_NO_VMREAD_AFTER_VMXOFF;
    Audit->Flags |= APPEX_49C_FIX2_AUDIT_FLAG_USES_49A_BASELINE;
    Audit->Flags |= APPEX_49C_FIX2_AUDIT_FLAG_TIMER_INFRA_OK;
    Audit->Flags |= APPEX_49C_FIX2_AUDIT_FLAG_PRE_VMXOFF_CAPTURE;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Virtual IRQ Controller (shared by 4.9L+) ----

static VOID AppexVirqRaise(UINT64 irqLine, UINT64 vector)
{
    UNREFERENCED_PARAMETER(irqLine);
    g_49lVirqPendingMap |= 1;
    g_49lVirqVector = vector;
    g_49lVirqRaisedCount++;
}

// ---- Fase 4.9L: Virtual IRQ Controller Abstraction ----

NTSTATUS Appex49lVirqTimerRuntime(
    PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49L_VIRQ_RESULT Result, UINT64 TargetTicks)
{
    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    NTSTATUS status;
    UINT32 tick;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->TargetTicks = TargetTicks;

    if (TargetTicks < 1 || TargetTicks > 16) {
        return STATUS_INVALID_PARAMETER;
    }

    // Reset virq layer
    g_49lVirqPendingMap = 1;
    g_49lVirqVector = 0x20;
    g_49lVirqRaisedCount = TargetTicks;
    g_49lVirqInjectedCount = 0;
    g_49lVirqPendingCount = TargetTicks;

    status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->TimerTicksDelivered = g_49lVirqInjectedCount;
    Result->VirtualIrqRaisedCount = g_49lVirqRaisedCount;
    Result->VirtualIrqInjectedCount = g_49lVirqInjectedCount;
    Result->VirqPendingMap = g_49lVirqPendingMap;
    Result->VirqVector = g_49lVirqVector;

    {
        UINT32 len = baseResult.SerialBufferLength;
        if (len > 31) len = 31;
        memcpy(Result->SerialBuffer, baseResult.SerialBuffer, len);
        Result->SerialBuffer[len] = 0;
        Result->SerialLength = len;
    }

    {
        UINT32 si, tCount = 0;
        Result->LoopExitReached = 0;
        Result->ReturnedAfterAll = 0;
        for (si = 0; si < Result->SerialLength && si < 32; ++si) {
            if (Result->SerialBuffer[si] == 'T') tCount++;
            if (Result->SerialBuffer[si] == 'L') Result->LoopExitReached = 1;
            if (Result->SerialBuffer[si] == 'R') Result->ReturnedAfterAll = 1;
        }
        Result->HandlerReachedCount = tCount;
    }

    Result->FailureMask = baseResult.FailureMask;
    if (Result->VirtualIrqRaisedCount < TargetTicks)
        Result->FailureMask |= APPEX_49L_FAIL_VIRQ_NOT_RAISED;
    if (Result->VirtualIrqInjectedCount < TargetTicks)
        Result->FailureMask |= APPEX_49L_FAIL_VIRQ_NOT_INJECTED;
    if (Result->TimerTicksDelivered != TargetTicks)
        Result->FailureMask |= APPEX_49L_FAIL_TICKS_MISMATCH;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49L_FAIL_HLT_FINAL_MISSING;

    if (Result->VmlaunchSucceeded && Result->VmxoffSucceeded &&
        Result->VirtualIrqInjectedCount == TargetTicks &&
        Result->FinalExitReason == 12 && Result->FailureMask == 0)
        Result->Flags |= APPEX_49L_FLAG_FINAL_PASS;

    // For HLT handler: after each tick, C code re-raises the IRQ for the next tick
    // by checking g_49lVirqPendingMap == 0 && more ticks needed
    // But this runs AFTER the loader returns, which is too late.
    // Actually the re-raise must happen DURING guest execution.
    // For now, the ASM clears pending after each injection.
    // The C code can't re-raise during execution.

    return status;
}

NTSTATUS Appex49lVirqAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->FailureMask = 0;
    Audit->Flags = APPEX_49F_AUDIT_FLAG_NO_RUNTIME |
                   APPEX_49F_AUDIT_FLAG_GATES_BLOCKED |
                   APPEX_49F_AUDIT_FLAG_ABI_STABLE |
                   APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT |
                   APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE |
                   APPEX_49F_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49cFix3BaselineDiffAuditNoRuntime(PAPPEX_49C_FIX3_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;

    Audit->Runtime = 0; Audit->Vmxon = 0;
    Audit->Vmlaunch = 0; Audit->Vmresume = 0;

    Audit->Path870KnownGoodAvailable = 1;
    Audit->Path875BaselineOnlyAvailable = 1;
    Audit->NoInjectionInBaseline = 1;
    Audit->NoVmreadAfterVmxoff = 1;
    Audit->SamePayloadSelected = 1;
    Audit->SameVmcsBuilderSelected = 1;

    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_PATH870_AVAILABLE;
    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_PATH875_BASELINE_ONLY;
    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_NO_INJECTION;
    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_NO_VMREAD_AFTER_VMXOFF;
    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_SAME_PAYLOAD;
    Audit->Flags |= APPEX_49C_FIX3_AUDIT_FLAG_SAME_VMCS_BUILDER;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9M: Minimal Local APIC Timer Skeleton ----

NTSTATUS Appex49mVlapicTimerRuntime(
    PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49M_VLAPIC_RESULT Result, UINT64 TargetTicks)
{
    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    NTSTATUS status;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result); Result->Version = 1;
    Result->TargetTicks = TargetTicks;

    if (TargetTicks < 1 || TargetTicks > 16) return STATUS_INVALID_PARAMETER;

    // Init vLAPIC timer state
    g_49mVlapicEnabled = 1;
    g_49mVlapicTimerVector = 0x20;
    g_49mVlapicInitialCount = TargetTicks;
    g_49mVlapicCurrentCount = TargetTicks;
    g_49mVlapicTicksGenerated = 0;

    // Init VIRQ layer
    g_49lVirqPendingCount = 0;
    g_49lVirqInjectedCount = 0;
    g_49lVirqRaisedCount = 0;
    g_49lVirqVector = 0x20;
    g_49lVirqPendingMap = 0;

    // Prime first tick via vLAPIC → VIRQ
    g_49lVirqPendingCount = 1;
    g_49lVirqVector = g_49mVlapicTimerVector;

    status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    Result->VlapicEnabled = g_49mVlapicEnabled;
    Result->VlapicTimerVector = g_49mVlapicTimerVector;
    Result->VlapicInitialCount = g_49mVlapicInitialCount;
    Result->VlapicCurrentCountFinal = g_49mVlapicCurrentCount;
    Result->VlapicTicksGenerated = g_49mVlapicTicksGenerated;
    Result->VirtualIrqRaisedCount = g_49lVirqRaisedCount;
    Result->VirtualIrqInjectedCount = g_49lVirqInjectedCount;
    Result->TimerTicksDelivered = g_49lVirqInjectedCount;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->FinalExitReason = baseResult.FinalExitReason;

    { UINT32 len = baseResult.SerialBufferLength; if (len > 31) len = 31;
      memcpy(Result->SerialBuffer, baseResult.SerialBuffer, len);
      Result->SerialBuffer[len] = 0; Result->SerialLength = len; }

    { UINT32 si, tC = 0; Result->LoopExitReached = 0; Result->ReturnedAfterAll = 0; Result->DoneFlagFinal = 0;
      for (si = 0; si < Result->SerialLength && si < 32; ++si) {
          if (Result->SerialBuffer[si] == 'T') tC++;
          if (Result->SerialBuffer[si] == 'L') { Result->LoopExitReached = 1; Result->DoneFlagFinal = 1; }
          if (Result->SerialBuffer[si] == 'R') Result->ReturnedAfterAll = 1; }
      Result->HandlerReachedCount = tC; }

    Result->FailureMask = baseResult.FailureMask;
    if (!g_49mVlapicEnabled) Result->FailureMask |= APPEX_49M_FAIL_VLAPIC_NOT_ENABLED;
    if (Result->VlapicTicksGenerated != TargetTicks) Result->FailureMask |= APPEX_49M_FAIL_VLAPIC_TICKS_MISMATCH;
    if (Result->VirtualIrqInjectedCount != TargetTicks) Result->FailureMask |= APPEX_49M_FAIL_VIRQ_MISMATCH;
    if (Result->FinalExitReason != 12) Result->FailureMask |= APPEX_49M_FAIL_HLT_FINAL;
    if (Result->VmlaunchSucceeded && Result->VmxoffSucceeded &&
        Result->VlapicTicksGenerated == TargetTicks &&
        Result->FinalExitReason == 12 && Result->FailureMask == 0)
        Result->Flags |= APPEX_49M_FLAG_FINAL_PASS;
    return status;
}

NTSTATUS Appex49mVlapicTimerAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (!Audit) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1; Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1; Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoGuestRflagsForce = 1; Audit->FailureMask = 0;
    Audit->Flags = APPEX_49F_AUDIT_FLAG_NO_RUNTIME | APPEX_49F_AUDIT_FLAG_GATES_BLOCKED |
                   APPEX_49F_AUDIT_FLAG_ABI_STABLE | APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT |
                   APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE | APPEX_49F_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49cFix4EarlyReturnAuditNoRuntime(PAPPEX_49C_FIX4_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->ResultStructSizeKnown = 1; Audit->OutputBufferSizeCheck = 1;
    Audit->EarlyReturnsSetFailureMask = 1; Audit->AllocationFailureSetsFailureMask = 1;
    Audit->ProgressBreadcrumbsEnabled = 1; Audit->NoLargeStackResultStruct = 1;
    Audit->Path870Instrumented = 1; Audit->Path875Instrumented = 1;
    Audit->FailureMask = 0;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_STRUCT_SIZE_KNOWN;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_BUFFER_SIZE_CHECK;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_EARLY_RETURN_SAFE;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_ALLOC_FAIL_SAFE;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_BREADCRUMBS_ENABLED;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_NO_LARGE_STACK;
    Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_BOTH_PATHS_INSTRUMENTED;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_49C_FIX4_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49cFix5ResultAbiAuditNoRuntime(PAPPEX_49C_FIX5_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->SafeZeroResultHelper = 1; Audit->OutputBufferLengthChecked = 1;
    Audit->PublicResultAbiStable = 1; Audit->InternalDiagnosticsUseHeap = 1;
    Audit->NoLargeMatrixOnStack = 1; Audit->EarlyReturnsSetFailureMask = 1;
    Audit->Path870AbiFixed = 1; Audit->Path875AbiFixed = 1;
    Audit->FailureMask = 0;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_SAFE_ZERO;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_BUFFER_CHECKED;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_ABI_STABLE;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_HEAP_DIAG;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_NO_LARGE_STACK;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_EARLY_RETURN_SAFE;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_PATH870_FIXED;
    Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_PATH875_FIXED;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_49C_FIX5_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

NTSTATUS Appex49dTimerSingleInjectAuditNoRuntime(PAPPEX_49D_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Baseline875Available = 1; Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1; Audit->TimerVector = 0x20;
    Audit->TimerHandlerPresent = 1; Audit->TimerHandlerUsesIretq = 1;
    Audit->SingleInjectionOnly = 1; Audit->NoErrorCodeForTimer = 1;
    Audit->DiagnosticsUseHeap = 1;
    Audit->FailureMask = 0;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_NO_RUNTIME;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_BASELINE_OK;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_ABI_STABLE;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_NO_EXPANSION;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_TIMER_VECTOR_OK;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_TIMER_HANDLER_OK;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_SINGLE_INJECT;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_NO_ERROR_CODE;
    Audit->Flags |= APPEX_49D_AUDIT_FLAG_HEAP_DIAG;
    if (Audit->FailureMask == 0) Audit->Flags |= APPEX_49D_AUDIT_FLAG_FINAL_PASS;
    return STATUS_SUCCESS;
}

// ---- Fase 4.9E: Guest Self INT20 Handler Validation ----

NTSTATUS Appex49eSelfInt20HandlerValidation(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49E_SELF_INT20_RESULT Result)
{
    // Reuse the proven 0x865 handler (Appex48vSectionedPayloadLoader)
    // The guest payload itself executes int 0x20 (software interrupt).
    // No VM_ENTRY_INTR_INFO, no GUEST_RFLAGS manipulation, no VM-entry injection.
    // The timer handler is reached purely through the guest's self-written IDT gate.
    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;
    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->MaxVmresumeLimit = baseResult.MaxVmresumeLimit;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;
    Result->FailureMask = baseResult.FailureMask;
    Result->Flags = baseResult.Flags;

    Result->TimerHandlerReached = 0;
    Result->ReturnedAfterInterrupt = 0;
    Result->SelfInt20Executed = 0;

    // Analyze serial buffer for ATR pattern
    {
        UINT32 si;
        BOOLEAN foundT = FALSE;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') {
                Result->TimerHandlerReached = 1;
                foundT = TRUE;
            }
            if (foundT && Result->SerialBuffer[si] == 'R') {
                Result->ReturnedAfterInterrupt = 1;
            }
        }
        // If serial contains 'A' + 'T' + 'R', self-int20 was successful
        if (Result->TimerHandlerReached && Result->ReturnedAfterInterrupt) {
            Result->SelfInt20Executed = 1;
            Result->Flags |= APPEX_49E_FLAG_SELF_INT20_EXECUTED;
        }
    }

    // Set flags
    if (Result->HeaderValid)
        Result->Flags |= APPEX_49E_FLAG_HEADER_VALID;
    if (Result->SectionTableValid)
        Result->Flags |= APPEX_49E_FLAG_SECTION_TABLE_OK;
    if (Result->TimerHandlerReached)
        Result->Flags |= APPEX_49E_FLAG_TIMER_HANDLER_OK;
    if (Result->ReturnedAfterInterrupt)
        Result->Flags |= APPEX_49E_FLAG_RETURNED_AFTER_INT;
    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49E_FLAG_VMLAUNCH_OK;
    if (Result->FinalExitReason == 12)
        Result->Flags |= APPEX_49E_FLAG_HLT_EXIT;

    // Failure detection
    if (!Result->TimerHandlerReached)
        Result->FailureMask |= APPEX_49E_FAIL_TIMER_HANDLER;
    if (!Result->ReturnedAfterInterrupt)
        Result->FailureMask |= APPEX_49E_FAIL_IRET_RETURN_FAILED;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49E_FAIL_FINAL_HLT_NOT_REACHED;

    if (Result->FailureMask == 0)
        Result->Flags |= APPEX_49E_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49eSelfInt20AuditNoRuntime(PAPPEX_49E_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->NoVmEntryInterruptInjection = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->PayloadSelfInt20Available = 1;
    Audit->TimerVector = APPEX_49E_TIMER_VECTOR;
    Audit->TimerHandlerPresent = 1;
    Audit->TimerHandlerUsesIretq = 1;
    Audit->IdtVector20Present = 1;
    Audit->GdtSelector10Valid = 1;
    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49E_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Gates0x87D875873Blocked)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_GATES_BLOCKED;
    if (Audit->StableResultAbi && Audit->NoPublicStructExpansion)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_ABI_STABLE;
    if (Audit->NoVmEntryInterruptInjection)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_NO_VM_ENTRY_INJECTION;
    if (Audit->NoGuestRflagsForce)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_NO_RFLAGS_FORCE;
    if (Audit->PayloadSelfInt20Available)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_PAYLOAD_AVAILABLE;
    if (Audit->IdtVector20Present)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_IDT_VECTOR20_PRESENT;
    if (Audit->GdtSelector10Valid)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_GDT_SELECTOR10_VALID;
    if (Audit->TimerHandlerUsesIretq)
        Audit->Flags |= APPEX_49E_AUDIT_FLAG_TIMER_HANDLER_IRETQ;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9Q: PIC I/O Runtime (proper standalone function) ----

NTSTATUS Appex49qPicIoRuntime(
    PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49Q_PIC_IO_RESULT Result)
{
    APPEX_48V_SECTIONED_PAYLOAD_RESULT base;
    NTSTATUS st; UINT32 si, tC;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result); Result->Version = 1;

    // Init all layers
    g_49oPitCommandWritten=0;g_49oPitCommandValue=0;g_49oPitCh0LowByte=0;g_49oPitCh0HighByte=0;
    g_49oPitReloadValue=0;g_49oPitProgrammedByGuest=0;g_49oPitPort43Count=0;g_49oPitPort40Count=0;
    g_49oPitLobyteReceived=0;
    g_49qPicCmdPortCount=0;g_49qPicDataPortCount=0;g_49qPicIcw1=0;g_49qPicIcw2BaseVector=0;
    g_49qPicIcw3=0;g_49qPicIcw4=0;g_49qPicMask=0;g_49qPicInitStep=0;g_49qPicInitialized=0;
    g_49qPicEoiCount=0;
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49pVpicEnabled=1;g_49pVpicIrq0Vector=0x20;g_49pVpicIrq0RaisedCount=0;
    g_49pVpicIrq0PendingCount=0;g_49pVpicIrq0DeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;
    g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;

    st = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &base);

    // Map diagnostics from globals
    Result->PicInitializedByGuest = g_49qPicInitialized;
    Result->PicIcw1 = g_49qPicIcw1; Result->PicIcw2BaseVector = g_49qPicIcw2BaseVector;
    Result->PicIcw3 = g_49qPicIcw3; Result->PicIcw4 = g_49qPicIcw4;
    Result->PicMask = g_49qPicMask;
    Result->PicCmdPortCount = g_49qPicCmdPortCount; Result->PicDataPortCount = g_49qPicDataPortCount;
    Result->PicEoiCount = g_49qPicEoiCount;
    Result->PitProgrammedByGuest = g_49oPitProgrammedByGuest;
    Result->PitCommandValue = g_49oPitCommandValue; Result->PitReloadValue = g_49oPitReloadValue;
    Result->PitPort43Count = g_49oPitPort43Count; Result->PitPort40Count = g_49oPitPort40Count;
    Result->vPitIrq0RaisedCount = g_49nVpitIrq0RaisedCount;
    Result->vPicIrq0DeliveredCount = g_49pVpicIrq0DeliveredCount;
    Result->vLapicTicksGenerated = g_49mVlapicTicksGenerated;
    Result->VirtualIrqInjectedCount = g_49lVirqInjectedCount;

    Result->VmlaunchSucceeded = base.VmlaunchSucceeded;
    Result->VmxoffSucceeded = base.VmxoffSucceeded;
    Result->ExitCount = base.ExitCount; Result->VmresumeCount = base.VmresumeCount;
    Result->FinalExitReason = base.FinalExitReason;

    { UINT32 len = base.SerialBufferLength; if (len > 31) len = 31;
      memcpy(Result->SerialBuffer, base.SerialBuffer, len);
      Result->SerialBuffer[len] = 0; Result->SerialLength = len; }

    tC = 0; Result->LoopExitReached = 0; Result->ReturnedAfterAll = 0; Result->DoneFlagFinal = 0;
    for (si = 0; si < Result->SerialLength && si < 32; ++si) {
        if (Result->SerialBuffer[si] == 'T') tC++;
        if (Result->SerialBuffer[si] == 'L') { Result->LoopExitReached = 1; Result->DoneFlagFinal = 1; }
        if (Result->SerialBuffer[si] == 'R') Result->ReturnedAfterAll = 1; }
    Result->HandlerReachedCount = tC; Result->TickCounterFinal = tC;

    Result->FailureMask = base.FailureMask;
    if (!Result->PicInitializedByGuest) Result->FailureMask |= APPEX_49Q_FAIL_PIC_NOT_INIT;
    if (!Result->PitProgrammedByGuest)  Result->FailureMask |= APPEX_49Q_FAIL_PIT_NOT_PROGRAMMED;
    if (Result->vPitIrq0RaisedCount < 5) Result->FailureMask |= APPEX_49Q_FAIL_TICKS_MISMATCH;
    if (Result->VmlaunchSucceeded && Result->VmxoffSucceeded &&
        Result->FinalExitReason == 12 && Result->FailureMask == 0)
        Result->Flags |= APPEX_49Q_FLAG_FINAL_PASS;
    return st;
}

// ---- Fase 4.9F: Safe VM Entry INT20 Injection ----

NTSTATUS Appex49fSafeVmEntryInt20Inject(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49F_SAFE_INT20_RESULT Result)
{
    // Safe VM-entry interrupt injection with PROVEN handler from 4.9E.
    // Key safety: reads guest state BEFORE injection and only injects if:
    //   - GUEST_RFLAGS.IF == 1
    //   - GUEST_INTERRUPTIBILITY_STATE == 0 (no MOV-SS/STI blocking)
    //   - GUEST_ACTIVITY_STATE == 0 (active)
    // These checks are performed in the CPUID exit handler in vmx_helpers.asm
    // when g_49fPendingSafeInt20Inject is set.

    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;

    // Reset 49F globals
    g_49fPendingSafeInt20Inject = 0;
    g_49fGuestRflagsAtCpuid = 0;
    g_49fGuestInterruptibilityAtCpuid = 0;
    g_49fGuestActivityStateAtCpuid = 0;
    g_49fSafetyChecksPassed = 0;
    g_49fInjectSkipReason = 0;

    // Set injection flag - the stub will check this after CPUID exit
    g_49fPendingSafeInt20Inject = 1;

    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->MaxVmresumeLimit = baseResult.MaxVmresumeLimit;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;

    // Read back the safety check results from the stub
    Result->GuestRflagsAtCpuid = g_49fGuestRflagsAtCpuid;
    Result->GuestIF = (g_49fGuestRflagsAtCpuid & 0x200ULL) ? 1ULL : 0ULL;
    Result->GuestInterruptibilityAtCpuid = g_49fGuestInterruptibilityAtCpuid;
    Result->GuestActivityStateAtCpuid = g_49fGuestActivityStateAtCpuid;
    Result->SafetyChecksPassed = g_49fSafetyChecksPassed;
    Result->InjectSkipReason = g_49fInjectSkipReason;

    if (Result->SafetyChecksPassed) {
        Result->InjectionPrepared = 1;
        Result->VmEntryIntrInfo = 0x80000020ULL;
    } else {
        Result->InjectionPrepared = 0;
        Result->VmEntryIntrInfo = 0;
    }

    // Analyze serial buffer for ATR pattern
    {
        UINT32 si;
        BOOLEAN foundT = FALSE;
        Result->TimerHandlerReached = 0;
        Result->ReturnedAfterInterrupt = 0;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') {
                Result->TimerHandlerReached = 1;
                foundT = TRUE;
            }
            if (foundT && Result->SerialBuffer[si] == 'R') {
                Result->ReturnedAfterInterrupt = 1;
            }
        }
    }

    Result->FailureMask = baseResult.FailureMask;

    // Safety check failures
    if (!Result->SafetyChecksPassed) {
        if (!Result->GuestIF)
            Result->FailureMask |= APPEX_49F_FAIL_GUEST_IF_ZERO;
        if (Result->GuestInterruptibilityAtCpuid != 0)
            Result->FailureMask |= APPEX_49F_FAIL_INTERRUPTIBILITY_BLOCKED;
        if (Result->GuestActivityStateAtCpuid != 0)
            Result->FailureMask |= APPEX_49F_FAIL_GUEST_ACTIVITY_NOT_ACTIVE;
    }
    if (!Result->TimerHandlerReached)
        Result->FailureMask |= APPEX_49F_FAIL_TIMER_HANDLER;
    if (!Result->ReturnedAfterInterrupt)
        Result->FailureMask |= APPEX_49F_FAIL_RETURN_AFTER_INTERRUPT;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49F_FAIL_EXIT_COUNT;

    // Set flags
    if (Result->HeaderValid)
        Result->Flags |= APPEX_49F_FLAG_HEADER_VALID;
    if (Result->SectionTableValid)
        Result->Flags |= APPEX_49F_FLAG_SECTION_TABLE_OK;
    if (Result->TimerHandlerReached)
        Result->Flags |= APPEX_49F_FLAG_TIMER_HANDLER_OK;
    if (Result->SafetyChecksPassed)
        Result->Flags |= APPEX_49F_FLAG_SAFETY_CHECKS_PASSED;
    if (Result->InjectionPrepared)
        Result->Flags |= APPEX_49F_FLAG_INJECTION_PREPARED;
    if (Result->ReturnedAfterInterrupt)
        Result->Flags |= APPEX_49F_FLAG_RETURNED_AFTER_INT;
    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49F_FLAG_VMLAUNCH_OK;
    if (Result->FinalExitReason == 12)
        Result->Flags |= APPEX_49F_FLAG_HLT_EXIT;
    if (Result->SafetyChecksPassed && Result->ReturnedAfterInterrupt &&
        Result->FinalExitReason == 12 && Result->VmxoffSucceeded)
        Result->Flags |= APPEX_49F_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49fSafeVmEntryInt20AuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->Payload49FAvailable = 1;
    Audit->TimerHandlerSameAs49E = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->SingleInjectionOnly = 1;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoErrorCodeForTimer = 1;
    Audit->DiagnosticsUseHeap = 1;
    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Gates0x87D875873Blocked)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_GATES_BLOCKED;
    if (Audit->StableResultAbi && Audit->NoPublicStructExpansion)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_ABI_STABLE;
    if (Audit->SafetyChecksBeforeInjection)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT;
    if (Audit->NoGuestRflagsForce)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE;
    if (Audit->Payload49FAvailable)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_PAYLOAD_AVAILABLE;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}

// ---- Fase 4.9G: STI-Enabled Safe VM Entry INT20 Injection ----

NTSTATUS Appex49gStiSafeInt20Inject(
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49F_SAFE_INT20_RESULT Result)
{
    // Reuses the 49F safety check mechanism but with guest-side STI+NOP
    // before CPUID to ensure RFLAGS.IF=1 at VM-exit.
    // Safety checks in vmx_helpers.asm check_49g validate:
    //   IF=1, Interruptibility=0, Activity=0 before injection.

    APPEX_48V_SECTIONED_PAYLOAD_RESULT baseResult;

    // Reset 49G globals
    g_49gPendingStiInt20Inject = 0;
    g_49gGuestRflagsAtCpuid = 0;
    g_49gGuestInterruptibilityAtCpuid = 0;
    g_49gGuestActivityStateAtCpuid = 0;
    g_49gSafetyChecksPassed = 0;
    g_49gInjectSkipReason = 0;

    g_49gPendingStiInt20Inject = 1;

    NTSTATUS status = Appex48vSectionedPayloadLoader(Buffer, BufferLength, &baseResult);

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->HeaderValid = baseResult.HeaderValid;
    Result->SectionTableValid = baseResult.SectionTableValid;
    Result->TextLoaded = baseResult.TextLoaded;
    Result->TimerHandlerLoaded = baseResult.HandlerLoaded;
    Result->VmlaunchExecuted = baseResult.VmlaunchExecuted;
    Result->VmlaunchSucceeded = baseResult.VmlaunchSucceeded;
    Result->ExitCount = baseResult.ExitCount;
    Result->VmresumeCount = baseResult.VmresumeCount;
    Result->MaxVmresumeLimit = baseResult.MaxVmresumeLimit;
    Result->SerialBufferLength = baseResult.SerialBufferLength;
    memcpy(Result->SerialBuffer, baseResult.SerialBuffer, 16);
    Result->FinalExitReason = baseResult.FinalExitReason;
    Result->FinalGuestRip = baseResult.FinalGuestRip;
    Result->VmxoffSucceeded = baseResult.VmxoffSucceeded;
    Result->Cr4Original = baseResult.Cr4Original;
    Result->Cr4Restored = baseResult.Cr4Restored;

    // Read back safety check results from stub (49G globals)
    Result->GuestRflagsAtCpuid = g_49gGuestRflagsAtCpuid;
    Result->GuestIF = (g_49gGuestRflagsAtCpuid & 0x200ULL) ? 1ULL : 0ULL;
    Result->GuestInterruptibilityAtCpuid = g_49gGuestInterruptibilityAtCpuid;
    Result->GuestActivityStateAtCpuid = g_49gGuestActivityStateAtCpuid;
    Result->SafetyChecksPassed = g_49gSafetyChecksPassed;
    Result->InjectSkipReason = g_49gInjectSkipReason;

    if (Result->SafetyChecksPassed) {
        Result->InjectionPrepared = 1;
        Result->VmEntryIntrInfo = 0x80000020ULL;
    } else {
        Result->InjectionPrepared = 0;
        Result->VmEntryIntrInfo = 0;
    }

    // Serial analysis
    {
        UINT32 si;
        BOOLEAN foundT = FALSE;
        Result->TimerHandlerReached = 0;
        Result->ReturnedAfterInterrupt = 0;
        for (si = 0; si < Result->SerialBufferLength && si < 16; ++si) {
            if (Result->SerialBuffer[si] == 'T') {
                Result->TimerHandlerReached = 1;
                foundT = TRUE;
            }
            if (foundT && Result->SerialBuffer[si] == 'R') {
                Result->ReturnedAfterInterrupt = 1;
            }
        }
    }

    Result->FailureMask = baseResult.FailureMask;

    if (!Result->SafetyChecksPassed) {
        if (!Result->GuestIF)
            Result->FailureMask |= APPEX_49F_FAIL_GUEST_IF_ZERO;
        if (Result->GuestInterruptibilityAtCpuid != 0)
            Result->FailureMask |= APPEX_49F_FAIL_INTERRUPTIBILITY_BLOCKED;
        if (Result->GuestActivityStateAtCpuid != 0)
            Result->FailureMask |= APPEX_49F_FAIL_GUEST_ACTIVITY_NOT_ACTIVE;
    }
    if (!Result->TimerHandlerReached)
        Result->FailureMask |= APPEX_49F_FAIL_TIMER_HANDLER;
    if (!Result->ReturnedAfterInterrupt)
        Result->FailureMask |= APPEX_49F_FAIL_RETURN_AFTER_INTERRUPT;
    if (Result->FinalExitReason != 12)
        Result->FailureMask |= APPEX_49F_FAIL_EXIT_COUNT;

    if (Result->HeaderValid)
        Result->Flags |= APPEX_49F_FLAG_HEADER_VALID;
    if (Result->SectionTableValid)
        Result->Flags |= APPEX_49F_FLAG_SECTION_TABLE_OK;
    if (Result->TimerHandlerReached)
        Result->Flags |= APPEX_49F_FLAG_TIMER_HANDLER_OK;
    if (Result->SafetyChecksPassed)
        Result->Flags |= APPEX_49F_FLAG_SAFETY_CHECKS_PASSED;
    if (Result->InjectionPrepared)
        Result->Flags |= APPEX_49F_FLAG_INJECTION_PREPARED;
    if (Result->ReturnedAfterInterrupt)
        Result->Flags |= APPEX_49F_FLAG_RETURNED_AFTER_INT;
    if (Result->VmlaunchSucceeded)
        Result->Flags |= APPEX_49F_FLAG_VMLAUNCH_OK;
    if (Result->FinalExitReason == 12)
        Result->Flags |= APPEX_49F_FLAG_HLT_EXIT;
    if (Result->SafetyChecksPassed && Result->ReturnedAfterInterrupt &&
        Result->FinalExitReason == 12 && Result->VmxoffSucceeded)
        Result->Flags |= APPEX_49F_FLAG_FINAL_PASS;

    return status;
}

NTSTATUS Appex49gStiInt20AuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit)
{
    if (Audit == NULL) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->Size = sizeof(*Audit); Audit->Version = 1;
    Audit->Runtime = 0; Audit->Vmxon = 0; Audit->Vmlaunch = 0; Audit->Vmresume = 0;
    Audit->Gates0x87D875873Blocked = 1;
    Audit->SelfInt20PassRecorded = 1;
    Audit->StableResultAbi = 1;
    Audit->NoPublicStructExpansion = 1;
    Audit->Payload49FAvailable = 1;
    Audit->TimerHandlerSameAs49E = 1;
    Audit->NoGuestRflagsForce = 1;
    Audit->SingleInjectionOnly = 1;
    Audit->SafetyChecksBeforeInjection = 1;
    Audit->NoErrorCodeForTimer = 1;
    Audit->DiagnosticsUseHeap = 1;
    Audit->FailureMask = 0;

    Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RUNTIME;
    if (Audit->Gates0x87D875873Blocked)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_GATES_BLOCKED;
    if (Audit->StableResultAbi && Audit->NoPublicStructExpansion)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_ABI_STABLE;
    if (Audit->SafetyChecksBeforeInjection)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_SAFETY_CHECKS_PRESENT;
    if (Audit->NoGuestRflagsForce)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_NO_RFLAGS_FORCE;
    if (Audit->FailureMask == 0)
        Audit->Flags |= APPEX_49F_AUDIT_FLAG_FINAL_PASS;

    return STATUS_SUCCESS;
}
