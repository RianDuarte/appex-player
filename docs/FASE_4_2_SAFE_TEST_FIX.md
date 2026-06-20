# Fase 4.2 Safe — Corrigir Teste READ_FIELD

## Diagnóstico

Test 10 (VMCS_WRITE_FIELD / VMCS_READ_FIELD) reportava 54/55 PASS.
A única falha era:

```
VMCS_READ_FIELD:
Field=0x0
Readback=0x0
Status=0x00000000
PASS DeviceIoControl
VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF [FAIL]
```

O campo `Field` era enviado como 0 em vez de `VMCS_LINK_POINTER (0x2800)`,
fazendo o driver ler o VMCS field 0 (que retorna 0) em vez do link pointer.

## Causa Raiz (driver)

Em `driver.c:1128`, o handler de `IOCTL_APPEX_VMCS_READ_FIELD` faz:

```c
RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
```

Isso zera todo o buffer do sistema (SystemBuffer), destruindo o valor de
`Field` que o input havia copiado. O `AppexVmcsReadField` então recebe
`Field=0` e lê o VMCS field errado.

Compare com `IOCTL_APPEX_VMCS_WRITE_FIELD` (linha 1111) que usa
`RtlCopyMemory(outputBuffer, inputBuffer, ...)` — mesmo sendo no-op quando
input e output apontam para o mesmo SystemBuffer (METHOD_BUFFERED), ele
preserva os dados do input.

**Correção necessária no driver:** trocar `RtlZeroMemory` por
`RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW))`.

## Correção aplicada (teste)

`tests/native-backend/appexhyper_test.cpp` — Test 10.3:

- Renomeado `rw` → `readReq` para clareza
- Inicialização explícita de todos os campos antes do IOCTL:
  `Field = VMCS_LINK_POINTER`, `Value = 0`, `Readback = 0`,
  `Status = 0`, `VmInstructionError = 0`
- Adicionado `#define VMCS_LINK_POINTER 0x2800ULL`
- `#define VMCS_LINK_POINTER` também usado no Test 10.2 (WRITE_FIELD)
- Validações pós-IOCTL:
  - `DeviceIoControl == TRUE`
  - `readReq.Status == STATUS_SUCCESS`
  - `readReq.Readback == 0xFFFFFFFFFFFFFFFF`
- `printf` separado por linha para `Field`, `Readback`, `Status`,
  `VmInstructionError`

## Critério de pronto

- [ ] `cl /EHsc appexhyper_test.cpp` compila sem erros
- [ ] `appexhyper_test.exe` roda 55/55 PASS
- [ ] Driver bug `RtlZeroMemory` corrigido em `driver.c:1128`
- [ ] Driver recompilado e reinstalado
- [ ] Sem BSOD
