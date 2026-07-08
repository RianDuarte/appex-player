# BOOTFAST Runtime Binary Verification Rule

**Rule ID:** RUNTIME-BIN-VERIFY-001
**Status:** ENFORCED

## Rule
No runtime IOCTL may be called unless ALL of the following are confirmed:

1. **Build Identity** — `IOCTL_APPEX_BUILD_IDENTITY` returns the expected
   `APPEX_BUILD_PHASE` matching the current build phase.
2. **Runtime Not Allowed** — The identity struct reports `RuntimeAllowed=0`
   and `FinalHardBlock=1`. Runtime must be explicitly and separately enabled.
3. **Deploy Hash Match** — The `.sys` file at the service `BINARY_PATH_NAME`
   has the same SHA256 as the freshly built `.sys` from the current source.
4. **Script Guard** — `prepare_appex_driver_for_runtime.ps1` must be used
   for all deployments and must report `MATCH=1`.
5. **No Automatic Commit** — Runtime fixes and provenance changes may only
   be committed after explicit authorization.

## Enforcement
- `test_appex_5e_vmcs_alloc_runtime.cpp` calls `CheckBuildIdentity()` before
  any `IOCTL_APPEX_5E_VMCS_ALLOC` (0x903) and aborts on mismatch.
- The deploy script aborts on hash mismatch, preventing deployment of the wrong binary.
- METHOD_BUFFERED fix prevents ClearResult from destroying input values.

## History
- **BOOTFAST-5E-SAFE-RETRY1**: Invalidated by binary mismatch.
  The tested driver (524,544 bytes, SHA256 `6CCF685A...`) did not match
  the source build (517,120 bytes, SHA256 `E3858E15...`).
- **BOOTFAST-5E-BUILD-ID-PROVENANCE1**: Added identity IOCTL (0x904),
  deploy hash guard, METHOD_BUFFERED fix, and offline tests.
