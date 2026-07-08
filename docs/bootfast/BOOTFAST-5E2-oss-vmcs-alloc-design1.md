# BOOTFAST-5E2-OSS-VMCS-ALLOC-DESIGN1

## Status: DESIGN — Offline design only, no runtime

Date: 2026-07-08

---

## Design Principles

1. NÃO reutiliza handler 5E atual (0x903 FAIL-BLOCKED)
2. Novo IOCTL futuro: 0x905 (IOCTL_APPEX_5E2_VMCS_ALLOC)
3. Contexto heap/nonpaged para qualquer estrutura grande
4. NENHUMA struct grande no stack
5. Função dispatch tiny (apenas roteamento)
6. Função runtime pequena
7. Cleanup single-owner
8. VMXON context separado de VMCS allocation context
9. VA e PA armazenados em campos separados
10. Nunca usar PA como VA
11. Nunca ler depois de free
12. Nunca free duas vezes
13. VMPTRLD/VMREAD/VMWRITE/VMLAUNCH/VMRESUME PROIBIDOS nesta fase

---

## Data Structures

### VMXON Context (heap, NonPagedPool)

```c
typedef struct _APPEX_5E2_VMXON_CONTEXT {
    ULONG64 VmxonVa;        // Virtual address of VMXON region
    ULONG64 VmxonPa;        // Physical address of VMXON region
    ULONG32 RevisionId;     // VMX revision ID from IA32_VMX_BASIC
    ULONG32 VmxonAllocated; // 1 if allocated, 0 if not
    ULONG32 VmxonActive;    // 1 if VMXON succeeded, 0 if not
    ULONG32 Cr4VmxeWasSet;  // 1 if CR4.VMXE was set
} APPEX_5E2_VMXON_CONTEXT;
```

### VMCS Allocation Context (heap, NonPagedPool)

```c
typedef struct _APPEX_5E2_VMCS_ALLOC_CONTEXT {
    ULONG64 VmcsVa;         // Virtual address of VMCS region
    ULONG64 VmcsPa;         // Physical address of VMCS region
    ULONG32 RevisionId;     // Matching revision ID
    ULONG32 VmcsAllocated;  // 1 if allocated, 0 if not
    ULONG32 VmcsRevisionWritten; // 1 if revision ID written
    ULONG32 VmcsAbortChecked;    // 1 if abort indicator checked
} APPEX_5E2_VMCS_ALLOC_CONTEXT;
```

### Combined Context (heap, NonPagedPool)

```c
typedef struct _APPEX_5E2_CONTEXT {
    APPEX_5E2_VMXON_CONTEXT Vmxon;
    APPEX_5E2_VMCS_ALLOC_CONTEXT Vmcs;
    ULONG32 Phase;          // Current execution phase (0=init, 1=vmxon, 2=vmcs)
    ULONG32 ErrorStage;     // Error reporting stage
    NTSTATUS ErrorCode;     // Error reporting code
} APPEX_5E2_CONTEXT;
```

### Input Struct (METHOD_BUFFERED)

```c
typedef struct _APPEX_5E2_VMCS_ALLOC_INPUT {
    ULONG32 Version;
    ULONG32 Size;
    ULONG32 RequestedCycles;  // Max 1
    ULONG32 Reserved;
} APPEX_5E2_VMCS_ALLOC_INPUT;
```

### Result Struct (METHOD_BUFFERED, small)

```c
typedef struct _APPEX_5E2_VMCS_ALLOC_RESULT {
    ULONG32 Version;
    ULONG32 Size;
    ULONG32 Blocked;        // 1 if blocked
    ULONG32 Phase;          // Phase reached
    ULONG32 ErrorStage;     // Error stage (0 = success)
    NTSTATUS ErrorCode;     // Error code
    ULONG32 VmxonAllocated;
    ULONG32 VmxonSucceeded;
    ULONG32 VmcsAllocated;
    ULONG32 VmcsSucceeded;
    ULONG32 VmcsRevWritten;
    ULONG32 CleanupDone;
    ULONG32 Reserved[4];
} APPEX_5E2_VMCS_ALLOC_RESULT;
```

---

## Functions

### Tiny Dispatch (in driver.c)

```c
case IOCTL_APPEX_5E2_VMCS_ALLOC:
    status = Appex5e2Dispatch(Irp, irpSp, ...);
    break;
```

`Appex5e2Dispatch`:
- Validates input/output sizes
- Allocates HEAP context via `ExAllocatePoolZero(NonPagedPool, sizeof(APPEX_5E2_CONTEXT), 'x5E2')`
- Calls `Appex5e2VmcsAlloc(context, input)`
- Copies minimal result from context to output buffer
- Frees context
- Returns

### Runtime Function (small stack)

`Appex5e2VmcsAlloc(PAPPEX_5E2_CONTEXT Ctx, PAPPEX_5E2_VMCS_ALLOC_INPUT In)`:
- All fields accessed through Ctx pointer (no locals > 32 bytes)
- Phase 1: VMXON allocation + VMXON
- Phase 2: VMCS allocation + revision write + abort check
- Phase 3: Cleanup (VMXOFF, free VMCS, free VMXON)
- Single cleanup path at exit
- Never reads after free

### Cleanup (single-owner)

`Appex5e2Cleanup(PAPPEX_5E2_CONTEXT Ctx)`:
- If Vmcs.VmcsAllocated: MmFreeContiguousMemory(VmcsVa), zero VmcsVa
- If Vmxon.VmxonActive: __vmx_off()
- If Vmxon.Cr4VmxeWasSet: CR4.VMXE clear
- If Vmxon.VmxonAllocated: MmFreeContiguousMemory(VmxonVa), zero VmxonVa
- Sets Ctx->Phase=0

---

## Prohibited in This Phase

- VMPTRLD: NOT called
- VMREAD: NOT called
- VMWRITE: NOT called
- VMLAUNCH: NOT called
- VMRESUME: NOT called
- Any shellcode execution: NOT performed

## IOCTL Assignment

- 0x905 = IOCTL_APPEX_5E2_VMCS_ALLOC
- 0x903 remains FAIL-BLOCKED (returns STATUS_ACCESS_DENIED)

## VS HyperPlatform Differences

| Aspect | HyperPlatform | APPEX 5E2 (Design) |
|--------|---------------|---------------------|
| Allocator | ExAllocatePoolZero | MmAllocateContiguousMemory |
| Context | ProcessorData on heap | APPEX_5E2_CONTEXT on heap |
| VMXON all-in-one? | Yes, in VmpInitializeVm | Yes, in Appex5e2VmcsAlloc |
| PA computed when? | On each VMX instr | Captured once, stored |
| VA/PA separate? | Yes (only VA stored) | Yes (both stored, separate fields) |
| Cleanup | VmpFreeProcessorData | Appex5e2Cleanup |
| Stack usage | Near zero for alloc | Near zero (context pointer only) |
