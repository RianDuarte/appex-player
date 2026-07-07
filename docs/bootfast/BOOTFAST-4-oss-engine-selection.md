# BOOTFAST-4 OSS Engine Selection

## Selected engine

HyperPlatform is the first-choice OSS backend for the APPEXHyper graft.

## Why HyperPlatform first

- It is a Windows kernel VT-x hypervisor designed as a thin research platform.
- It already covers the VMX lifecycle patterns APPEXHyper needs to learn and reuse.
- It is MIT licensed.
- It is the best architectural fit for a clean wrapper-to-engine transplant.

## Risks

- The upstream repository is archived/read-only.
- Build requirements are stricter than the current APPEX wrapper and may require a compatible WDK/VS pair.
- The tree is larger than a minimal sample, so integration should stay narrow and adapter-driven.

## Plan B

If HyperPlatform becomes impractical to build or adapt, switch to hvpp as the fallback engine.

## Why hvpp is the fallback

- C++/x64 VT-x engine.
- Lightweight and modern.
- Also MIT licensed.
- Good second choice if HyperPlatform integration friction is too high.

## Use in APPEXHyper

The APPEX wrapper will call into an offline adapter first, then into the OSS engine initialization path, and only after that into any runtime VMX transition flow.