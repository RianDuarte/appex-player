# Third-Party Code

## android-emulator-hypervisor-driver (AEHD)

- **Origin**: https://github.com/google/android-emulator-hypervisor-driver
- **Commit**: `84d47bedf13301d7ed73a8e46ca2576a96f3c64e`
- **Date**: 2025-11-12
- **License**: GNU General Public License v2 (GPL-2.0)
- **Copyright**: Google LLC

### License text

See `android-emulator-hypervisor-driver/LICENSE` for the full GPL v2 license.

### Use in APPEX

The AEHD project is a port of Linux KVM to Windows. APPEX uses it as:

1. **Reference architecture** — the three-level device model (top → VM → vCPU) and the KVM
   `kvm_x86_ops` vtable pattern influenced the APPEX architecture design.
2. **Struct adaptation** — certain data structure concepts (VM lifecycle, vCPU state, memory
   slots) were adapted into APPEX-native structs. These are NOT direct copies; they are
   simplified, APPEX-specific representations inspired by the KVM/AEHD model.
3. **VMX constants** — VMCS field encodings and MSR index constants (which are defined by
   Intel's architecture specification and are not copyrightable) are referenced.

### Attribution

When APPEX code is directly derived from AEHD, a comment including the origin and GPL
notice is added. Derived files are distributed under GPL v2.

### Files derived from AEHD

| APPEX file | AEHD source | Extent |
|-----------|-------------|--------|
| `driver/appexhyper/appex_aehd_adapter.c` | `include/linux/kvm_host.h`, `arch/x86/include/asm/kvm_host.h` | Struct adaptation, query infrastructure |
| `driver/appexhyper/inc/appex_aehd_adapter.h` | `include/linux/kvm_host.h` | Struct adaptation (APPEX-native) |

### Files NOT to import

The following AEHD components are NOT imported due to architectural differences,
licensing complexity, or being out of scope:

- `virt/kvm/kvm_main.c` — three-level NT device model is too coupled to AEHD's IOCTL model
- `arch/x86/kvm/vmx.c` — VMX runtime (APPEX has its own simpler VMX implementation)
- `arch/x86/kvm/svm.c` — AMD SVM (out of scope for now)
- `arch/x86/kvm/mmu.c` — EPT page table management (too complex for current phase)
- `arch/x86/kvm/lapic.c`, `ioapic.c`, `i8259.c`, `i8254.c` — device emulation (not yet needed)
- `include/linux/kvm.h` — uapi IOCTL definitions (APPEX uses different IOCTL codes)
- `ntkrutils.c` — NT API mapping (APPEX uses direct NT API calls)
- `asmgen/asmgen.c` — assembly generation (not needed)

### License compatibility

APPEX is licensed under GPL v2, which is compatible with AEHD's GPL v2 license.
No additional licensing restrictions are introduced.
