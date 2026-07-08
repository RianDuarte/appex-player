# BOOTFAST-4I: APPEX-Owned Helper Plan

## Objective
If needed, create small APPEX-owned utility helpers inspired by HyperPlatform patterns, without copying any upstream code.

## Prerequisite
This phase is OPTIONAL — only proceed if APPEX actually needs any of these helpers. Review first.

## Proposed Helpers (if needed)

### 1. VMCS Field Metadata Table (constant-only)
```c
// driver/appexhyper/inc/appex_vmcs_metadata.h
// A constant table mapping VMCS field encodings to names for debugging.
// Based on public Intel SDM definitions, not copied from HyperPlatform.
typedef struct {
    unsigned int Encoding;
    const char* Name;
    unsigned int Width; // 0=16bit, 1=32bit, 2=64bit, 3=natural
} APPEX_VMCS_FIELD_META;

static const APPEX_VMCS_FIELD_META g_AppexVmcsFields[] = {
    { 0x00000800, "GuestEsSelector", 1 },
    { 0x00000802, "GuestCsSelector", 1 },
    // ... (based on Intel SDM Appendix B, not HyperPlatform)
};
```

### 2. MSR Name Lookup (constant-only)
```c
// driver/appexhyper/inc/appex_msr_names.h
// Constant table mapping MSR indices to names for logging.
// Based on Intel SDM, not copied from HyperPlatform.
```

### 3. Exit Reason Decoder (constant-only)
```c
// Based on Intel SDM Table 24-1 "VM-Exit Reasons"
static const char* AppexGetExitReasonName(unsigned int reason);
```

## What NOT to create
- No VMX instruction wrappers (APPEX uses intrinsics directly)
- No VMCS read/write wrappers (same)
- No EPT setup functions (runtime only)
- No per-CPU iteration (APPEX already has this)
- No memory management wrappers (APPEX already uses ExAllocatePoolWithTag)

## Build Integration
- These would be definitions-only tables, compiled as part of APPEX
- No asm.h, no upstream references
- MIT license if derived from Intel SDM (which is not copyrighted code)

## Decision Point
Before starting 4I, ask:
1. Does APPEX actually need any of these helpers now? If not — **skip 4I**.
2. If yes, which ones?
3. Are they trivially implementable from Intel SDM specs?
