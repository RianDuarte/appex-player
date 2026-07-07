# HyperPlatform Source Info

- Project name: HyperPlatform
- Upstream URL: https://github.com/tandasat/HyperPlatform.git
- Studied commit/hash: d8bbb21
- Import date: 2026-07-07
- License: MIT
- Import reason: preferred first OSS backend for APPEXHyper VMX graft
- Parts to use: VMX initialization flow, VM-exit lifecycle, CPU/VMCS setup patterns, unload flow, Windows kernel platform glue
- Parts not to use: direct APPEX runtime coupling, legacy APPEX VMX code paths, any adapter logic mixed into upstream files
- Status: staging only; upstream code not yet copied into this folder

Notes:

- HyperPlatform is archived/read-only upstream.
- The APPEX adapter will remain outside `upstream/`.