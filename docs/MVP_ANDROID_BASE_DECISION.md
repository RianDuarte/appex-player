# APPEXPlayer — Etapa 3.1: Escolha da Base Android

## Data: 17/06/2026

---

## Opções Avaliadas

### A. AOSP Android 11 puro

**Descrição**: Android Open Source Project versão 11 (API 30), compilado do source para x86_64.

**Pré-requisitos**:
- Linux ou WSL2
- 150GB+ de disco
- 32GB+ de RAM
- JDK 11, Python, Git, Repo
- ~4 horas de compilação (1a vez)
- Manutenção de patches APPEX

**Tempo até primeiro boot**: 2-4 semanas (setup + compilação + debugging)

**Suporte a GPU**: ❌ Nenhum (precisa de driver HAL customizado)
**Suporte a input**: ❌ Nenhum (precisa de serviço de input customizado)
**Free Fire compatível**: ❌ Sem ARM translation
**ARM translation**: ❌ Não incluso (precisa integrar libndk_translation)
**Integração com APPEX**: ⚠️ Máxima liberdade, mas máximo trabalho
**Risco técnico**: Alto
**Pode evoluir para engine própria?**: ✅ Sim (máximo controle)

**Veredito**: ❌ **Inviável para MVP**. Meses de trabalho para um boot básico.

---

### B. Android-x86 9.0 (Pie)

**Descrição**: Port oficial do Android para x86. Versão estável 9.0-r2. Pre-built ISO disponível.

**Downloads**:
- ISO: `https://sourceforge.net/projects/android-x86/files/Release%209.0/`
- Tamanho: ~1.2 GB
- Kernel: 5.x com virtio, EXT4, Mesa3D

**Tempo até primeiro boot**: **Dias** (baixar ISO + extrair + configurar boot)

**Suporte a GPU**: ✅ Mesa3D (Gallium) — OpenGL ES 3.x, Vulkan (experimental)
**Suporte a input**: ✅ Mouse funciona como touchscreen nativamente
**Free Fire compatível**: ⚠️ Android 9, não 11 — Free Fire pode exigir 10+
**ARM translation**: ✅ libhoudini incluído
**Integração com APPEX**: ✅ Fácil (system.img + kernel + ramdisk)
**Risco técnico**: Baixo (maduro, testado)
**Pode evoluir para engine própria?**: ⚠️ Parcial (base é Android 9, limitado)

**Veredito**: ✅ **Melhor custo-benefício para MVP rápido, mas Android 9 pode limitar Free Fire.**

---

### C. BlissOS 14 (Android 11)

**Descrição**: Baseado em Android-x86, focado em jogos e desktop. Versão Android 11. Pre-built ISO.

**Downloads**:
- ISO: `https://sourceforge.net/projects/blissos-dev/`
- Tamanho: ~1.5 GB
- Kernel: 5.x LTS customizado
- GMS (Google Play Services) incluso

**Tempo até primeiro boot**: **Dias** (baixar ISO + extrair + configurar boot)

**Suporte a GPU**: ✅ Mesa3D + GPU acceleration (Intel, AMD, NVIDIA)
**Suporte a input**: ✅ Mouse + teclado + touchscreen nativos
**Free Fire compatível**: ✅ Android 11, GMS incluso
**ARM translation**: ✅ libndk (ARM→x86)
**Integração com APPEX**: ✅ Fácil (system.img + kernel + ramdisk)
**Risco técnico**: Baixo (BlissOS é maduro, base Android-x86)
**Pode evoluir para engine própria?**: ✅ Sim (Android 11, base sólida)

**Veredito**: ✅ **Recomendado para MVP — Android 11 + GMS + ARM translation já inclusos.**

---

### D. PrimeOS

**Descrição**: Android para desktop, focado em jogos. Base Android 9.

**Downloads**:
- ISO: `https://primeos.in/download/`
- Tamanho: ~1.8 GB
- Desktop experience

**Tempo até primeiro boot**: **Dias**

**Suporte a GPU**: ✅ Mesa3D
**Suporte a input**: ✅ Mouse + teclado + gamepad
**Free Fire compatível**: ⚠️ Android 9
**ARM translation**: ✅ libhoudini
**Integração com APPEX**: ✅ Fácil
**Risco técnico**: Baixo

**Veredito**: ❌ **Android 9, versão inferior ao BlissOS. Não escolhido.**

---

### E. Imagem Android-x86 Pré-compilada (Google Emulator)

