# BOOTFAST-4B: HyperPlatform License Audit

## Identification
- **Project:** HyperPlatform
- **Author/Copyright Holder:** Satoshi Tanda (2015-2022)
- **License:** MIT License
- **LICENSE file location:** `third_party/hyperplatform/upstream/LICENSE`
- **LICENSE also preserved at:** `third_party/hyperplatform/LICENSE` (copy)

## License Terms
The MIT License (MIT):

> Permission is hereby granted, free of charge, to any person obtaining a copy
> of this software and associated documentation files (the "Software"), to deal
> in the Software without restriction, including without limitation the rights
> to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
> copies of the Software, and to permit persons to whom the Software is
> furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all
> copies or substantial portions of the Software.

## Obligations
1. **Copyright notice preservation:** The above copyright notice must be included in all copies or substantial portions of the Software.
2. **Permission notice preservation:** The permission notice (full MIT text) must be included.
3. **No warranty:** THE SOFTWARE IS PROVIDED "AS IS". APPEX must not represent upstream as warranted.

## Compliance Status
| Requirement | Status | Evidence |
|---|---|---|
| LICENSE preserved in upstream/ | ✅ PASS | `third_party/hyperplatform/upstream/LICENSE` |
| LICENSE preserved in third_party/ | ✅ PASS | `third_party/hyperplatform/LICENSE` (copy) |
| Copyright notice intact | ✅ PASS | "Copyright (c) 2015-2022 Satoshi Tanda" preserved |
| No removal of notices | ✅ PASS | No files modified |

## Compatibility with APPEXHyper
- **APPEX license:** Proprietary / All rights reserved (APPEX)
- **HyperPlatform license:** MIT (permissive)
- **Compatibility:** ✅ Compatible. MIT-licensed code can be used in proprietary projects, provided the MIT copyright notice is included.
- **Distribution:** If APPEXHyper is distributed with HyperPlatform code (modified or unmodified), the MIT notice must accompany it.
- **Static/Dynamic linking:** MIT imposes no additional restrictions on linking.

## Risks
| Risk | Severity | Mitigation |
|---|---|---|
| Notice removal in modified versions | Low | Policy: never remove upstream copyright notices |
| License compatibility with future AGPL components | Low | No AGPL planned; Plan B (hvpp) is also MIT |
| Accidental deletion of LICENSE during merge | Low | LICENSE preserved both in upstream/ and third_party/ root |

## Verdict
**✅ PASS — License is compatible.** MIT is a permissive open-source license that allows use in proprietary projects. The copyright notice must remain intact in all copies. This is satisfied.

## Plan B Trigger
If license were incompatible (e.g., GPL with proprietary-use restriction), the fallback engine is **hvpp** (also MIT-licensed).
