# BOOTFAST-4G: HyperPlatform Subset License Notes

## Summary
Derivative definition files from HyperPlatform upstream have been created under `driver/appexhyper/oss/hyperplatform_subset/include/`. These files are derived from the MIT-licensed HyperPlatform project.

## Source
- **Project:** HyperPlatform
- **Author:** Satoshi Tanda
- **Upstream URL:** https://github.com/tandasat/HyperPlatform
- **Commit:** d8bbb21db3eff54c47a0e81ce74c86e9968802bb
- **Original license:** MIT (in `third_party/hyperplatform/upstream/LICENSE`)

## Derivative Files

| File | Origin | Content |
|---|---|---|
| `hp_common_subset.h` | `upstream/HyperPlatform/common.h` | Constants, enums, constexpr functions |
| `hp_ia32_type_subset.h` | `upstream/HyperPlatform/ia32_type.h` | MSR/VMCS constants, bitfield unions |

## License Obligations
The MIT license requires:
1. **Copyright notice preservation** — included at top of each derivative file:
   `Copyright (c) 2015-2019, Satoshi Tanda. All rights reserved.`
2. **Permission notice** — reference to LICENSE in upstream directory:
   `Use of this source code is governed by a MIT-style license that can be found in the LICENSE file.`
3. **"AS IS" warranty disclaimer** — referenced via LICENSE file

## Compliance
| Requirement | Status | Evidence |
|---|---|---|
| Copyright notice in derivatives | ✅ PRESERVED | Both files include the copyright header |
| Permission notice | ✅ PRESERVED | Reference to LICENSE file in each header |
| Upstream unmodified | ✅ INTACT | `git diff -- third_party/hyperplatform/upstream` = zero |
| LICENSE file present | ✅ PRESERVED | `third_party/hyperplatform/upstream/LICENSE` |

## Additional Notes
- These subset files are definitions-only (constants, enums, structs) — no executable code
- The MIT license permits use in proprietary projects with notice preservation
- No other HyperPlatform code has been copied or adapted
