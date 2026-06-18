# APPEXPlayer — NativeBackend: Estudo de Viabilidade Técnica

## Data: 17/06/2026

---

## 1. Componentes Obrigatórios de um Hypervisor VT-x/AMD-V

Um hypervisor nativo no Windows requer dois componentes principais:

```
User Mode (ring 3)              Kernel Mode (ring 0)
─────────────────               ────────────────────
NativeBackend.dll               appexhyper.sys
    │                                │
    ├── IOCTL interface              ├── DriverEntry / IRP handlers
    ├── Memory allocator             ├── VMXON / VMXOFF
    ├── VCPU scheduler               ├── VMCS manager
    └── Exit dispatcher              ├── EPT manager
                                     ├── MSR bitmap manager
                                     ├── VM-exit handler
                                     ├── Interrupt controller
                                     ├── APIC virtualization
                                     ├── Preemption timer
                                     └── Host state save/restore
```

### 1.1 Driver Kernel (appexhyper.sys)

| Componente | Descrição | Obrigatório? |
|-----------|-----------|-------------|
| **DriverEntry** | Ponto de entrada do driver, registro de IRP major functions | ✅ Sim |
| **VMXON** | Ativar VMX root mode em cada core lógico | ✅ Sim |
| **VMCS alloc** | Alocar e gerenciar VM Control Structure por VCPU | ✅ Sim |
| **VMLAUNCH/VMRESUME** | Iniciar/retomar execução do guest | ✅ Sim |
| **EPT setup** | Extended Page Tables para memória do guest | ✅ Sim |
| **MSR bitmaps** | Interceptar leituras/escritas de MSR | ✅ Sim |
| **I/O bitmaps** | Interceptar instruções IN/OUT | ✅ Sim |
| **VM-exit handler** | Decodificar e tratar 60+ razões de exit | ✅ Sim |
| **Interrupt injection** | Injetar interrupções no guest via VM-entry | ✅ Sim |
| **APIC virtualization** | APICv (opcional) ou APIC MMIO trapping | ⚠️ Alto |
| **EPT violation → MMIO** | Detectar e encaminhar acessos MMIO | ✅ Sim |
| **Host IDT** | Salvar/restaurar IDT do host nos exits | ✅ Sim |
| **Preemption timer** | Timer para timeslice da VCPU | ✅ Sim |
| **SMP support** | VMCS por core lógico, migração de VCPU | ✅ Sim |
| **IOCTL interface** | Comunicação com user-mode | ✅ Sim |

### 1.2 Biblioteca User-Mode (NativeBackend.dll)

| Componente | Descrição | Obrigatório? |
|-----------|-----------|-------------|
| **IOCTL wrappers** | Chamadas DeviceIoControl para o driver | ✅ Sim |
| **Partition allocator** | Gerenciar convidados (VMs) | ✅ Sim |
| **Memory allocator** | VirtualAlloc + mapeamento via driver | ✅ Sim |
| **VCPU thread pool** | Threads de execução por VCPU | ✅ Sim |
| **Exit dispatcher** | Roteamento de exits para handlers | ✅ Sim |
| **IHypervisorBackend** | Implementar interface do APPEX | ✅ Sim |

---

## 2. O Que WHPX Já Fornece Hoje

WHPX (Windows Hypervisor Platform) abstrai **todo** o hypervisor em uma API simples. A tabela abaixo mostra o que WHPX faz vs. o que teríamos que reimplementar:

| Funcionalidade | WHPX | NativeBackend |
|---------------|------|---------------|
| VMX root mode activation | ✅ Automático via WHPXInitialize() | ❌ Implementar VMXON em cada core |
| VMCS creation/management | ✅ Escondido (WHpCreatePartition) | ❌ Alocar, configurar ~100 campos VMCS |
| Guest memory mapping | ✅ WHpMapGpaRange() | ❌ Implementar EPT (4 níveis de página) |
| VCPU creation | ✅ WHpCreateVirtualProcessor() | ❌ VMCS por VCPU + VMLAUNCH |
| VM exit handling | ✅ Automático, callback com contexto | ❌ Decodificar ~60 exit reasons |
| MSR interception | ✅ WHpSetProperty | ❌ MSR bitmaps (2 páginas de 4KB) |
| I/O interception | ✅ Automático | ❌ I/O bitmaps (2 páginas de 4KB) |
| Interrupt injection | ✅ Via API | ❌ VM-entry interruption info field |
| APIC virtualization | ✅ Parcial (APIC write exit) | ❌ APIC MMIO trapping ou APICv |
| EPT violation → MMIO | ✅ Automático com GPA | ❌ Decodificar instrução + avançar RIP |
| Host state save/restore | ✅ Automático | ❌ Salvar/restaurar registers do host |
| Preemption timer | ✅ (via Hyper-V) | ❌ VMX preemption timer + LAPIC timer |
| SMP support | ✅ Automático | ❌ Gerenciamento de afinidade de core |
| Windows version compat | ✅ Mantido pela Microsoft | ❌ Testar em cada versão do Windows |

