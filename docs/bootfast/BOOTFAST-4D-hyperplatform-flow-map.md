# BOOTFAST-4D: HyperPlatform Flow Map

## 1. DriverEntry Flow

**File:** `third_party/hyperplatform/upstream/HyperPlatform/driver.cpp:62`

```
DriverEntry(driver_object, registry_path)
  ├── ExInitializeDriverRuntime(DrvRtPoolNxOptIn)
  ├── LogInitialization(kLogLevel, kLogFilePath)
  ├── DriverpIsSuppoetedOS()
  │     └── RtlGetVersion → check major 6 or 10
  ├── GlobalObjectInitialization()
  ├── PerfInitialization()
  ├── UtilInitialization(driver_object)
  ├── PowerCallbackInitialization()
  ├── HotplugCallbackInitialization()
  ├── VmInitialization()           ← KEY: VMX initialization
  └── driver_object->DriverUnload = DriverpDriverUnload
```

## 2. VMX Initialization Flow

**File:** `vm.cpp` — `VmInitialization()`

```
VmInitialization()
  ├── Check processor support (UtilVmXxxCheckProcessorSupport)
  │     ├── Check VMX capability via CPUID
  │     ├── Check IA32_FEATURE_CONTROL MSR lock + enable
  │     └── Check VMX basic MSR revision
  ├── For each logical processor:
  │     ├── Allocate VMXON region (4KB aligned)
  │     ├── Set revision ID from IA32_VMX_BASIC MSR
  │     ├── Set CR4.VMXE
  │     ├── Execute VMXON (__vmx_on)
  │     └── VcpuInitialization()
  │           └── VmcsInitialization()
  │                 ├── Allocate VMCS region (4KB aligned)
  │                 ├── Set revision ID
  │                 ├── VMPTRLD (__vmx_vmptrld) — load VMCS
  │                 ├── Write VMCS fields:
  │                 │     ├── Guest state (segments, RIP, RSP, CRx, MSRs)
  │                 │     ├── Host state (segments, RIP, RSP, CRx)
  │                 │     ├── VM-execution controls (pin, primary, secondary, exit, entry)
  │                 │     ├── MSR bitmaps
  │                 │     └── EPT pointer
  │                 ├── EptInitialization() ← per-CPU EPT setup
  │                 └── VMLAUNCH (__vmx_vmlaunch) ← LAST step
  └── Returns STATUS_SUCCESS
```

## 3. VMCS Setup Detail

**File:** `vm.cpp` — `VmcsInitialization()`

Guest state fields written:
- ES/CS/SS/DS/FS/GS selectors, base, limit, AR bytes
- GDTR/IDTR base, limit
- LDTR/TR selector, base, limit, AR bytes
- RIP, RSP, CR0, CR3, CR4
- DR7, IA32_DEBUGCTL
- IA32_SYSENTER_CS/ESP/EIP
- FS/GS base
- PDPTRs (if PAE)
- VMCS link pointer = MAXULONG64 (no shadow)
- RFLAGS

Host state fields written:
- ES/CS/SS/DS/FS/GS selectors, base
- GDTR/IDTR base, limit
- TR selector, base, limit, AR bytes
- RIP, RSP, CR0, CR3, CR4
- IA32_SYSENTER_CS/ESP/EIP
- FS/GS base

VM-execution controls:
- **Primary proc-based**: HLT exiting, I/O exiting, CR8 access, use MSR bitmaps, activate secondary controls
- **Secondary proc-based**: EPT enabled, VPID, unrestricted guest, RDTSCP, INVPCID, XSAVES
- **Pin-based**: NMI exiting, virtual NMI, activate VMX-preemption timer
- **VM-exit controls**: Save/preload EFER, save VMX-preemption timer value, acknowledge interrupt
- **VM-entry controls**: Load EFER, IA32E mode guest (for x64)

**Unrestricted guest:** YES — enabled in secondary controls
**EPT:** YES — enabled in secondary controls

## 4. VMLAUNCH

**File:** `vm.cpp:822`

```
VmLaunch(processor_data)
  ├── __vmx_vmlaunch() assembled in asm.h:235-248
  └── If VMLAUNCH fails:
        └── Read VM instruction error → STATUS_UNSUCCESSFUL
```

**Note:** If VMLAUNCH succeeds, execution continues in the guest. The next instruction after VMLAUNCH is only reached on VMLAUNCH failure or VM-exit (which goes to VM-exit handler).

## 5. VM-Exit Flow

**Assembly entry:** `Arch/x64/x64.asm:122-206`

```
Guest execution → VM-exit
  └── CPU saves guest state to VMCS automatically
  └── CPU loads host state from VMCS automatically
  └── AsmVmExitHandler (x64.asm):
        ├── Save guest GP registers on stack
        ├── Build VmmInitialStack struct
        ├── call VmmVmExitHandler(stack)
        └── If return true → vmresume
            If return false → vmxoff
```

**C handler:** `vmm.cpp` — `VmmVmExitHandler()`

