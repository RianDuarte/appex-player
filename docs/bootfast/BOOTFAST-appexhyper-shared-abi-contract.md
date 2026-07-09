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
| APPEXHYPER_ABI_SUMMARY | 48 |

## Versioning
- `APPEXHYPER_CONTRACT_VERSION` = 1 (versão do contrato)
- `APPEXHYPER_CONTRACT_ABI_VERSION` = 1 (versão ABI)
- `APPEXHYPER_CONTRACT_MAGIC` = 'HCPA'

## Regras para Adicionar IOCTL Futuro
1. Adicionar function code no shared header (ex: `APPEXHYPER_IOCTL_FUNC_NEW 0x90A`)
2. Adicionar `IOCTL_APPEXHYPER_NEW` usando `CTL_CODE`
3. Adicionar struct de resultado com Size/Version/Magic
4. Adicionar handler no kernel
5. Adicionar validação no runtime test
6. Atualizar `APPEXHYPER_CONTRACT_ABI_VERSION` se houver breaking change
7. IOCTLs 0x903-0x905 e 0x8F2-0x8F5 permanecem proibidos
