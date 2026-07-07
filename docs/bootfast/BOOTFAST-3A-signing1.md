# BOOTFAST-3A-SIGNING1 — Fix Driver Test Signing Flow

## Context

BOOTFAST-3A was blocked because `sc.exe start APPEXHyper` failed with error 577:
Windows could not verify the digital signature of the driver.

`signtool verify /v /pa build\appexhyper.sys` returned `No signature found`.

## Certificate Used

- Name: `AppexHyperTest`
- SHA1 thumbprint: `0F492204BBB15B52565FC1EBAE19B82D241E841E`
- Type: Self-signed test certificate
- Already present in:
  - `Cert:\LocalMachine\Root` (TrustedRoot)
  - `Cert:\LocalMachine\TrustedPublisher`
  - `Cert:\LocalMachine\My`
  - `Cert:\CurrentUser\My`
- Expires: Sat Dec 31 20:59:59 2039

Also present but not used: `APPEX Test Driver` (thumbprint `3EC5E87D540C9AE7F553BF5F475810331B0DCE30`),
`APPEX Test Driver 2` (thumbprint `58936F9FB35A1D605B8E108628DEC0D22FC13761`).

## Commands

### Check signing tools
```
Get-Command signtool.exe  # not in PATH
# signtool found at:
C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe
```

### Check Test Signing mode
```
bcdedit /enum | findstr /i testsigning
> testsigning             Yes
> nointegritychecks       Yes
> hypervisorlaunchtype    Off
```

### Sign the driver
```
signtool sign /v /fd SHA256 /a build\appexhyper.sys
```
Automatically selected `AppexHyperTest` (the certificate with latest expiry).

### Verify
```
signtool verify /v /pa build\appexhyper.sys   → PASS
signtool verify /v /kp build\appexhyper.sys   → FAIL (expected: test cert does not chain to MS root)
```

### Existing cert files in C:\APPEXTest
- `appex_test_driver.cer` / `appex_test_driver.pfx` / `appex_test_driver_nopass.pfx`
- `appexhyper.cer`
- `appex_test.cer`

## bcdedit Status

| Setting | Value |
|---|---|
| testsigning | Yes |
| nointegritychecks | Yes |
| hypervisorlaunchtype | Off |
| Secure Boot | N/A (no change) |

No reboot was required — Test Signing was already ON.

## Result

Driver loaded successfully after signing. BOOTFAST-3A completed PASS.
