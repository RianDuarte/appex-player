# APPEXHyper HyperPlatform Import Staging

This directory is reserved for the controlled HyperPlatform graft into APPEXHyper.

Current state:

- APPEXHyper remains the primary project and driver wrapper.
- No HyperPlatform source has been edited in place here yet.
- Upstream source will stay isolated under `upstream/`.
- APPEX-specific adapter code lives outside the upstream tree.

Import policy:

1. Preserve upstream license and documentation unchanged.
2. Keep all APPEX adapter code outside `upstream/`.
3. Record the upstream URL and commit in `SOURCE_INFO.md`.
4. Adapt through wrapper layers first, never by rewriting upstream files directly.

The selected engine for the first graft attempt is HyperPlatform.