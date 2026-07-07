# BOOTFAST-3C Runtime2 Freeze Containment

Date: 2026-07-07

This note records the containment state after the 3C runtime2 freeze so the APPEXHyper workstream can continue without reloading the broken runtime path.

## Containment

- `sc.exe query APPEXHyper` returned 1060, so the service is not installed as a live service entry.
- `sc.exe stop APPEXHyper`, `sc.exe config APPEXHyper start= disabled`, and `sc.exe delete APPEXHyper` were issued as part of the containment pass.
- `C:\APPEXTest\appexhyper.sys` was quarantined to `C:\APPEXTest\appexhyper.sys.BROKEN_AFTER_3C_RUNTIME2_FREEZE`.
- No loadable `C:\APPEXTest\appexhyper.sys` remains under the original name.
- No runtime was launched in this containment phase.

## Evidence Snapshot

- Recent minidumps present under `C:\Windows\Minidump`.
- `C:\Windows\MEMORY.DMP` is not present on this machine.
- Recent System/Application events were sampled for context; no new APPEX runtime was started during collection.

## Outcome

The 3C runtime2 freeze is treated as a containment boundary. The next phase replaces the VMX backend instead of retrying the broken APPEX runtime path.