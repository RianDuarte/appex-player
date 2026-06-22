# Fase 4.6 - Open Source Hypervisor Architecture Review

Data: 2026-06-22

## Escopo

Esta fase e apenas de analise arquitetural. O objetivo e usar projetos open-source como referencia para acelerar o APPEX Hypervisor sem trocar a base atual, sem merge cego e sem copiar codigo de licenca incompatível.

Nota pos-BSOD: esta Fase 4.6 e exclusivamente documental/arquitetural. Ela nao alterou codigo, nao fez build/sign/deploy e nao executou runtime. Portanto, qualquer BSOD observado em runtime Stage0A/Stage0B pertence as fases destrutivas anteriores de hypervisor, nao a esta revisao open-source.

Estado APPEX usado como base:

- Stage0C PASS: VMEXIT seguro, `VMXOFF` no stub, `CR4.VMXE` limpo, `CR8/RFLAGS/CLD` restaurados.
- Stage1 PASS: `CPUID` confirmado por `VM_EXIT_REASON = 0xA` e `VM_EXIT_INSTRUCTION_LEN = 0x2`.
- Stage2 Advance RIP: implementado, ainda nao executado.

Regras desta fase:

- Nao remover nem substituir o codigo atual.
- Nao executar runtime.
- Nao alterar Stage0C, Stage1 ou Stage2 runtime.
- Nao implementar Stage2 adicional.
- Nao implementar `VMRESUME`.
- Nao mexer em Android, EPT, input ou Free Fire.

## Fontes revisadas

- HyperPlatform: https://github.com/tandasat/HyperPlatform
- SimpleVisor: https://github.com/ionescu007/SimpleVisor
- hvpp: https://github.com/wbenny/hvpp
- gbhv: https://github.com/Gbps/gbhv
- hypervisor-for-beginners: https://github.com/rohaaan/hypervisor-for-beginners
- Bareflank: https://github.com/Bareflank/hypervisor

Notas das fontes:

- HyperPlatform se descreve como uma plataforma VT-x fina para pesquisa no Windows e destaca facilidade de extensao, WinDbg e licenca permissiva/MIT-style.
- SimpleVisor se descreve como uma referencia pequena, com cerca de 500 linhas de C e minimo assembly, mas alerta que nao e robusto para producao.
- hvpp se descreve como hypervisor Intel x64/VT-x leve em C++ para virtualizar um sistema ja em execucao; licenca MIT, com dependencias MIT/BSD.
- gbhv se descreve como framework VT-x Windows com EPT hooking; licenca CC-BY-4.0.
- hypervisor-for-beginners demonstra VMCS, EPT, stack VMM, multiprocessor bring-up e VM-exits; licenca GPL-2.0.
- Bareflank e um SDK de hypervisor em C++ com suporte Windows/Linux/UEFI; licenca MIT. Nesta fase entra apenas como referencia de arquitetura/SDK.

## Tabela executiva

