# BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1

## Objetivo
Criar e consolidar um contrato ABI compartilhado entre kernel e user-mode para o APPEXHyper oficial limpo.

## Shared Header
- Path: `shared/appexhyper/appexhyper_contract.h`
- Compatível com kernel C e user-mode C/C++
- Fallback types para ULONG/ULONGLONG/CHAR quando windows.h não incluído

## ABI Version
- `APPEXHYPER_CONTRACT_MAGIC = 'HCPA'`
- `APPEXHYPER_CONTRACT_VERSION = 1`
- `APPEXHYPER_CONTRACT_ABI_VERSION = 1`

## IOCTLs Permitidos
| Código | Nome | Descrição |
|--------|------|-----------|
| 0x900 | IOCTL_APPEXHYPER_BUILD_IDENTITY | Retorna identity do driver |
| 0x901 | IOCTL_APPEXHYPER_PING | Retorna ping counter e safety flags |
| 0x902 | IOCTL_APPEXHYPER_GET_VERSION | Retorna versão (Major=1, Minor=0, Patch=0) |
| 0x906 | IOCTL_APPEXHYPER_GET_STATUS | Retorna estado do driver/device e flags VMX |
| 0x907 | IOCTL_APPEXHYPER_GET_SAFETY_FLAGS | Retorna todas as flags de segurança |
| 0x908 | IOCTL_APPEXHYPER_GET_BUILD_INFO | Retorna metadados completos do build |
| 0x909 | IOCTL_APPEXHYPER_GET_ABI_SUMMARY | Retorna sumário ABI com sizes e safety flags |

Proibidos: 0x903, 0x904, 0x905, 0x8F2, 0x8F3, 0x8F4, 0x8F5.

## Structs
- `APPEXHYPER_BUILD_IDENTITY` (308 bytes)
- `APPEXHYPER_PING_RESULT` (32 bytes)
- `APPEXHYPER_VERSION_RESULT` (32 bytes)
- `APPEXHYPER_STATUS_RESULT` (44 bytes)
- `APPEXHYPER_SAFETY_FLAGS_RESULT` (48 bytes)
- `APPEXHYPER_BUILD_INFO_RESULT` (436 bytes)
- `APPEXHYPER_ABI_SUMMARY` (48 bytes)

## Runtime Result
- 3 ciclos completos
- 88/88 testes runtime PASS em cada ciclo
- 0 BSOD, 0 minidump, 0 MEMORY.DMP
- RuntimeAllowed=0, FinalHardBlock=1 em todas as respostas

## Status
**PASS**
