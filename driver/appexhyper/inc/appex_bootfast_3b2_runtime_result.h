#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// ABI-safe struct with explicit packing. Used by both kernel and user-mode.
#define APPEX_BOOTFAST_3B2_RUNTIME_RESULT_VERSION 2

#pragma pack(push, 4)
typedef struct _APPEX_BOOTFAST_3B2_RUNTIME_RESULT {
    unsigned int Version;       // 0
    unsigned int Size;          // 4
    unsigned int GateInitial;   // 8
    unsigned int HardBlockInitial; // 12
    unsigned int CpuIndex;      // 16
    unsigned int PassiveLevelObserved; // 20
    unsigned int AffinityPinned; // 24
    unsigned int GuestContractValid; // 28
    unsigned int VmcsPreflightValid; // 32
    unsigned int HostVaRipRspBlocked; // 36
    unsigned int HostStateReuseBlocked; // 40
    unsigned int VmxonAttempted; // 44
    unsigned int VmxonSucceeded; // 48
    unsigned int VmcsAllocated; // 52
    unsigned int VmclearAttempted; // 56
    unsigned int VmclearSucceeded; // 60
    unsigned int VmptrldAttempted; // 64
    unsigned int VmptrldSucceeded; // 68
    unsigned int GuestMemoryAllocated; // 72
    unsigned int GuestGdtInstalled; // 76
    unsigned int GuestTssInstalled; // 80
    unsigned int Guest1HltInstalled; // 84
    unsigned int VmwriteAttempted; // 88
    unsigned int VmwriteSucceeded; // 92
    unsigned int VmwriteFailedCount; // 96
    unsigned int VmlaunchAttempted; // 100
    unsigned int VmlaunchSucceeded; // 104
    unsigned int VmexitObserved; // 108
    unsigned int VmexitReason;  // 112
    unsigned int HltExitObserved; // 116
    unsigned int VmresumeAttempted; // 120
    unsigned int LoopEntered;   // 124
    unsigned int FourHltUsed;   // 128
    unsigned int VmxoffAttempted; // 132
    unsigned int VmxoffSucceeded; // 136
    unsigned int CleanupStarted; // 140
    unsigned int CleanupCompleted; // 144
    unsigned int ResourcesFreed; // 148
    unsigned int GateFinal;     // 152
    unsigned int HardBlockFinal; // 156
    int Status;                 // 160
    unsigned int AbortReason;   // 164
    // Aligned to 8 relative to start: 168 is multiple of 8
    unsigned long long VmInstructionError; // 168
    unsigned long long ExitQualification;  // 176
    unsigned long long GuestRip;           // 184
    unsigned long long GuestRsp;           // 192
    unsigned long long GuestCr0;           // 200
    unsigned long long GuestCr3;           // 208
    unsigned long long GuestCr4;           // 216
    unsigned long long GuestEfer;          // 224
    unsigned long long Cr0Fixed0;          // 232
    unsigned long long Cr0Fixed1;          // 240
    unsigned long long Cr4Fixed0;          // 248
    unsigned long long Cr4Fixed1;          // 256
    unsigned long long GuestCr0Raw;        // 264
    unsigned long long GuestCr0Fixed;      // 272
    unsigned long long GuestCr4Raw;        // 280
    unsigned long long GuestCr4Fixed;      // 288
    unsigned int GuestCsAccessRights;      // 296
    unsigned int GuestDsAccessRights;      // 300
    unsigned int GuestEsAccessRights;      // 304
    unsigned int GuestSsAccessRights;      // 308
    unsigned int GuestTrAccessRights;      // 312
    unsigned int GuestLdtrAccessRights;    // 316
    unsigned long long GuestGdtrBase;      // 320
    unsigned long long GuestIdtrBase;      // 328
    unsigned short GuestGdtrLimit;         // 336
    unsigned short GuestIdtrLimit;         // 338
    unsigned int GuestStateDiagValid;      // 340
    unsigned int GuestStateDiagBlockedReason; // 344
    unsigned int IdentityPagingInstalled;  // 348
    unsigned int IdentityPagingValid;      // 352
    unsigned long long Pml4Gpa;            // 356
    unsigned long long PdptGpa;            // 364
    unsigned long long PdGpa;              // 372
    unsigned long long IdentitySize;       // 380
    // Total: 388 bytes (with pack(4), no trailing padding)
} APPEX_BOOTFAST_3B2_RUNTIME_RESULT;
#pragma pack(pop)

#ifdef __cplusplus
}
#endif