| Projeto | Licenca | Pontos uteis | Riscos | O que importar para APPEX | O que evitar |
|---|---|---|---|---|---|
| HyperPlatform | MIT-style/permissiva | Organizacao Windows-driver, VM-exit filtering, EPT, multi-core, DbgPrint/WinDbg, teardown mais maduro | Projeto maior; importar demais pode apagar o aprendizado incremental do APPEX | Ideias de modulos `vmx.c`, `vmcs.c`, `vmexit.c`, `ept.c`, `per_cpu.c`; dispatcher por exit reason; wrappers de VMCS controls | Merge direto ou troca da base atual |
| SimpleVisor | BSD-like/custom permissiva com aviso "all rights reserved" e condicoes de redistribuicao | Minimalismo, pouca ASM, fluxo de hyperjacking/unhyperjacking, separacao OS-lib vs VMX core | O proprio projeto avisa que nao tem robustez/validacoes suficientes | Ideia de API minimalista e separacao `platform` vs `vmx core` | Copiar falta de validacao; confiar em VMX ops sem status |
| hvpp | MIT; dependencias MIT/BSD | C++ moderno, classes para VMCS/VM-exit, MSR bitmap, EPT abstraido, estrutura por processador | Abstracao C++ pode ser pesada para o momento; nota limitacao em sleep/hibernate | Ideia de `vcpu`, `vmexit_handler`, wrappers RAII conceituais traduzidos para C/WDK | Importar framework inteiro ou estilo C++ sem necessidade |
| gbhv | CC-BY-4.0 | EPT shadow hooking e fluxo educacional de EPT | CC-BY para codigo e incomum; area de hooking e mais sensivel que a fase atual | Conceitos de EPT permissions, split large pages, invalidacao, hook lifecycle | Copiar codigo; introduzir hooks antes de VMRESUME controlado |
| hypervisor-for-beginners | GPL-2.0 | Sequencia didatica: hardware checks, VMCS, EPT, stack VMM, multiprocessor, VM-exits | GPL-2.0 e incompatível se o APPEX nao for GPL; codigo antigo | Checklist de fases e nomes de arquivos didaticos | Copiar codigo GPL para o driver |
| Bareflank | MIT | Separacao SDK/core, arquitetura limpa, testes, documentacao, standards, exemplos | Muito maior que o APPEX; modelo SDK pode ser excesso agora | Ideia de fronteiras: platform layer, intrinsic layer, vcpu, exit dispatch, testabilidade | Usar como base direta agora |

## Comparacao por area

| Area | APPEX atual | Referencias | Recomendacao |
|---|---|---|---|
| VMCS setup | Ja faz setup incremental, controles, estado real e auditorias sem launch | HyperPlatform/hvpp tem wrappers mais maduros; hypervisor-for-beginners e bom checklist didatico | Criar `vmcs_setup.c` para controles, host state e guest state, mantendo auditorias atuais |
| VMXON/VMLAUNCH/VMRESUME lifecycle | VMXON/VMCS_LOAD/VMLAUNCH testado por estagios; sem VMRESUME ainda | SimpleVisor mostra lifecycle minimo; HyperPlatform/hvpp mostram lifecycle completo | Manter staged bring-up; so adicionar VMRESUME na Fase 4.6F |
| VM-exit handler | Hoje o stub ASM faz captura segura; ainda nao ha handler C completo | HyperPlatform/hvpp usam dispatch por exit reason | Fase 4.6A deve criar dispatcher limpo, mas inicialmente sem loop persistente |
| EPT | Nao implementar nesta fase; guest usa host CR3 | gbhv/hypervisor-for-beginners mostram EPT inicial; HyperPlatform/hvpp tem EPT mais maduro | Fase 4.6D criar apenas skeleton e estruturas, sem hooking |
| VPID | Ainda nao usado | HyperPlatform/hvpp podem guiar invalidacoes e capability checks | Adiar ate depois de VMRESUME loop estavel |
| MSR bitmap | Ainda nao ha bitmap dedicado | hvpp/HyperPlatform sao boas referencias | Fase 4.6C criar alocacao, layout e enable control, inicialmente interceptando poucos MSRs |
| CPUID handler | Stage1 confirmou CPUID; ainda nao ha emulacao/resume | SimpleVisor e hvpp sao referencias para handler minimo | Fase 4.6E: handler CPUID que avanca RIP e prepara retorno sem expor features falsas |
| Exception bitmap | Ja existe exception bitmap diagnostico incluindo #PF | HyperPlatform/hvpp usam politica por necessidade | Transformar bitmap diagnostico em politica configuravel por modo |
| Interrupt/NMI handling | PinBased diagnostico com external interrupt/NMI exiting solicitado em fases anteriores | HyperPlatform lida melhor com eventos/interrupcoes | Adiar injecao/event delivery; primeiro registrar/retornar seguro |
| Per-CPU state | Existem globals e target CPU; ainda precisa encapsular estado por CPU | HyperPlatform/hvpp/hypervisor-for-beginners usam per-CPU/vCPU state | Fase 4.6B criar `APPEX_VCPU` e `APPEX_PCPU_STATE` |
| Host stack handling | Host stack ja alocado e validado; breadcrumbs capturam RSP | SimpleVisor minimalista; HyperPlatform/hvpp mais estruturados | Mover stack para per-CPU state e manter guard/alinhamento |
| Safe VMXOFF/teardown | Stage0C/1 validaram VMXOFF no stub, CR4.VMXE, CR8/RFLAGS/CLD | Todos reforcam teardown controlado; hvpp nota problema de sleep/hibernate | Preservar caminho seguro como invariavel; criar `vmx_teardown.c` |
| Logging/debug | DbgPrint e logs user-mode por fases; sem DbgPrint no caminho critico | HyperPlatform usa WinDbg-friendly; hypervisor-for-beginners usa DbgView | Manter logs fora do stub critico; criar macros por nivel e buffers por CPU |
| Multi-core bring-up | Ainda conservador, foco em CPU alvo | HyperPlatform/hvpp e hypervisor-for-beginners trazem fluxo MP | Fase 4.6B antes de multi-core real; nunca misturar vCPU globals |

