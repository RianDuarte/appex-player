# BOOTFAST-4 OSS Graft Roadmap

## 4A - Selection and scaffold

- Choose the OSS engine.
- Create the APPEX adapter interface.
- Freeze the legacy runtime paths in docs.

## 4B - Upstream import

- Bring the chosen upstream engine into `third_party/<engine>/upstream/`.
- Preserve the original license and upstream documentation.

## 4C - Pure build

- Build the upstream engine outside APPEXHyper.
- Fix only upstream build issues needed to compile the untouched engine.

## 4D - Smoke test

- Validate the upstream engine in the safest possible offline or no-load form.
- Do not reintroduce APPEX runtime yet.

## 4E - Adapter integration

- Wire APPEX IOCTL/status plumbing to the offline adapter.
- Keep runtime disabled until the adapter is stable.

## 4F - First OSS VMX runtime

- Let the OSS engine own the first `VMXON` / `VMLAUNCH` sequence.
- Do not route through the legacy APPEX VMX core.

## 4G - APPEX payload on top

- Layer APPEX payload and telemetry logic on the working OSS engine.
- Keep the engine boundary explicit so future swaps remain possible.