### Comparando APIs:

```cpp
// WHPX (3 chamadas):
WHPXInitialize();
WHpCreatePartition(&handle);
WHpMapGpaRange(handle, hostVa, gpa, size, flags);  // EPT configurado internamente

// Native (centenas de campos VMCS + EPT tables + bitmaps):
// Setup manual de:
//   - VMCS: ~100 campos (guest/host state, controls, etc.)
//   - EPT: PML4 → PDPT → PD → PT (4KB tables)
//   - MSR bitmaps: 2 páginas (8KB)
//   - I/O bitmaps: 2 páginas (8KB)
```

---

## 3. Estimativa de Linhas de Código por Componente

### Driver Kernel (ring 0 — C/ASM)

| Componente | Linhas Estimadas | Complexidade |
|-----------|-----------------|-------------|
| DriverEntry, IRP handlers, IOCTL | 800 | Média |
| VMXON/VMXOFF (per core) | 400 | Alta (ASM) |
| VMCS allocation + field setup | 1.500 | Alta (100+ campos) |
| VMLAUNCH/VMRESUME loop | 300 | Alta (ASM) |
| EPT (4-level page tables) | 1.500 | Alta |
| MSR bitmaps setup | 500 | Média |
| I/O bitmaps setup | 300 | Baixa |
| VM-exit handler (60 razões) | 3.000 | **Muito Alta** |
|   - CPUID (40+ leaves) | 500 | Média |
|   - MSR read/write (100+ MSRs) | 600 | Média |
|   - I/O port (decodificar + dispatch) | 400 | Média |
|   - EPT violation (MMIO) | 600 | Alta |
|   - HLT | 100 | Baixa |
|   - Exceptions (#PF, #GP, etc.) | 400 | Alta |
|   - APIC access | 300 | Alta |
|   - Preemption timer | 200 | Média |
| Interrupt injection | 400 | Alta |
| APIC virtualization | 1.000 | **Muito Alta** |
| Host state save/restore | 500 | Alta |
| SMP / per-core data | 600 | Alta |
| Memory allocation helpers | 400 | Média |
| Debugging / logging | 500 | Média |
| **Subtotal driver kernel** | **~12.000** | |

### Biblioteca User-Mode (ring 3 — C++)

| Componente | Linhas Estimadas | Complexidade |
|-----------|-----------------|-------------|
| IOCTL wrappers | 500 | Baixa |
| Memory manager | 600 | Média |
| VCPU thread pool | 500 | Média |
| Exit dispatcher | 400 | Média |
| IHypervisorBackend implementation | 600 | Baixa |
| **Subtotal user-mode** | **~2.600** | |

### Total: ~14.600 linhas de código

---

## 4. Complexidade de Cada Componente

### Alto — Requer domínio profundo de VMX

| Componente | Motivo |
|-----------|--------|
| **VM-exit handler completo** | ~60 exit reasons, cada um com tratamento específico. Alguns (EXCEPTION_NMI, APIC_ACCESS) são extremamente complexos. |
| **EPT e MMIO** | Decodificar instrução do guest para saber qual operação de memória ocorreu. Requer x86 instruction decoder. O WHPX já faz isso; teríamos que reimplementar. |
| **APIC virtualization** | APICv permite que guest acesse APIC sem exits, mas configuração é complexa. APIC MMIO trapping é mais simples mas causa exits em cada acesso. |
| **SMP / per-core data** | VMCS é por core lógico. Cada VCPU pode migrar entre cores. Requer sincronização complexa. |

### Médio — Bem documentado, mas trabalhoso

| Componente | Motivo |
|-----------|--------|
| **VMCS field setup** | Intel SDM Volume 3C documenta todos os campos. Trabalhoso mas mecânico. |
| **MSR bitmaps** | Qual MSR interceptar baseado no que o guest usa. Tentativa e erro. |
| **Interrupt injection** | VM-entry interruption info field é bem documentado. |

### Baixo — Mecânico/bem conhecido

| Componente | Motivo |
|-----------|--------|
| **DriverEntry, IOCTL** | Padrão de driver Windows. Exemplos no WDK. |
| **VMXON/VMXOFF** | ~30 linhas de assembly cada. |
| **Memory allocation** | VirtualAlloc + IOCTL para mapear EPT. |

---

## 5. Risco de Blue Screens (BSOD)

| Fase | Risco de BSOD | Justificativa |
|------|--------------|---------------|
| Desenvolvimento inicial | **Muito Alto** | Driver ring 0 sem teste. Qualquer erro no VMCS, EPT ou MSR bitmaps causa crash. |
| VM-exit handling | **Alto** | Tratamento incorreto de exit (especialmente EPT violation e exceptions) causa crash ou comportamento indefinido. |
| Interrupt injection | **Alto** | Injeção incorreta de interrupção pode causar crash no host. |
| Testes com kernel real | **Alto** | Kernel Linux faz operações complexas (MSR, CPUID, exceptions). |
| Estabilização | **Médio** | Após ~2 meses de testes, BSODs devem ficar raros. |
| Produção | **Baixo** | Com testes extensivos e verificações de segurança. |

### Estimativa: Esperar dezenas de BSODs durante o desenvolvimento.

---

## 6. Risco de Incompatibilidade com Windows 10/11

| Aspecto | Risco | Detalhes |
|---------|-------|----------|
| **VMX disponibilidade** | Baixo | Intel e AMD suportam há anos. Windows não bloqueia. |
| **Hyper-V conflito** | **Alto** | Se Hyper-V estiver ativo, VT-x está ocupado. NativeBackend falha. Requer Hyper-V desligado. |
| **Virtualization Based Security** | Médio | VBS usa Hyper-V. Com VBS ativo, VT-x não está disponível. |
| **Windows Update** | Médio | Atualizações podem mudar comportamento de segurança (Patch Guard, etc.). |
| **Driver signing** | **Crítico** | Windows 10/11 **exige** driver assinado para carregar. Test signing possível, mas distribuição exige WHQL. |
| **Versões do Windows** | Médio | Driver compilado para WDK específico. Pode funcionar em versões posteriores, sem garantia. |
| **Windows 11 24H2+** | Alto | Mudanças no kernel (cadência de updates) podem quebrar driver. |

---

## 7. Impacto de Anticheats

| Anticheat | Risco | Justificativa |
|-----------|-------|--------------|
| **Free Fire / Garena** | **Muito Alto** | Anticheat pode detectar driver desconhecido (não WHQL, não assinado por Microsoft). Pode banir ou bloquear. |
| **BattleEye** | Alto | Detecta módulos kernel não autorizados. Driver não WHQL = alto risco de detecção. |
| **Easy Anti-Cheat** | Alto | Similar. Drivers desconhecidos são frequentemente sinalizados. |
| **Vanguard (Riot)** | **Crítico** | Opera no boot, requer driver assinado pela Microsoft. Inviável sem WHQL. |

Para o NativeBackend ser usado com jogos que têm anticheat, o driver precisa:
1. **Ser assinado WHQL** (processo de semanas, ~$300 + testes)
2. **Não conflitar com detecção de VM** (o NativeBackend É um hypervisor, o jogo pode detectar)
3. **Ser atualizado constantemente** (cat-and-mouse com anticheats)

---

## 8. Necessidade de Assinatura de Driver

### Opções

| Método | Custo | Prazo | Limitações |
|--------|-------|-------|------------|
| **Test signing** | Grátis | Imediato | Só funciona em máquinas com BCDEdit testsigning ON. Não distribuir para usuários. |
| **WHQL (Microsoft)** | ~$300 + teste VeriSign | 4-8 semanas | Distribuição normal. Requer HLK/HCK tests. |
| **EV Code Signing** | ~$300/ano | 1-2 dias | Assina o driver mas não passa WHQL. Windows pode bloquear em sistemas sem testsigning. |
| **Kernel-mode driver sem assinatura** | ❌ **Bloqueado** | — | Windows 10/11 bloqueia carga de driver kernel não assinado. |

### Recomendação: Test signing durante desenvolvimento, WHQL para distribuição.

---

## 9. Estimativa Realista de Tempo (Desenvolvedor Solo)

### Premissas:
- Desenvolvedor experiente (conhece VMX, driver Windows, x86 ASM)
- Dedicação integral (40h/semana)
- Inclui tempo de debugging (BSODs)
- Exclui assinatura WHQL (processo burocrático)

| Fase | Duração | Entregável |
|------|---------|-----------|
| **Setup + VMXON** | 2 semanas | Driver que ativa VMX, cria VMCS, executa VMLAUNCH |
| **EPT + memória** | 2 semanas | Mapeamento de memória do guest via EPT |
| **VM-exit handling básico** | 4 semanas | HLT, CPUID, MSR, I/O exits |
| **MMIO + EPT violation** | 3 semanas | Decodificador de instrução + MMIO dispatch |
| **Interrupt handling** | 2 semanas | Injeção de interrupção, APIC básico |
| **IHypervisorBackend** | 1 semana | Adaptar para interface do APPEX |
| **Testes com kernel mínimo** | 2 semanas | Boot de kernel flat binary |
| **Testes com kernel Linux** | 4 semanas | Boot de kernel real, depuração |
| **Estabilização** | 4 semanas | Correção de bugs, tratamento de corner cases |
| **Documentação + WHQL** | 4 semanas | Preparação para submissão WHQL |

### Total estimado: ~28 semanas (~7 meses)

### Marcos:
```
Mês 1-2:  Driver funcional + VMXON + EPT + VM-exits básicos
Mês 3-4:  MMIO + Interrupts + Adaptação APPEX
Mês 5-6:  Testes com kernel real + estabilização
Mês 7:    WHQL + documentação
```

---

## 10. Conclusão e Recomendação

### Comparativo WHPX vs. NativeBackend

| Critério | WHPX (atual) | NativeBackend (futuro) |
|----------|-------------|----------------------|
| Linhas de código | **0** (usa API Windows) | ~14.600 |
| Tempo desenvolvimento | **0** (já pronto) | ~7 meses solo |
| Dependência | Hyper-V obrigatório | Nenhuma |
| Performance | Limitada (exits via Hyper-V) | Potencialmente melhor |
| BSOD risk | **0** (Microsoft mantém) | **Alto** (desenvolvedor solo) |
| Anticheat | **Baixo** (API legítima) | **Alto** (driver desconhecido) |
| Distribuição | Imediata | WHQL obrigatório (semanas) |
| Windows compat | Mantido pela MS | **Manutenção contínua** |

### Recomendação: FAZER O ANDROID FUNCIONAR VIA WHPX PRIMEIRO

**O NativeBackend deve ser desenvolvido APÓS o Android já estar funcionando via WHPX.**

Motivos:

1. **Meses de trabalho**: 7 meses solo para um backend que WHPX já fornece **gratuitamente**.

2. **BSODs durante desenvolvimento**: Cada BSOD é uma interrupção de dias no desenvolvimento do APPEX como um todo.

3. **Anticheat blocker**: Sem WHQL, o driver não pode ser distribuído. Com WHQL, anticheats ainda podem bloquear.

4. **Risco de desistência**: 7 meses de desenvolvimento de VMX driver sozinho é desgastante e tem alto risco de abandono.

5. **Android via WHPX já é o suficiente**: O usuário final precisa de Hyper-V ativo, que é um requisito razoável para um emulador Android.

### Caminho recomendado:

```
Fases 3-10:  Desenvolvimento completo via WHPX (único backend funcional)
Lançamento:  APPEXPlayer v1.0 com WHPX obrigatório
Pós-v1.0:    Se houver demanda, implementar NativeBackend
             - 7 meses de trabalho (estimado)
             - Driver assinado WHQL
             - Distribuição como alternativa opcional
```

### Risco de não fazer o NativeBackend agora:
- Usuários sem Hyper-V não podem usar o emulador.
- Dependência de tecnologia Microsoft (WHPX pode mudar).

### Risco de fazer o NativeBackend agora:
- Adicionar 7 meses ao cronograma antes de qualquer funcionalidade do Android.
- BSODs frequentes.
- Anticheat pode bloquear.
- Desenvolvedor solo pode não conseguir manter.

### Veredito: ⏳ Postergar (pós-v1.0)
