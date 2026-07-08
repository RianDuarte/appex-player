# APPEXHyper HyperPlatform Import

## Why HyperPlatform?
HyperPlatform was selected as the primary OSS backend engine for APPEXHyper because:
- Clean, readable Intel VT-x implementation for Windows
- MIT licensed (permissive, compatible with APPEX)
- Well-structured VMX lifecycle (VMXON → VMCS setup → VMLAUNCH → VM-exit handling → VMXOFF)
- Supports x64 Windows (our primary target)
- No external dependencies
- Active research community and documentation

## How It Will Be Used
HyperPlatform's VMX engine components will be adapted into APPEXHyper through an adapter layer:
- VMXON/VMXOFF lifecycle management
- VMCS initialization and teardown
- VM-exit handler skeleton
- EPT setup patterns
- CPU hotplug and power management integration

The adapter layer (`appex_vmx_engine`) already exists in the APPEX driver and currently selects HyperPlatform as the engine type without calling any upstream code directly.

## What Is NOT Done Now
- NO HyperPlatform source files are modified
- NO driver is compiled, signed, or loaded
- NO service is created or started
- NO VMXON, VMREAD, VMLAUNCH, or VMRESUME is executed
- NO runtime is enabled (RuntimeEnabled=0)
- NO APPEX adapter code is mixed into upstream/
- NO commit has been made yet (awaiting authorization)

## Import Policy
1. Upstream source is preserved verbatim under `upstream/` — never edit files there.
2. All patches and adaptations go OUTSIDE `upstream/`.
3. Upstream URL and commit hash are recorded in `SOURCE_INFO.md`.
4. LICENSE and README are preserved unchanged.
5. APPEXHyper remains the primary project and driver.

## Next Steps
1. Pure build discovery of HyperPlatform (no load)
2. Build HyperPlatform standalone to verify compilation
3. Design APPEX adapter integration points
4. Controlled integration test (offline, no driver load)