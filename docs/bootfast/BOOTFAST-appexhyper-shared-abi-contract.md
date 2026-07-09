# BOOTFAST-appexhyper-shared-abi-contract

## Path do Header
`shared/appexhyper/appexhyper_contract.h`

## Quem Pode Incluir
- Kernel driver C (após `ntddk.h`)
- User-mode C/C++ (após `windows.h` ou com fallback types)
- Offline tests
- Runtime tests

## Structs e Sizes

| Struct | Size (bytes) |
|--------|-------------|
| APPEXHYPER_BUILD_IDENTITY | 308 |
| APPEXHYPER_PING_RESULT | 32 |
| APPEXHYPER_VERSION_RESULT | 32 |
| APPEXHYPER_STATUS_RESULT | 44 |
| APPEXHYPER_SAFETY_FLAGS_RESULT | 48 |
| APPEXHYPER_BUILD_INFO_RESULT | 436 |
| APPEXHYPER_VMX_CAPABILITY_RESULT | ~100 |
| APPEXHYPER_ABI_SUMMARY | 52 |

## Versioning
- `APPEXHYPER_CONTRACT_VERSION` = 1 (versão do contrato)
- `APPEXHYPER_CONTRACT_ABI_VERSION` = 2 (versão ABI, bump de 1 para 2 na fase BOOTFAST-VMX-CLEAN-CAPABILITY1)
- `APPEXHYPER_CONTRACT_MAGIC` = 'HCPA'

## IOCTLs

| Function | Code | Struct |
|----------|------|--------|
| BUILD_IDENTITY | 0x900 | APPEXHYPER_BUILD_IDENTITY |
| PING | 0x901 | APPEXHYPER_PING_RESULT |
| GET_VERSION | 0x902 | APPEXHYPER_VERSION_RESULT |
| GET_STATUS | 0x906 | APPEXHYPER_STATUS_RESULT |
| GET_SAFETY_FLAGS | 0x907 | APPEXHYPER_SAFETY_FLAGS_RESULT |
| GET_BUILD_INFO | 0x908 | APPEXHYPER_BUILD_INFO_RESULT |
| GET_ABI_SUMMARY | 0x909 | APPEXHYPER_ABI_SUMMARY |
| GET_VMX_CAPABILITY | 0x90A | APPEXHYPER_VMX_CAPABILITY_RESULT |

## Regras para Adicionar IOCTL Futuro
1. Adicionar function code no shared header (ex: `APPEXHYPER_IOCTL_FUNC_NEW 0x90B`)
2. Adicionar `IOCTL_APPEXHYPER_NEW` usando `CTL_CODE`
3. Adicionar struct de resultado com Size/Version/Magic
4. Adicionar handler no kernel
5. Adicionar validação no runtime test
6. Atualizar `APPEXHYPER_CONTRACT_ABI_VERSION` se houver breaking change
7. IOCTLs 0x903-0x905 e 0x8F2-0x8F5 permanecem proibidos
