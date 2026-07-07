# BOOTFAST-4 Legacy VMX Core Freeze

APPEXHyper stays the primary driver wrapper, but the in-house legacy VMX core is frozen and treated as blocked until the OSS backend graft is in place.

## Frozen / blocked paths

- 3B2 runtime paths.
- 3C runtime 1-HLT paths.
- READBACK 0x8F3 paths.
- Any path that executes the APPEX-owned `VMLAUNCH` flow directly.
- Any path that performs large VMREAD readback sweeps in the legacy runtime path.
- Any enabled-once path that previously caused a freeze or BSOD and is no longer under active investigation.

## Why they are blocked

- They already produced repeated failures, including VM-entry error 0x7 and hard-freeze behavior.
- They are not part of the new graft strategy.
- Retrying them would restart the same failure class instead of replacing the backend.

## Policy

- Do not re-enable these paths for runtime execution.
- Keep the legacy code present only if removing it would destabilize the build.
- Prefer default-disabled gates or hardblocks where the code already has a safe switch.
- Replace the backend engine first; only then revisit any adapter-level integration.

## Scope statement

APPEXHyper remains alive as the wrapper/project root. Only the VMX backend implementation is being quarantined and replaced.