## O que vale importar como ideia

### Modulos sugeridos

Sem mover codigo imediatamente, a arquitetura alvo pode ser:

```text
driver/appexhyper/
  vmx/
    vmx_lifecycle.c      // VMXON, VMCS load, launch/resume orchestration
    vmcs_setup.c         // controls, host state, guest state
    vmexit_dispatch.c    // dispatch por exit reason
    vmexit_handlers.c    // cpuid, hlt, exceptions, msr, ept violations
    vmx_teardown.c       // vmxoff seguro, CR4.VMXE, cleanup
  state/
    pcpu_state.c         // estado por processador fisico
    vcpu_state.c         // VMCS, stacks, bitmaps e guest state por vCPU
  memory/
    ept.c                // skeleton futuro
    msr_bitmap.c         // alocacao e configuracao
  diag/
    breadcrumbs.c        // breadcrumbs persistentes
    vmx_audit.c          // auditorias no-launch
```

### Structs sugeridas

```c
typedef struct _APPEX_PCPU_STATE {
    ULONG ProcessorIndex;
    BOOLEAN VmxonActive;
    PHYSICAL_ADDRESS VmxonPa;
    PVOID VmxonVa;
    UINT64 SavedCr4;
    UINT64 SavedCr8;
    UINT64 SavedRflags;
} APPEX_PCPU_STATE;

typedef struct _APPEX_VCPU {
    ULONG ProcessorIndex;
    PVOID VmcsVa;
    PHYSICAL_ADDRESS VmcsPa;
    PVOID HostStackBase;
    PVOID HostStackTop;
    PVOID MsrBitmapVa;
    PHYSICAL_ADDRESS MsrBitmapPa;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 LastExitReason;
    UINT64 LastExitQualification;
    UINT64 LastInstructionLen;
} APPEX_VCPU;

typedef NTSTATUS (*APPEX_VMEXIT_HANDLER)(
    APPEX_PCPU_STATE* Pcpu,
    APPEX_VCPU* Vcpu,
    APPEX_VMX_EXIT_CONTEXT* ExitContext);
```

### Fluxo de dispatch sugerido

Primeiro em C, apos um stub seguro:

```text
VMEXIT stub
  salva estado minimo
  le exit reason/qualification/rip/rsp/len
  chama ou retorna para handler seguro conforme fase

vmexit_dispatch()
  reason = exit_reason & 0xffff
  switch reason:
    CPUID -> appex_vmexit_cpuid()
    HLT   -> appex_vmexit_hlt()
    EXCEPTION_OR_NMI -> appex_vmexit_exception()
    EPT_VIOLATION -> appex_vmexit_ept_violation()
    default -> appex_vmexit_unknown()
```

Para o APPEX, o primeiro dispatch nao deve executar `VMRESUME`. Ele deve apenas demonstrar que o handler calcula o proximo RIP e retorna status ao user-mode.