```
VmmVmExitHandler(stack)
  ├── Raise IRQL to DISPATCH_LEVEL
  ├── Read guest RIP, RSP, RFLAGS from VMCS
  ├── VmmpHandleVmExit(guest_context)
  │     └── Read exit reason from VMCS
  │     └── Switch on VmxExitReason:
  │           ├── kExceptionOrNmi → VmmpHandleException
  │           ├── kTripleFault → VmmpHandleTripleFault (BUGCHECK)
  │           ├── kCpuid → VmmpHandleCpuid
  │           ├── kInvd → VmmpHandleInvalidateInternalCaches
  │           ├── kInvlpg → VmmpHandleInvalidateTlbEntry
  │           ├── kRdtsc → VmmpHandleRdtsc
  │           ├── kCrAccess → VmmpHandleCrAccess
  │           ├── kDrAccess → VmmpHandleDrAccess
  │           ├── kIoInstruction → VmmpHandleIoPort
  │           ├── kMsrRead → VmmpHandleMsrReadAccess
  │           ├── kMsrWrite → VmmpHandleMsrWriteAccess
  │           ├── kGdtrOrIdtrAccess → VmmpHandleGdtrOrIdtrAccess
  │           ├── kLdtrOrTrAccess → VmmpHandleLdtrOrTrAccess
  │           ├── kEptViolation → VmmpHandleEptViolation
  │           ├── kEptMisconfig → VmmpHandleEptMisconfig (BUGCHECK)
  │           ├── kVmcall → VmmpHandleVmCall
  │           ├── kRdtscp → VmmpHandleRdtscp
  │           ├── kXsetbv → VmmpHandleXsetbv
  │           └── Default → VmmpHandleUnexpectedExit (BUGCHECK)
  ├── If !vm_continue → INVEPT + INVVPID global
  └── Restore IRQL, return vm_continue bool
```

## 6. VMCALL Handler

**File:** `vmm.cpp:1221` — `VmmpHandleVmCall()`

Supported hypercalls:
- `kTerminateVmm` (0) — Request VMM unload (only from CPL=0)
- `kPingVmm` (1) — Simple ping/pong
- `kGetSharedProcessorData` (2) — Get shared data pointer

## 7. Cleanup/Unload

**File:** `driver.cpp:161` — `DriverpDriverUnload()`

```
DriverpDriverUnload(driver_object)
  ├── VmTermination()
  │     └── For each processor:
  │           ├── VmcallTerminate (if guest running)
  │           ├── Vmclear (__vmx_vmclear)
  │           ├── Vmxoff (__vmx_off)
  │           ├── Clear CR4.VMXE
  │           └── Free VMCS region + VMXON region
  ├── HotplugCallbackTermination()
  ├── PowerCallbackTermination()
  ├── UtilTermination()
  ├── PerfTermination()
  ├── GlobalObjectTermination()
  └── LogTermination()
```

### VmTermination detailed (vm.cpp):

```
VmTermination()
  ├── Allocate VMCALL termination requests per processor
  ├── Signal termination via IPI (KeIpiGenericCall)
  ├── Each processor:
  │     ├── Vmcall(kTerminateVmm) — causes VM-exit on running guests
  │     ├── Wait for exit via VmcallUnhandled
  │     └── Process the VMCALL
  ├── For each processor:
  │     ├── Vmclear current VMCS
  │     ├── Vmxoff (__vmx_off)
  │     ├── Clear CR4.VMXE
  │     └── Free VMCS + VMXON regions
  └── Clean up EPT data
```

## 8. Processor Data Structure

**File:** `vm.h` — `ProcessorData`

```
struct ProcessorData {
    VmxonRegion* vmxon_region;          // VMXON region (per CPU)
    VmcsRegion* vmcs_region;            // VMCS region (per CPU)
    EptData* ept_data;                  // EPT data (per CPU)
    SharedProcessorData* shared_data;   // Global shared data
};
```

**SharedProcessorData (global):**
- MSR bitmap
- Log buffer
- Global flags

## 9. EPT

**File:** `ept.cpp`

- 4-level EPT paging (PML4 → PDPT → PD → PT)
- Identity mapping with 2MB large pages
- Read/write/execute permissions (no execute-only unless supported)
- EPT violation handler: passes to registered handler (default: #PF injection)

## 10. Other Components

- **Power callbacks** (`power_callback.cpp`): Handle S3/S4 transitions
  - S4 (hibernate): tear down VMX before, re-initialize after
- **CPU hotplug** (`hotplug_callback.cpp`): Handle new processor additions
  - On new CPU add: initialize VMX + VCPU on that processor
- **Logging** (`log.cpp`): DbgPrint + file log to `C:\Windows\HyperPlatform.log`
- **Perf counters** (`performance.cpp`): ETL-based performance measurement

## 11. Key Observations

1. **No device/IOCTL**: HyperPlatform does NOT create a device or expose IOCTLs. It has no user-mode interface.
2. **Pure driver entry/exit**: All control through DriverEntry/DriverUnload.
3. **VMCALL interface**: Guest can communicate via VMCALL with hypercall numbers.
4. **EPTE EXCLUDE**: No read- or execute-based EPT hooks by default.
5. **Bugcheck on unexpected exits**: Unexpected VM-exits and triple faults cause bugchecks.
6. **Power management**: Power callbacks handle sleep/resume; saves/restores VMX state.
7. **Only x64 assembly**: The x64.asm handles VM-entry/exit assembly, including VMRESUME and VMXOFF paths.
