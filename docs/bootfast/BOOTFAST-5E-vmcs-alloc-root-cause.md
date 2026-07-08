# BOOTFAST-5E-VMCS-ALLOC-ROOT-CAUSE — Root Cause Analysis

## Summary

**Primary cause (crash):** `_chkstk` kernel stack probe failure due to inline IOCTL handler in `AppexDeviceControl()`.

**Secondary issues (no crash, but bugs):**

1. **METHOD_BUFFERED overlap:** `ClearResult(R)` in `Appex5eVmcsAlloc()` zeros the input struct fields before they are read (because METHOD_BUFFERED shares the same SystemBuffer for input and output). The `RuntimeRequested` and `CyclesRequested` fields were always logged as 0.

2. **VMCS abort indicator offset:** The code reads the abort indicator at offset `PAGE_SIZE - 4` (4092), but the Intel SDM specifies the abort indicator at offset `0x3FFC` (16380) when the written revision ID has bit 31 = 0. The read at offset 4092 always returns 0 (within the zeroed page). This does NOT cause a crash but reports incorrect abort indicator status.

## Crash Mechanism

```
AppexDeviceControl()                  ← large stack frame (many inline cases)
  switch (ioctlCode) {
    case IOCTL_APPEX_5E_VMCS_ALLOC:  ← adds locals to AppexDeviceControl's frame
      PAPPEX_5E_VMCS_ALLOC_INPUT inp;
      APPEX_5E_VMCS_ALLOC_RESULT* res;
      ...
      // Compiler adds _chkstk probe because total frame exceeds page
      // _chkstk probes stack pages down to rsp - frame_size
      // Hits uncommitted page → PAGE_FAULT_IN_NONPAGED_AREA
  }
```

## Fix

Extract inline handler to `AppexHandle5eVmcsAlloc()` — moves its locals OUT of `AppexDeviceControl`'s stack frame:

```
AppexDeviceControl()                  ← small stack frame
  switch (ioctlCode) {
    case IOCTL_APPEX_5E_VMCS_ALLOC:
      status = AppexHandle5eVmcsAlloc(...);  ← thin dispatch
      break;
  }

AppexHandle5eVmcsAlloc()              ← own stack frame, no _chkstk issue
  // save input fields from METHOD_BUFFERED
  // validate, zero output, call Appex5eVmcsAlloc
  // restore input-derived fields
```

## Validation

- `0x8F3` / `0x8F5` — still blocked, not present in 5E path
- `3B2` / `3C` — still blocked, not called by 5E
- VMPTRLD/VMREAD/VMWRITE/VMLAUNCH/VMRESUME — remain 0 in design
- The extracted handler pattern has been proven by 5.0D-CRASH1 and 5.1OSS-CRASH1
