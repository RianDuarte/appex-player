# BOOTFAST-build-stale-binary-root-cause

**Por que o .sys antigo era stale e por que os BSODs anteriores não provavam falha do dispatch split**

---

## O problema do .sys stale

O `build_driver.bat` **falhou silenciosamente** durante vários ciclos de desenvolvimento. Quando o link encontrava erros (LNK2019, LNK1120), o script fazia `pause` e o usuário fechava o terminal sem perceber que o `.sys` não foi gerado.

O `.sys` que permanecia em `build\appexhyper.sys` era de um **build anterior bem-sucedido**, não do código atual. Isso significa que:

1. O desenvolvedor fazia alterações no código
2. Executava `build_driver.bat`
3. O build FALHAVA (link errors)
4. O `.sys` stale de build anterior era mantido
5. O desenvolvedor copiava o `.sys` stale para `C:\APPEXTest\`
6. Testava com o binário VELHO

## Causa raiz do build quebrado

O commit `BOOTFAST-CORE-DISPATCH-SPLIT1` adicionou `appex_ioctl_dispatch.c` com `AppexDispatchIoctl` e os handlers `Handle_*`. Estes handlers referenciam funções `extern` que são `static` em `driver.c`.

**Mas** `appex_ioctl_dispatch.c` foi projetado para ser `#include`d no final de `driver.c` (linha 12050), não compilado separadamente. Quando compilado separadamente, as referências `extern` para funções `static` em `driver.c` causam LNK2019.

O script de build (`build_driver.bat`) **não foi atualizado** para refletir esta arquitetura — ele nunca compilou `appex_ioctl_dispatch.c` separadamente, mas também nunca removeu a duplicata de `appex_bootfast_3c_minimal_vmcs.obj` que causava LNK4042, e o objeto stale `appex_5e2_vmcs_alloc.obj` causava LNK2019 por referenciar `AppexCompleteDeviceControl` (que mudou de `extern` para `static`).

## Por que os BSODs anteriores não provavam falha do dispatch split

Os BSODs `PAGE_FAULT_IN_NONPAGED_AREA` (0x50) ocorreram porque o `.sys` em teste era **anterior** ao dispatch split. O binário antigo ainda tinha o `AppexDeviceControl` com o switch monstruoso e handlers inline, causando `_chkstk`.

**O dispatch split nunca foi testado** porque:
1. O build nunca produziu um `.sys` com o dispatch split ativo
2. Todo `.sys` testado era PRÉ-dispatch-split
3. Os BSODs confirmam falha do código ANTIGO, não do novo

## Como o build agora garante limpeza

O step `[0/4]` foi adicionado ao `build_driver.bat`:

```
[0/4] Cleaning stale objects...
if exist "build\*.obj" del /Q "build\*.obj"
if exist "build\appexhyper.sys" del /Q "build\appexhyper.sys"
if exist "x64\Release\*.obj" del /Q "x64\Release\*.obj"
if exist "x64\Release\appexhyper.sys" del /Q "x64\Release\appexhyper.sys"
...
[0/4] Clean complete.
```

Isso garante que:
- Objetos `.obj` de builds anteriores são sempre removidos antes de compilar
- O `.sys` anterior é sempre removido antes do link
- O build **limpo** sempre é executado, não reutilizando objetos stale
- Qualquer erro de link será detectado imediatamente (não mascarado por `.sys` stale)

## Conclusão

O `.sys` antigo era stale porque o build estava quebrado e ninguém percebeu. O dispatch split nunca foi ativado. Com as correções do `BOOTFAST-CORE-BUILD-DISPATCH-FIX1`, o build agora:
1. Limpa objetos stale automaticamente
2. Compila corretamente (com `#include` do dispatch)
3. Linka sem erros
4. Produz `.sys` NOVO a cada build
