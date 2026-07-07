# BOOTFAST Reference Manifest

BOOTFAST-1 used local upstream checkouts for source reading only. The full
checkouts are intentionally local-only and ignored by this repository because
they are large, carry their own histories and licenses, and should not be mixed
into an APPEX commit.

The versioned source of truth for BOOTFAST-1 is `docs/bootfast/`.

## Studied Hypervisor References

| Local checkout | Origin | Studied commit |
| --- | --- | --- |
| `references/hypervisors/SimpleVisor` | `https://github.com/ionescu007/SimpleVisor.git` | `989d33b` |
| `references/hypervisors/HyperPlatform` | `https://github.com/tandasat/HyperPlatform.git` | `d8bbb21` |
| `references/hypervisors/hvpp` | `https://github.com/wbenny/hvpp.git` | `84b3f3c` |
| `references/hypervisors/gbhv` | `https://github.com/Gbps/gbhv.git` | `e6919eb` |
| `references/hypervisors/jonomango-hv` | `https://github.com/jonomango/hv.git` | `5f56620` |
| `references/hypervisors/hypervisor-for-beginners` | `https://github.com/SinaKarvandi/Hypervisor-From-Scratch.git` | `de59639` |

## Studied Android Boot References

| Local checkout | Origin | Studied commit |
| --- | --- | --- |
| `references/android_boot/cuttlefish` | `https://github.com/google/android-cuttlefish.git` | `9bb89e2` |
| `references/android_boot/crosvm` | `https://github.com/google/crosvm.git` | `bf78ff9` |
| `references/android_boot/cloud-hypervisor` | `https://github.com/cloud-hypervisor/cloud-hypervisor.git` | `854bd6b` |
| `references/android_boot/firecracker` | `https://github.com/firecracker-microvm/firecracker.git` | `4027850` |

## Notes

- Ranchu/goldfish and rust-vmm were recorded in BOOTFAST docs rather than
  versioned as full local source trees.
- No APPEX runtime code was copied from these references during BOOTFAST-1.
- Any future code import must go through a separate license review and commit
  scope.
