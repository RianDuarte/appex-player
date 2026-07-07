# BOOTFAST-3B-REPLAN1 — Guest Mode Decision for Next VMLAUNCH

## Context

We need a minimal guest that can execute a single HLT instruction and produce a
VM-exit with reason 12 (HLT). The guest must NOT reuse host state (CR3, GDTR,
IDTR, TR, selectors) and must NOT use host VA as guest RIP/RSP.

## Option A — Real Mode (Unrestricted Guest)

Requires VMX `unrestricted guest` capability.

### Pros
- Minimal setup: no page tables, no GDT, no protected mode transitions
- Guest RIP is a physical address directly (GPA = linear = physical)
- VMCS guest state is simple: CR0.PE=0, CR3=0, CR4=0
- Guest code = single byte `0xF4` (HLT)

### Cons
- Requires `unrestricted guest` CPU feature (IA32_VMX_PROCBASED_CTLS2 bit 7)
- If CPU lacks this feature, VMLAUNCH fails with VMFailValid
- Not all hypervisor-capable CPUs support unrestricted guest (some older Xeons)
- Mixed-mode (real+protected) can be complex if we later need protected mode

### VMCS Requirements (Real Mode)
- `GUEST_CR0` = 0x1 (PE=0, others as required by fixed bits)
- `GUEST_CR3` = 0
- `GUEST_CR4` = 0
- `GUEST_CS_SEL` = valid real-mode selector (e.g. 0xF000)
- `GUEST_CS_BASE` = selector * 16 (e.g. 0xF0000)
- `GUEST_CS_LIMIT` = 0xFFFF
- `GUEST_CS_ACCESS` = 0x009F (present, readable, writable, accessed)
- `GUEST_SS/DS/ES` = similar
- `GUEST_RIP` = GPA of HLT
- `GUEST_RSP` = GPA-based guest stack
- `GUEST_GDTR_BASE` = 0 (not used in real mode)
- `GUEST_GDTR_LIMIT` = 0xFFFF
- `GUEST_IDTR_BASE` = 0
- `GUEST_IDTR_LIMIT` = 0xFFFF
- No EPT required (if identity-map GPA=HPA)
- No guest page tables
- Secondary proc controls = unrestricted guest bit

### What Is NOT reused from host
- No host CR3
- No host GDTR/IDTR base
- No host TR selector/base
- No host selectors (CS/SS/DS/ES)

## Option B — Protected Mode Flat 32-bit

Works on any VMX-capable CPU. Does NOT require unrestricted guest.

### Pros
- Works universally (all VMX CPUs support protected mode with CR0.PE=1)
- Guest GDT can be minimal (4-5 entries: null, code32, data32, TSS null)
- Guest RIP/RSP are linear addresses (GPA-based identity mapping works)
- No page tables required if we set up identity mapping or EPT identity
- Easier transition to 64-bit later

### Cons
- Requires building a guest GDT in guest memory
- Requires guest CR0.PE=1 (protected mode enable)
- Slightly more VMCS fields to configure (GDT limit/base in guest state)
- If using EPT, the identity mapping must match the flat 32-bit linear space

### VMCS Requirements (Protected Mode Flat)
- `GUEST_CR0` = 0x80000021 (PE=1, NE=1, ET=1, fixed bits from IA32_VMX_CR0_FIXED0)
- `GUEST_CR3` = 0 (no paging in flat 32-bit)
- `GUEST_CR4` = 0 (or minimal from IA32_VMX_CR4_FIXED0)
- `GUEST_CS_SEL` = 0x8 (index 1, RPL 0)
- `GUEST_CS_BASE` = 0
- `GUEST_CS_LIMIT` = 0xFFFFFFFF
- `GUEST_CS_ACCESS` = 0xC09B (present, DPL=0, code, read, accessed)
- `GUEST_SS_SEL` = 0x10 (index 2, RPL 0)
- `GUEST_SS_BASE` = 0
- `GUEST_SS_LIMIT` = 0xFFFFFFFF
- `GUEST_SS_ACCESS` = 0xC093 (present, DPL=0, data, read/write, accessed)
- `GUEST_DS/ES_SEL` = same as SS or 0x10
- `GUEST_DS/ES_BASE` = 0
- `GUEST_DS/ES_LIMIT` = 0xFFFFFFFF
- `GUEST_DS/ES_ACCESS` = 0xC093
- `GUEST_GDTR_BASE` = GPA of guest GDT
- `GUEST_GDTR_LIMIT` = (GDT_SIZE - 1)
- `GUEST_IDTR_BASE` = 0 (no interrupts needed for 1 HLT)
- `GUEST_IDTR_LIMIT` = 0xFFFF
- `GUEST_TR_SEL` = 0 (no task switching needed)
- `GUEST_TR_BASE` = 0
- `GUEST_TR_LIMIT` = 0x67
- `GUEST_TR_ACCESS` = 0x8B (present, busy 32-bit TSS)
- `GUEST_RIP` = GPA of HLT instruction
- `GUEST_RSP` = GPA-based guest stack

