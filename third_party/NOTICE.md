# APPEXHyper Third-Party Notices

## MIT Licensed Code Used

### hvpp (https://github.com/wbenny/hvpp)
- **License**: MIT
- **Copyright**: Copyright (c) 2018 Petr Benes
- **License file**: `third_party/hvpp/LICENSE`
- **Adapted in**:
  - `appex_ref_vmx.c/h` — CR0/CR4 fixed-bit read/adjust pattern from `ia32/msr/vmx.h` and `ia32/vmx.h`
  - `appex_ref_controls.c/h` — VMX control MSR bit definitions from `ia32/msr/vmx.h`, control adjustment pattern from `ia32/vmx.h`
  - `appex_ref_vmcs.c/h` — VMCS field encoding definitions from `ia32/vmx/vmcs.h`
  - `appex_ref_ept.c/h` — EPT entry struct definitions from `ia32/ept.h`, EPTP construction from `ept.h`
  - `appex_ref_cpu.c/h` — MSR bitmap struct from `hvpp.h`, per-CPU state concepts

### jonomango/hv (https://github.com/jonomango/hv)
- **License**: MIT
- **Copyright**: Copyright (c) 2022 jono
- **License file**: `third_party/jonomango-hv/LICENSE`
- **Adapted in**:
  - `appex_ref_vmcs.c/h` — Host state plan building pattern from `vmcs.cpp::write_vmcs_host_fields()`
  - `appex_ref_vmcs.c/h` — Guest state plan building pattern from `vmcs.cpp::write_vmcs_guest_fields()`
  - `appex_ref_controls.c/h` — Control field setup pattern from `vmcs.cpp::write_vmcs_ctrl_fields()`
  - `appex_ref_ept.c/h` — EPT paging structure concepts from `ept.cpp/h`
  - `appex_ref_vmx.c/h` — VMXON/VMCS region allocation concepts

## BSD 2-Clause Licensed Code (Conceptual Reference)

### SimpleVisor (https://github.com/ionescu007/SimpleVisor)
- **License**: BSD 2-Clause
- **Copyright**: Copyright (c) 2016 Alex Ionescu
- **License file**: `third_party/SimpleVisor/LICENSE` (extracted from README.md)
- **Used as**: Conceptual reference for per-CPU VMX lifecycle design
- **Adapted patterns** (concept only, no code copied):
  - Per-CPU VP_DATA embedding VMXON region in page-aligned structure
  - `KeGenericCallDpc` broadcast for parallel per-CPU VMXON/VMXOFF
  - Unload via callback to each CPU for VMXOFF+CR4+GDTR/IDTR restore
  - CR0/CR4 fixed-bit application before VMXON
  - VP_DATA lifecycle: allocate → probe → enter root → setup VMCS → launch

## What Was NOT Copied

- **HyperDbg** (GPL v3): Only used as conceptual reference for VMX/EPT debugging patterns. No code copied.
- **hypervisor-for-beginners**: Conceptual reference only. No code copied.
- **AEHD (Android Emulator Hypervisor Driver)**: Kept in `third_party/` as separate reference. Not used in refcore.

## File-Specific Attribution

Each refcore source file contains the following header:

```
/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 */
```

## No GPL Code

This project contains **zero GPL code**. All adapted code is from MIT-licensed projects.
HyperDbg (GPL v3) is used exclusively as a conceptual reference — no code, headers, or
algorithms were copied from it.