### Separacao setup/exit/teardown

Invariantes recomendadas:

- Setup nunca executa guest.
- Runtime destrutivo sempre fica em IOCTL separado e nomeado.
- Stub critico nao faz `DbgPrint`.
- VMXOFF seguro e restauracao de `CR8/RFLAGS/CLD` permanecem obrigatorios antes de completar IRP.
- Teardown e idempotente por CPU quando possivel.

## Politica de licenca

Nao copiar codigo sem analise de licenca.

- MIT/MIT-style/BSD-like: pode inspirar e possivelmente permitir copia com atribuicao, mas ainda preferir reimplementacao propria.
- CC-BY-4.0: evitar copiar codigo para kernel; usar apenas como referencia conceitual, com atribuicao se alguma ideia textual for documentada.
- GPL-2.0: nao copiar codigo para APPEX a menos que o APPEX assuma compatibilidade GPL. Usar apenas como checklist conceitual.
- Projetos educacionais: tratar como referencias, nao como fornecedores de codigo pronto.

## Plano incremental

### Fase 4.6A - VM-exit dispatch limpo

Objetivo: criar `vmexit_dispatch` sem `VMRESUME`.

Entregas:

- `APPEX_VMX_EXIT_CONTEXT`.
- Dispatcher por `ExitReasonBasic`.
- Handler CPUID stub que apenas valida `len == 2`.
- Resultado user-mode com handler escolhido.
- Runtime unico e separado depois de build/sign.

### Fase 4.6B - Per-CPU state

Objetivo: eliminar dependencia de globals soltos para runtime real.

Entregas:

- `APPEX_PCPU_STATE`.
- `APPEX_VCPU`.
- Host stack por CPU.
- VMXON/VMCS ownership por CPU.
- Breadcrumbs por CPU.

### Fase 4.6C - MSR bitmap

Objetivo: preparar interceptacao controlada de MSRs.

Entregas:

- Alocacao page-aligned do MSR bitmap.
- Helpers para set/clear RDMSR/WRMSR intercept.
- VMCS control para MSR bitmap.
- Auditoria no-launch de readback.

### Fase 4.6D - EPT skeleton

Objetivo: criar esqueleto EPT sem hooks.

Entregas:

- Capability audit de EPT.
- Estruturas PML4/PDPTE/PDE/PTE.
- Identity map minimo, preferencialmente large pages inicialmente.
- INVEPT helper.
- Nenhum hook de pagina nesta fase.

### Fase 4.6E - CPUID handler

Objetivo: handler CPUID controlado.

Entregas:

- Decodificar leaf/subleaf.
- Preservar valores por padrao.
- Mascarar apenas bits explicitamente definidos.
- Avancar RIP via helper comum.
- Ainda sem politica de stealth ampla.

### Fase 4.6F - VMRESUME loop controlado

Objetivo: primeiro loop com `VMRESUME`, limitado e observavel.

Entregas:

- Max-exit counter.
- Exit whitelist inicial: CPUID e HLT.
- Botao de escape por IOCTL/config.
- VMXOFF seguro quando o limite expirar.
- Logs/breadcrumbs por CPU.

## Decisao

Nao substituir o APPEX Hypervisor atual.

Importar apenas ideias arquiteturais:

- Dispatcher limpo inspirado em HyperPlatform/hvpp.
- Minimalismo de SimpleVisor, mas sem abandonar validacoes.
- Checklist didatico de hypervisor-for-beginners, sem copiar codigo GPL.
- EPT skeleton inspirado por HyperPlatform/hvpp/gbhv, sem hooks inicialmente.
- Separacao SDK/core de Bareflank apenas como norte de organizacao, nao como base direta.

## Status

- Codigo alterado: nenhum.
- Build: nao requerido.
- Assinatura: nao requerida.
- Deploy: nao requerido.
- Runtime executado: nenhum.
- Stage0C/Stage1/Stage2 runtime: nao alterados e nao executados.
