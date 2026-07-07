# BOOTFAST-4 HyperPlatform Pure Build Plan

1. Import HyperPlatform into `third_party/hyperplatform/upstream/` without editing the upstream files in place.
2. Confirm the local WDK/VS toolchain matches the HyperPlatform build requirements.
3. Build HyperPlatform by itself, outside APPEXHyper, until the pure upstream build is stable.
4. Do not load the driver yet.
5. Study the control flow in the upstream tree:
   - `DriverEntry`
   - `VMXON`
   - vCPU initialization
   - VMCS setup
   - `VMLAUNCH`
   - VM-exit handler
   - unload / teardown
6. Build the APPEX adapter around the verified upstream lifecycle instead of rewriting the VMX sequence from scratch.
7. Keep APPEX IOCTL/result structs outside the upstream tree so the engine stays replaceable.

Build goal:

- first a clean OSS-only build,
- then an APPEX adapter build,
- then an APPEXHyper graft.