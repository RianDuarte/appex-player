# BOOTFAST-5E Driver Build Record

**Artefato**: `appexhyper.sys`

## Metadados

| Campo | Valor |
|---|---|
| **Build** | BOOTFAST-5E-BUILD-LINK-FIX2 |
| **Branch** | `safety/5.4-redesign-baseline` |
| **Commit** | Último: BOOTFAST-5E-BUILD-ENV-FIX1 |
| **Hash do fonte** | Inclui STACK-AND-LEGACY-GUARD1 + BUILD-ENV-FIX1 + BUILD-LINK-FIX2 |

## Arquivo Gerado

| Atributo | Valor |
|---|---|
| **Caminho** | `driver/appexhyper/x64/Release/appexhyper.sys` |
| **Tamanho** | 436.736 bytes |
| **SHA256** | A418E554762E3BF69E32284EAD76594C759AD955214FFD3EDEAA60391B31FC03 |
| **Timestamp** | 2026-07-08 02:29:39 |
| **Compilador** | MSVC 14.51.36231 |
| **SDK** | 10.0.26100.0 |
| **Build identity** | BOOTFAST-5E-BUILD-ID-PROVENANCE1 |
| **Build date** | Jul 8 2026 |
| **Build time** | 02:29:31 |
| **Git HEAD** | (embedded in identity) |

## Erros

**0 erros de compilação/link.**

## Warnings

~170 warnings preexistentes (não introduzidos por estas fases):
- C4201: anonymous struct/union (extensão não padrão)
- C4005: redefinição de macros IA32_VMX_* (headers conflitantes)
- C4996: ExAllocatePoolWithTag deprecated
- C4245: signed/unsigned mismatch
- C4100/C4189: parâmetros/variáveis não usados

## Bloqueios Preservados

- 0x8F2: hard-blocked (legacy guard)
- 0x8F4: hard-blocked (legacy guard)
- 0x8F3: não definido
- 0x8F5: não definido
- 3B2/3C: bloqueados
- 5.4 loop: bloqueado

## Próximo Passo

Copiar para C:\APPEXTest, executar prepare_appex_driver_for_runtime.ps1,
criar serviço, e rodar SAFE-RETRY3.
