# HyperPlatform Source Info

## Origin
- Project name: HyperPlatform
- Upstream URL: https://github.com/tandasat/HyperPlatform
- Clone URL: https://github.com/tandasat/HyperPlatform.git
- Imported commit (full): d8bbb21db3eff54c47a0e81ce74c86e9968802bb
- Imported commit (short): d8bbb21
- Import date: 2026-07-07
- Branch at import: master
- License: MIT (see LICENSE in upstream/)
- Import reason: preferred first OSS backend engine for APPEXHyper VMX graft

## Scope of Use
- Parts intended for use:
  - VMX lifecycle (VMXON/VMXOFF)
  - VMCS setup and teardown
  - VM-exit handler dispatch
  - Cleanup/unload
  - CPU hotplug/power management callbacks
  - EPT setup patterns (as reference)
- Parts NOT used initially:
  - Direct APPEX runtime coupling
  - Legacy APPEX VMX code paths
  - Any adapter logic inside upstream files
  - Example/test applications outside core engine

## Policy
- Upstream is preserved verbatim under `upstream/`.
- All patches and APPEX-specific adaptations go OUTSIDE `upstream/`.
- APPEXHyper remains the primary project and driver.
- No runtime is active while importing (RuntimeEnabled=0).
- Next phase: pure build of HyperPlatform (no driver load, no service start).

## Notes
- HyperPlatform is archived/read-only upstream (no longer actively maintained).
- The APPEX adapter will remain outside `upstream/` in a separate adapter layer.