**Descrição**: As system images do Android Emulator (Google) são AOSP compilado com aceleracão.

**Downloads**:
- SDK Manager: `system-images;android-11;google_apis;x86_64`
- Tamanho: ~800 MB

**Tempo até primeiro boot**: **Horas** (já compilado)

**Suporte a GPU**: ✅ GPU acelerada via ANGLE (OpenGL ES→DirectX)
**Suporte a input**: ⚠️ Requer ADB (não temos implementação própria)
**Free Fire compatível**: ❌ Sem ARM translation (Google API)
**ARM translation**: ❌ Não incluso
**Integração com APPEX**: ⚠️ kernel pode depender do QEMU
**Risco técnico**: Médio (depende de kernel + ramdisk do emulador)

**Veredito**: ❌ **Sem ARM translation, inviável para Free Fire.**

---

## Tabela Comparativa

| Critério | AOSP puro | Android-x86 9 | **BlissOS 14** | PrimeOS | Google img |
|----------|-----------|---------------|----------------|---------|------------|
| Android version | 11 | 9 | **11** | 9 | 11 |
| Tempo 1o boot | 2-4 semanas | **Dias** | **Dias** | Dias | **Horas** |
| GPU support | ❌ | ✅ Mesa3D | **✅ Mesa3D** | ✅ Mesa3D | ✅ ANGLE |
| Input nativo | ❌ | ✅ Touch | **✅ Touch** | ✅ Touch | ⚠️ ADB |
| ARM translation | ❌ | ✅ libhoudini | **✅ libndk** | ✅ libhoudini | ❌ |
| GMS/Play Store | ❌ | ⚠️ Opcional | **✅ Incluso** | ⚠️ Opcional | ✅ |
| Free Fire compatível | ❌ | ⚠️ And9 | **✅ And11** | ⚠️ And9 | ❌ |
| Integração APPEX | ⚠️ | ✅ | **✅** | ✅ | ⚠️ |
| Risco | Alto | **Baixo** | **Baixo** | Baixo | Médio |
| Evoluir engine própria | ✅ | ⚠️ | **✅** | ⚠️ | ❌ |

---

## Decisão: BlissOS 14 (Android 11) — BASE ESCOLHIDA

### Justificativa

| Motivo | Detalhe |
|--------|---------|
| **Android 11** | BlissOS 14 é baseado em Android 11. Free Fire requer Android 10+. |
| **GPU via Mesa3D** | Suporte a OpenGL ES via Gallium. Pode rodar Free Fire. |
| **ARM translation incluso** | libndk (ARM→x86) já integrado. Free Fire é ARM-only. |
| **GMS/Play Store incluso** | Free Fire baixa via Play Store. Evita sideload. |
| **Input nativo** | Mouse funciona como touchscreen. Teclado funciona. |
| **Boot rápido** | ISO pré-compilado. Extrair system.img + kernel + ramdisk. |
| **Kernel moderno** | Kernel 5.x LTS com virtio drivers. |
| **Evolução** | Android 11 permite migrar para engine própria depois. |
| **Comunidade ativa** | BlissOS tem comunidade grande, documentação, fóruns. |

### Como usar com APPEX

1. **Baixar ISO**: `bliss-v14.10.2-x86_64-OFFICIAL-2024XXX.iso`
2. **Extrair**: `system.img`, `kernel`, `ramdisk.img` do ISO
3. **Boot**: vm-manager carrega kernel + ramdisk, system.img via virtio-blk
4. **GPU**: Inicialmente framebuffer (via virtio-gpu 2D), depois Mesa3D
5. **Input**: virtio-input (touchscreen absoluto) + teclado
6. **ARM translation**: libndk já ativo no BlissOS

### Próximo passo imediato

Baixar ISO do BlissOS 14 e extrair:
```
system.img
kernel (bzImage)
ramdisk.img
vendor.img (se existir)
```

---

## Resumo da Decisão

```
AOSP puro      → ❌ Meses de trabalho, inviável para MVP
Android-x86 9  → ⚠️ Android 9 pode bloquear Free Fire
BlissOS 14     → ✅ ESCOLHIDO (And11 + GPU + ARM + GMS)
PrimeOS        → ❌ Android 9
Google img     → ❌ Sem ARM translation
```

**BlissOS 14 é o caminho mais curto para abrir Free Fire no APPEXPlayer.**

Documentação: https://docs.blissos.org/
Downloads: https://sourceforge.net/projects/blissos-dev/
