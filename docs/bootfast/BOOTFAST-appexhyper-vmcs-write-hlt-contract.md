# BOOTFAST — APPEXHyper VMCS Write HLT State Contract

## ABI Version
- **v6** (bumped from v5)
- `APPEXHYPER_CONTRACT_ABI_VERSION == 6`

## New IOCTL
- **0x90F** — `APPEXHYPER_IOCTL_FUNC_VMCS_WRITE_HLT_STATE_ONCE`
- Input: none (METHOD_BUFFERED)
- Output: `APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT` (272 bytes)

## Struct: APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT (272 bytes)
46 ULONG fields (184 bytes) + 11 ULONGLONG fields (88 bytes):
- Size, Version, Magic
- RuntimeAllowed, FinalHardBlock
- VmxAllowedForNextPhase, MsrCapsValid
- VmxRevisionId, VmxRegionSize, VmxMemoryType
- VmxonRegionAllocated, VmxonRevisionWritten, VmxonAttempted, VmxonSucceeded
- VmcsRegionAllocated, VmcsRevisionWritten, VmcsClearAttempted, VmcsClearSucceeded, VmcsLoadAttempted, VmcsLoadSucceeded
- GuestPageAllocated, GuestHltWritten
- ControlsWritten, HostStateWritten, GuestStateWritten
- VmwriteAttempted, VmwriteSucceededCount, VmwriteFailedCount
- VmreadAttempted, VmreadSucceededCount, VmreadFailedCount
- VmxoffAttempted, VmxoffSucceeded
- Cr4VmxeSetAttempted, Cr4VmxeSetSucceeded, Cr4Restored
- GuestPageFreed, VmxonRegionFreed, VmcsRegionFreed
- VmxEnabledFinal, VmcsAllocatedFinal, VmcsLoadedFinal, VmlaunchAllowed, AndroidBootAllowed
- ErrorStage, NtStatus
- Cr4Before/AfterSet/AfterRestore (ULONGLONG)
- VmxonPhysicalAddress, VmcsPhysicalAddress, GuestPhysicalAddress, GuestVirtualAddress (ULONGLONG)
- GuestRip, GuestRsp, HostRip, HostRsp (ULONGLONG)

## Error Stages (16 values)
NONE(0)→CAPABILITY(1)→MSR_CAPS(2)→VMXON_ALLOC(3)→VMCS_ALLOC(4)→REVISION(5)→GUEST_PAGE(6)→CR4_SET(7)→VMXON(8)→VMCLEAR(9)→VMPTRLD(10)→VMWRITE(11)→VMREAD(12)→VMXOFF(13)→CR4_RESTORE(14)→CLEANUP(15)

## ABI_SUMMARY Update
Added `VmcsWriteHltStateResultSize` field between `VmcsAllocLoadResultSize` and `RuntimeAllowed`.

## VMCS Field Encodings
Defined in `appexhyper_official_clean.h`: controls, host state, guest state fields covering:
- Pin-based, primary/secondary processor, exit, entry controls
- CR0/CR4 masks and shadows
- Exception bitmap, guest activity/interruptibility
- Host CR0/CR3/CR4, selectors, GDTR/IDTR/TR bases, FS/GS base, SYSENTER MSRs, RIP, RSP
- Guest CRs, selectors, limits, AR bytes, bases, DR7, RFLAGS, debug, SYSENTER MSRs, RIP, RSP, guest-phys-addr, link pointer

## Prohibitions
- No 0x903, 0x904, 0x905, 0x8F2, 0x8F3 (legacy IOCTLs)
- No VMLAUNCH, no VMRESUME
- No 0x90C (VMXON_OFF_ENABLED_ONCE), no 0x90E (VMCS_ALLOC_LOAD_ONCE)
