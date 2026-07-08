# BOOTFAST-5E-OSS-HYPERPLATFORM-VMCS-ALLOC-STUDY

## Source: third_party/hyperplatform/upstream/

Files analyzed:
- `HyperPlatform/vm.cpp` — VMCS/VMXON allocation and lifecycle
- `HyperPlatform/vmm.h` — `ProcessorData` and `SharedProcessorData` structs
- `HyperPlatform/util.cpp` — `UtilPaFromVa`, `UtilAllocateContiguousMemory`, `ExAllocatePoolZero`
- `HyperPlatform/common.h` — pool tag `'PpyH'`, `kVmxMaxVmcsSize = 4096`
- `HyperPlatform/ia32_type.h` — `VmControlStructure` with `revision_identifier`
- `HyperPlatform/util.h` — `UtilPaFromVa`, `UtilFreeContiguousMemory` declarations

---

## 1. Where HyperPlatform Allocates VMXON Region

`vm.cpp:394-410` — inside `VmpInitializeVm()`:

```cpp
processor_data->vmxon_region =
    static_cast<VmControlStructure *>(ExAllocatePoolZero(
        NonPagedPool, kVmxMaxVmcsSize, kHyperPlatformCommonPoolTag));
RtlZeroMemory(processor_data->vmxon_region, kVmxMaxVmcsSize);
```

- **Allocator**: `ExAllocatePoolZero(NonPagedPool, ...)`
- **Size**: `kVmxMaxVmcsSize = 4096` (PAGE_SIZE)
- **Memory type**: NonPagedPool (guaranteed resident)
- **Pool tag**: `'PpyH'`
- **Cleanup**: `ExFreePoolWithTag(processor_data->vmxon_region, kHyperPlatformCommonPoolTag)` (vm.cpp:985-988)

## 2. Where HyperPlatform Allocates VMCS Region

`vm.cpp:394-401` — same function, immediately after VMXON:

```cpp
processor_data->vmcs_region =
    static_cast<VmControlStructure *>(ExAllocatePoolZero(
        NonPagedPool, kVmxMaxVmcsSize, kHyperPlatformCommonPoolTag));
RtlZeroMemory(processor_data->vmcs_region, kVmxMaxVmcsSize);
```

- **Allocator**: same `ExAllocatePoolZero` (NonPagedPool)
- **Size**: `kVmxMaxVmcsSize = 4096`
- **Cleanup**: `ExFreePoolWithTag(processor_data->vmcs_region, kHyperPlatformCommonPoolTag)` (vm.cpp:982-984)

## 3. Allocator Used

HyperPlatform uses **two** allocation strategies:

| Function | Region | Allocator |
|----------|--------|-----------|
| `VmpInitializeVm` | VMXON, VMCS | `ExAllocatePoolZero(NonPagedPool, ...)` |
| `VmpInitializeVm` | VMM stack | `UtilAllocateContiguousMemory(KERNEL_STACK_SIZE)` |
| `VmpInitializeSharedData` | SharedData | `ExAllocatePoolZero(NonPagedPool, ...)` |
| `VmpBuildMsrBitmap` | MSR bitmap | `ExAllocatePoolZero(NonPagedPool, PAGE_SIZE, ...)` |
| `VmpBuildIoBitmaps` | IO bitmaps | `ExAllocatePoolZero(NonPagedPool, PAGE_SIZE*2, ...)` |

- `ExAllocatePoolZero` returns **virtual address only** (no PA required for most allocations)
- `UtilAllocateContiguousMemory` wraps `MmAllocateContiguousNodeMemory` or `MmAllocateContiguousMemory` for physically contiguous memory

## 4. Size and Alignment

- VMXON/VMCS: 4096 bytes (KVmxMaxVmcsSize)
- Aligned naturally by pool allocator (always at least 8-byte aligned)
- 4KB alignment is NOT explicitly checked — pool allocator guarantees page-aligned for NonPagedPool
- For contiguous memory: 4KB alignment is checked by the physical address nature

## 5. How Revision ID Is Written

`vm.cpp:551-553` (VMXON):
```cpp
const Ia32VmxBasicMsr vmx_basic_msr = {UtilReadMsr64(Msr::kIa32VmxBasic)};
processor_data->vmxon_region->revision_identifier =
    vmx_basic_msr.fields.revision_identifier;
```

`vm.cpp:573-575` (VMCS):
```cpp
const Ia32VmxBasicMsr vmx_basic_msr = {UtilReadMsr64(Msr::kIa32VmxBasic)};
processor_data->vmcs_region->revision_identifier =
    vmx_basic_msr.fields.revision_identifier;
```

