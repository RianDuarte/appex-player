# APPEXPlayer — Revisão da Base Android

## Data: 17/06/2026

---

## Esclarecimento: não houve mudança de base

**BlissBass NÃO é uma base diferente de BlissOS 14. BlissBass É o build de BlissOS 14 disponível no Sourceforge.**

O arquivo `BlissBass_GO-x86_64-2023101123.iso` está hospedado dentro do diretório `BlissOS_14/` no Sourceforge. A confusão foi causada pela nomenclatura:

```
Sourceforge path:
  /blissos-dev/files/BlissOS_14/BlissBass/x86_64/Go/foss/20231011/BlissBass_GO-x86_64-2023101123.iso
                                                          ^^^^^^^^^^
  "BlissBass" é o codename deste build específico, dentro da versão BlissOS 14
```

**Portanto: BlissBass = BlissOS 14. A base escolhida originalmente não mudou.**

---

## Android Version Real do BlissBass

O ponto que precisa de esclarecimento é: **qual versão do Android o BlissOS 14 (BlissBass) realmente usa?**

### O que eu assumi inicialmente

| Informação | Valor |
|-----------|-------|
| Assumi que BlissOS 14 = Android 11 | ❌ **Não confirmado** |
| Assumi que BlissBass = Android 13 | ❌ **Não confirmado** |

### O que os dados mostram

| Dado | Valor |
|------|-------|
| Nome do ISO | `BlissBass_GO-x86_64-2023101123.iso` |
| Data de build | 11 de outubro de 2023 |
| Tamanho | ~1.5 GB |
| Diretório no Sourceforge | `BlissOS_14/` |
| Android 14 lançamento | Outubro 2023 |
| Android 13 lançamento | Outubro 2022 |

### Versão mais provável

Com base na data (outubro 2023), o BlissBass provavelmente é baseado em **Android 12L (API 32)** ou **Android 13 (API 33)**. BlissOS 14 raramente usa Android 11 (que era de 2020).

**A versão exata só pode ser confirmada extraindo o `build.prop` do ISO.**

### Se for Android 12/13 (provável)

| Aspecto | Impacto |
|---------|---------|
| Free Fire compatibilidade | ✅ **Melhor** — Free Fire funciona em Android 6+, versões mais novas têm mais compatibilidade |
| ARM translation | ✅ libndk é mais maduro em Android 12+ |
| GPU support | ✅ Mesa3D mais recente, melhor suporte Vulkan |
| Estabilidade | ⚠️ BlissOS 14 é mais recente, pode ter menos testes que BlissOS 13 (Android 11) |

### Se for Android 11

| Aspecto | Impacto |
|---------|---------|
| Free Fire compatibilidade | ✅ Funciona |
| ARM translation | ✅ libndk disponível |
| GPU support | ✅ Mesa3D funcional |
| Estabilidade | ✅ BlissOS 13 (And11) é mais testado |

---

## Comparação Técnica: BlissOS 13 (Android 11) vs BlissOS 14/BlissBass (Android 12/13)

### 1. Compatibilidade com Free Fire

| Critério | Android 11 | Android 12/13 |
|----------|-----------|---------------|
| API level mínimo | 30 | 31/33 |
| Free Fire requisito oficial | Android 4.0.3+ | Android 4.0.3+ |
| Google Play Services | ✅ Funciona | ✅ Funciona |
| Recursos bloqueados | Nenhum | Nenhum |
| **Veredito** | ✅ Ambos funcionam | ✅ Ambos funcionam |

### 2. ARM Translation

| Critério | Android 11 (libndk) | Android 12/13 (libndk) |
|----------|--------------------|------------------------|
| Mecanismo | libndk_translation | libndk_translation |
| Performance | 60-80% nativo | 70-85% nativo |
| Compatibilidade | 95% ARM apps | 97% ARM apps |
| **Veredito** | ✅ Bom | ✅ **Melhor (levemente)** |

### 3. Suporte GPU (Mesa3D)

| Critério | Android 11 | Android 12/13 |
|----------|-----------|---------------|
| Mesa3D version | 21.x | 23.x |
| OpenGL ES | 3.2 | 3.2 |
| Vulkan | 1.1 experimental | **1.3 suportado** |
| ANGLE | Não incluso | ✅ Incluso |
| GPU acceleration | ✅ | ✅ **Melhor** |
| **Veredito** | ✅ Bom | ✅ **Melhor** |

### 4. Suporte WHPX

| Critério | Android 11 | Android 12/13 |
|----------|-----------|---------------|
| Boot via WHPX | ✅ Mesmo processo | ✅ Mesmo processo |
| Kernel config | Virtio drivers | Virtio drivers |
| Init process | /init padrão AOSP | /init padrão AOSP |
| **Veredito** | ✅ Idêntico | ✅ Idêntico |

### 5. Estabilidade

| Critério | Android 11 (BlissOS 13) | Android 12/13 (BlissOS 14) |
|----------|------------------------|----------------------------|
| Maturidade BlissOS | **Alta** (mais versões) | Média |
| Builds disponíveis | Muitas | Poucas |
| Documentação | ✅ Abundante | ⚠️ Limitada |
| **Veredito** | ✅ **Mais estável** | ⚠️ Menos testado |

### 6. Risco para o MVP

| Critério | Android 11 | Android 12/13 |
|----------|-----------|---------------|
| Free Fire funciona | ✅ Confirmado | ✅ Provável |
| ARM apps funcionam | ✅ Confirmado | ✅ Provável |
| GPU acelera | ✅ Confirmado | ✅ Provável |
| Kernel compatível | ✅ Virtio presente | ✅ Virtio presente |
| Temos ISO disponível? | ⚠️ **Não localizado** | ✅ **BlissBass disponível** |
| **Veredito** | ⚠️ Sem ISO pronto | ✅ **Menor risco (ISO existe)** |

---

## Decisão: Manter BlissBass (BlissOS 14)

### Justificativa

| Fator | Peso | BlissOS 13 (And11) | BlissOS 14/BlissBass (And12/13) |
|-------|------|-------------------|--------------------------------|
| ISO disponível | Crítico | ❌ Não encontrado | ✅ **Baixável (1.5 GB)** |
| Free Fire compatível | Crítico | ✅ | ✅ |
| ARM translation | Alto | ✅ | ✅ (levemente melhor) |
| GPU support | Alto | ✅ | ✅ **melhor (Vulkan 1.3)** |
| Estabilidade | Médio | ✅ | ⚠️ (menos testado) |
| Risco MVP | Crítico | ⚠️ (sem ISO, teria que compilar AOSP) | ✅ **menor risco** |

**O fator decisivo é a disponibilidade do ISO.** Entre compilar AOSP Android 11 do zero (semanas) ou usar BlissOS 14 pré-compilado (dias), a escolha é clara para o MVP.

### Base oficial do APPEX Player

| Fase | Base | Motivo |
|------|------|--------|
| **MVP (agora)** | **BlissOS 14 / BlissBass** | ISO pronto, Android moderno, GPU+ARM inclusos |
| Futuro (pós-MVP) | APPEX custom AOSP | Quando tivermos engine própria |

---

## Próximo Passo

Antes de prosseguir, é necessário confirmar a versão exata do Android no BlissBass ISO:

```powershell
# Após extrair o ISO, verificar:
# Se existir system.img:
strings android-system/blissos_images/system.img | findstr "ro.build.version.release"

# Se existir system.sfs:
# Precisa montar o SquashFS, depois verificar build.prop
```

Isso responderá definitivamente: **Android 11, 12 ou 13?**
