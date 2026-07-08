# BOOTFAST-core-load-unload-results

**Resultados dos ciclos de load/unload do core mínimo APPEXHyper**

## Ciclo 1 (planejado)

| Etapa | Resultado |
|-------|-----------|
| Build | PENDENTE (após reboot) |
| Deploy MATCH | PENDENTE |
| Verify VERIFIED | PENDENTE |
| Service create | PENDENTE |
| Service start | PENDENTE |
| IOCTL 0x904 | PENDENTE |
| IOCTL PING | PENDENTE |
| Service stop | PENDENTE |
| Service delete | PENDENTE |
| Cleanup | PENDENTE |
| Minidump novo | PENDENTE |

## Ciclo 2 (se necessário)

PENDENTE — executar apenas se ciclo 1 PASS.

## Ciclo 3 (se necessário)

PENDENTE — executar apenas se ciclos 1 e 2 PASS.
Máximo 3 ciclos.

## Observações

- O driver só será carregado com test signing ativo
- Nenhum runtime será executado
- IOCTLs proibidos (0x903, 0x905, 0x8F2, 0x8F4) não serão chamados
- Após cada ciclo, C:\APPEXTest será limpo
- Após cada ciclo, verificar C:\Windows\Minidump e MEMORY.DMP
