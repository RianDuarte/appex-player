# BOOTFAST Kernel Stack Risk Rule

## Regra

Nenhuma função no `AppexDeviceControl` ou em qualquer handler de IOCTL
pode declarar struct local cujo tamanho exceda **512 bytes** sem justificativa
documentada e aprovação de auditoria de stack.

## Por quê

O kernel stack no Windows x64 é limitado (tipicamente ~12-16KB).
A função `_chkstk` é chamada pelo compilador quando o frame total excede
**4KB (1 página)**. Se `_chkstk` falha ao tocar a página de guarda, o
sistema bugcheck com `PAGE_FAULT_IN_NONPAGED_AREA (0x50)` —
o padrão observado nos dumps 5E.

## Stack Budget

| Categoria | Limite | Nota |
|---|---|---|
| Frame total de qualquer handler | < 4KB | Evita _chkstk |
| Locais inline no AppexDeviceControl | < 512 bytes | Apenas cópias de input pequenas |
| Heap alocado (NonPagedPool) | Ilimitado | Preferir sobre stack |
| Ponteiros para buffer IRP | Sempre preferível | METHOD_BUFFERED |

## Padrão Correto

```c
// RUIM: struct grande no stack
APPEX_LARGE_RESULT res;  // 7KB — causa _chkstk crash
AppexSomeHandler(&res);

// BOM: ponteiro para buffer do IRP
PAPPEX_LARGE_RESULT res;
status = AppexGetBufferedOutput(Irp, irpSp, sizeof(*res), (PVOID*)&res);
AppexSomeHandler(res);
```

## Padrão Correto para Handlers Pesados

```c
// RUIM: lógica pesada inline no case
case IOCTL_HEAVY: {
    APPEX_BIG_STRUCT big;  // 4KB+ no stack
    // ... dezenas de locais ...
    break;
}

// BOM: extraído para função separada
case IOCTL_HEAVY:
    status = AppexHandleHeavy(Irp, irpSp, ...);
    break;
```

## O que o Stack Guard Testa

- `test_appex_stack_guard_offline.cpp` valida que as regras acima
  são seguidas e que handlers pesados estão extraídos.
- Qualquer novo handler deve ser verificado contra estas regras
  antes de ser adicionado ao dispatch.
