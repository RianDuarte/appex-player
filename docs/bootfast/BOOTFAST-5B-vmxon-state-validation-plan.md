# BOOTFAST-5B: VMXON State Validation Plan

## Objective
After successful VMXON/VMXOFF, validate VMX state with minimal read operations, still without VMCS and without VMLAUNCH.

## Scope
- Still NO VMLAUNCH
- Still NO VMRESUME
- Still NO VMCS setup
- Still NO guest
- Still one-shot gated

## Proposed Validations

### Option 1: Read IA32_VMX_BASIC after VMXON
- Verify revision ID matches expected
- Verify memory type
- No VMCS access needed

### Option 2: VMREAD of exit reason
- Requires VMCS to be loaded (VMPTRLD + VMREAD)
- RISK: VMREAD requires a valid VMCS region
- **Not recommended for 5B** — too close to VMCS runtime

### Option 3: CPUID leaf check after VMXON
- Verify `HYPERVISOR` bit in CPUID.1.ECX is NOT set (we are root)
- No VMCS needed
- Safe

### Option 4: Multiple VMXON/VMXOFF cycles
- Test that the sequence can be repeated
- Still gated — each cycle requires explicit RuntimeEnableOnce

## Recommendation
**Option 1 + Option 3 + Option 4** — safe, no VMCS, no guest.

### Safety Rules
- No VMREAD under any circumstances
- No VMPTRLD under any circumstances
- No VMCS region allocation
- No VMLAUNCH
- One-shot gate per operation
- Service always deleted after test
- If any step fails → stop, document, revert
