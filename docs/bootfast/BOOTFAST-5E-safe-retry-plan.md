# BOOTFAST-5E-SAFE-RETRY-PLAN — Safe Retry After _chkstk Fix

## Status Before Retry

| Check | Status |
|---|---|
| _chkstk fix applied (handler extracted) | ✅ |
| METHOD_BUFFERED overlap fix | ✅ |
| 0x8F3/0x8F5 blocked | ✅ (not in path) |
| 3B2/3C blocked | ✅ (separate, not called) |
| VMPTRLD count = 0 | ✅ |
| VMWRITE count = 0 | ✅ |
| VMREAD count = 0 | ✅ |
| VMLAUNCH count = 0 | ✅ |
| VMRESUME count = 0 | ✅ |
| Upstream HyperPlatform intact | ✅ |

## Retry Sequence

1. Build driver with `build_driver.bat`
2. Install service: `sc.exe create APPEXHyper type=kernel binPath=C:\APPEXTest\appexhyper.sys`
3. Start service: `sc.exe start APPEXHyper`
4. Run blocked-first: `test_appex_5e_vmcs_alloc_runtime.exe --blocked-first`
5. Run enabled-once: `test_appex_5e_vmcs_alloc_runtime.exe --enabled-once`
6. Run full: `test_appex_5e_vmcs_alloc_runtime.exe --full`
7. Stop service: `sc.exe stop APPEXHyper`
8. Delete service: `sc.exe delete APPEXHyper`

## Expected Result

```
BLOCKED_FIRST: en=0 blk=1 ... vmptr=0 vmclr=0 vmrd=0 vmwr=0 vml=0 vmr=0 ... aloc=0/0 ... err=0/0
BLOCKED_FIRST: PASS
ENABLED_ONCE: en=1 blk=0 ... vmptr=0 vmclr=0 vmrd=0 vmwr=0 vml=0 vmr=0 ... aloc=1/1 sz=4096 aln=1 zero=1 revW=1 revM=1 abort=1 phys=1 free=1/1 cln=1/1 fin=0/1 err=0/0
ENABLED_ONCE: PASS
```

## If Retry Crashing Again

- Check that `AppexHandle5eVmcsAlloc` is properly compiled (not stripped by optimization)
- Verify the driver.sys timestamp matches the source
- Check dump for `_chkstk` pattern again
- If `_chkstk` persists, further reduce locals in `AppexHandle5eVmcsAlloc` or use `MmAllocateContiguousMemory`/`ExAllocatePool2` instead of stack variables