- Written through typed struct `VmControlStructure{unsigned long revision_identifier; ...}`
- Only the low 31 bits used (revision_identifier is 31-bit field)
- Written BEFORE VMPTRLD/VMCLEAR

## 6. How Physical Address Is Handled

```cpp
auto vmxon_region_pa = UtilPaFromVa(processor_data->vmxon_region);
if (__vmx_on(&vmxon_region_pa)) { return false; }

auto vmcs_region_pa = UtilPaFromVa(processor_data->vmcs_region);
if (__vmx_vmclear(&vmcs_region_pa)) { return false; }
if (__vmx_vmptrld(&vmcs_region_pa)) { return false; }
```

- `UtilPaFromVa(void* va)` calls `MmGetPhysicalAddress(va)` and returns `ULONG64`
- PA is computed ON THE FLY from VA before each VMX instruction
- PA is stored in a **local variable** on stack, never persisted
- Virtual address (`vmxon_region` / `vmcs_region`) is stored in `ProcessorData` struct

## 7. How VA and PA Are Separated

- `ProcessorData` stores **only VAs**: `VmControlStructure* vmxon_region`, `VmControlStructure* vmcs_region`
- PA is computed per-instruction via `UtilPaFromVa()`
- Never stores PA as a member — prevents PA/VA confusion
- SEPARATE concept: the data has a VA (for reading/writing) and a PA (for hardware)

## 8. VMPTRLD/VMCLEAR Lifecycle

`vm.cpp:577-582`:
```cpp
auto vmcs_region_pa = UtilPaFromVa(processor_data->vmcs_region);
if (__vmx_vmclear(&vmcs_region_pa)) { return false; }
if (__vmx_vmptrld(&vmcs_region_pa)) { return false; }
```

- VMCLEAR first (sets launch state to "clear")
- Then VMPTRLD (loads VMCS pointer)
- This follows Intel SDM recommended sequence

`vm.cpp:506-508` (exit on failure):
```cpp
Exit:;
  __vmx_off();
  VmpFreeProcessorData(processor_data);
```

## 9. Cleanup on Error

`vm.cpp:971-996` — `VmpFreeProcessorData()`:
```cpp
if (processor_data->vmm_stack_limit) {
    UtilFreeContiguousMemory(processor_data->vmm_stack_limit);
}
if (processor_data->vmcs_region) {
    ExFreePoolWithTag(processor_data->vmcs_region, kHyperPlatformCommonPoolTag);
}
if (processor_data->vmxon_region) {
    ExFreePoolWithTag(processor_data->vmxon_region, kHyperPlatformCommonPoolTag);
}
if (processor_data->ept_data) {
    EptTermination(processor_data->ept_data);
}
VmpFreeSharedData(processor_data);
ExFreePoolWithTag(processor_data, kHyperPlatformCommonPoolTag);
```

- **Single-owner**: `ProcessorData*` is the single owner of all allocations
- **NULL-safe**: each `if (ptr)` check before free
- **Atomic free**: freed all-or-nothing at function exit
- No double-free possible: `processor_data->vmcs_region = nullptr` after free (implicit from single-call cleanup)

## 10. Functions With Small Stack

All allocation functions use heap and pass pointers:
- `VmpInitializeVm()` — no large locals (all heap)
- `VmpEnterVmxMode()` — no large locals (uses `processor_data` pointer)
- `VmpInitializeVmcs()` — no large locals
- `VmpSetupVmcs()` — local structs < 32 bytes each
- `VmpFreeProcessorData()` — trivial

## 11. Pool/Context Struct Design

- `ProcessorData` (vmm.h:37-43) is a heap-allocated context struct containing ALL per-processor state
- `SharedProcessorData` (vmm.h:29-34) is a heap-allocated shared context with refcounting
- No function has a local struct larger than ~64 bytes
- All VMX state (VMXON, VMCS, EPT, stack) referenced by pointer, not value

## 12. DriverEntry/Dispatch/Runtime Separation

- `driver.cpp`: minimal DriverEntry — creates device, calls `UtilInitialization`, then `VmInitialization`
- `vm.cpp`: `VmInitialization()` — pure runtime initialization (paged code)
- `vmm.cpp`: `VmmVmExitHandler()` — VM-exit dispatch (runtime)
- No IOCTL dispatch — HyperPlatform is a driver that activates immediately
- APPEX uses IOCTL-based dispatch instead (different architecture)

## 13. How HyperPlatform Avoids Large Stack Frames

1. All data on heap (`ExAllocatePoolZero` / `UtilAllocateContiguousMemory`)
2. Small parameter structs (or context pointers) passed to nested functions
3. `ProcessorData*` passed by pointer everywhere
4. No large result structs (no 168-byte result structs)
5. No large local buffers (no PAGE_SIZE arrays on stack)
6. Single cleanup function for all allocations