### Guest GDT (5 entries, 40 bytes)
```
Offset 0: null descriptor (8 bytes zero)
Offset 8: CS descriptor (code, DPL=0, 32-bit, limit 4G)
Offset 16: SS descriptor (data, DPL=0, 32-bit, limit 4G)
Offset 24: DS descriptor (data, DPL=0, 32-bit, limit 4G) (or share SS)
Offset 32: TSS descriptor (minimal, for TR to point somewhere valid)
```

### What Is NOT reused from host
- No host CR3
- No host GDTR/IDTR base
- No host TR selector/base
- No host selectors (CS/SS/DS/ES)
- Guest GDT is built from scratch in guest memory

## Option C — Long Mode (64-bit)

Requires IA-32e mode, guest page tables, and EFER.LME=1.

### Pros
- Full 64-bit guest for future Android boot path
- Guest can run 64-bit code directly

### Cons
- Requires building guest page tables (at least one PDE + PTE + PML4 entry)
- Requires guest CR3 pointing to valid page table
- Requires EFER write in guest state
- Significantly more complex setup for a 1-HLT test
- Higher risk of VMLAUNCH failure due to invalid page table structure
- Overkill for a 1-HLT smoke test

### VMCS Requirements (Long Mode)
- Same as protected mode flat PLUS:
- `GUEST_CR0.PG=1, PE=1`
- `GUEST_CR4.PAE=1`
- `GUEST_EFER.LME=1, LMA=1`
- `GUEST_CR3` = GPA of PML4 table
- `GUEST_CS_ACCESS` = 0xA09B (L bit set for 64-bit code)
- Entry controls IA32E_MODE_GUEST = 1
- Guest page tables must identity-map GPA=HPA

### What Is NOT reused from host
- Same as protected mode, plus no host page tables, no host EFER

## Decision: Option B — Protected Mode Flat 32-bit

### Justification

1. **Works on all VMX CPUs** — does not require `unrestricted guest` capability.
2. **Minimal complexity increase** — only a 40-byte GDT in guest memory, no page tables.
3. **Explicit guest state separation** — guest GDT, guest selectors, guest segment bases are all defined by the contract, not copied from host.
4. **Straightforward memory model** — identity mapping (GPA = HPA) via EPT or direct mapping.
5. **Future-proof** — protected mode flat is a stepping stone to 64-bit long mode (add paging + EFER + PAE).
6. **Safe for 1-HLT** — guest code is still `0xF4` + any padding; the mode is just for VMCS validity.

### Required VMCS Fields (Protected Mode Flat)

Guest state (OWN, not from host):
- GUEST_CR0 (adjusted with IA32_VMX_CR0_FIXED0/1)
- GUEST_CR3 = 0
- GUEST_CR4 (adjusted with IA32_VMX_CR4_FIXED0/1)
- GUEST_RIP (GPA of HLT)
- GUEST_RSP (GPA-based, below RIP)
- GUEST_RFLAGS = 0x2
- GUEST_CS_SEL = 0x8
- GUEST_CS_BASE = 0
- GUEST_CS_LIMIT = 0xFFFFFFFF
- GUEST_CS_ACCESS = 0xC09B
- GUEST_SS_SEL = 0x10
- GUEST_SS_BASE = 0
- GUEST_SS_LIMIT = 0xFFFFFFFF
- GUEST_SS_ACCESS = 0xC093
- GUEST_DS_SEL = 0x10 (or 0x18)
- GUEST_DS_BASE = 0
- GUEST_DS_LIMIT = 0xFFFFFFFF
- GUEST_DS_ACCESS = 0xC093
- GUEST_ES_SEL = 0x10
- GUEST_ES_BASE = 0
- GUEST_ES_LIMIT = 0xFFFFFFFF
- GUEST_ES_ACCESS = 0xC093
- GUEST_FS/GS = null (0, base=0, limit=0, access=0x10000)
- GUEST_TR_SEL = 0x18 (custom; or 0 with valid access)
- GUEST_TR_BASE = GPA of dummy TSS (or 0 with TR access 0x8B)
- GUEST_TR_LIMIT = 0x67
- GUEST_TR_ACCESS = 0x8B
- GUEST_LDTR = null (0, base=0, limit=0, access=0x10000)
- GUEST_GDTR_BASE = GPA of guest GDT
- GUEST_GDTR_LIMIT = 39 (5 entries * 8 - 1)
- GUEST_IDTR_BASE = 0
- GUEST_IDTR_LIMIT = 0xFFFF
- GUEST_SYSENTER_CS = 0
- GUEST_SYSENTER_ESP = 0
- GUEST_SYSENTER_EIP = 0
- GUEST_DEBUGCTL = 0
- GUEST_DR7 = 0x400
- GUEST_PAT = 0x7040600070406ULL
- GUEST_EFER = 0
- GUEST_ACTIVITY = 0
- GUEST_INTERRUPTIBILITY = 0
- GUEST_PENDING_DBG = 0
- GUEST_VMCS_LINK_PTR = ~0ULL

Host state (always from current CPU, standard):
- HOST_CR0/CR3/CR4 (from CPU, adjusted)
- HOST_RSP/RIP (dedicated BOOTFAST3B2 restore context)
- HOST selectors (from CPU)
- HOST GDTR/IDTR/FS_BASE/GS_BASE/TR_BASE/SYSENTER (from CPU)
