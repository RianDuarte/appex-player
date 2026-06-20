# Fase 4.2 Safe — READ_FIELD SystemBuffer Fix

## Diagnóstico

Após a correção do VMCS_UNLOAD, o teste chegou a **54/55 PASS** sem BSOD.
A única falha era `VMCS_READ_FIELD`:

```
VMCS_READ_FIELD:
Field=0x0
Readback=0x0
Status=0x00000000
FAIL em VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF
```

## Causa Raiz

No handler de `IOCTL_APPEX_VMCS_READ_FIELD` (`driver.c:1128`), o código
usava `RtlZeroMemory` no SystemBuffer antes de chamar `AppexVmcsReadField`:

```c
RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
```

Como o IOCTL usa `METHOD_BUFFERED`, `inputBuffer` e `outputBuffer` apontam
para o **mesmo** SystemBuffer. O `RtlZeroMemory` apagava o campo `Field`
enviado pelo user-mode (`VMCS_LINK_POINTER = 0x2800`), fazendo o driver ler
o VMCS field 0 (VMCS_RO_EXIT_REASON ou similar) em vez do link pointer.

Compare com o handler de `IOCTL_APPEX_VMCS_WRITE_FIELD` (linha 1111) que
corretamente usava `RtlCopyMemory` e preservava os dados do input.

## Correção

**Arquivo:** `driver/appexhyper/driver.c:1128`

**Antes:**
```c
RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
```

**Depois:**
```c
RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
```

Isso copia os dados do input (incluindo `Field = 0x2800`) para o output antes
do processamento, idêntico ao que `WRITE_FIELD` já faz.

## Validação esperada

Após a correção, `AppexVmcsReadField` recebe `Field = 0x2800`, executa
`__vmx_vmread(0x2800, &Readback)`, e retorna `Readback = 0xFFFFFFFFFFFFFFFF`
(valor previamente escrito pelo `WRITE_FIELD`).

## Testes

### Driver
1. Compilar: `msbuild appexhyper.vcxproj` (ou build pelo WDK)
2. Assinar sem timestamp se necessário
3. Recarregar: `sc stop APPEXHyper; sc start APPEXHyper`

### Test
```powershell
cl /EHsc appexhyper_test.cpp
appexhyper_test.exe
```

### Critério de pronto
- [ ] `VMCS_READ_FIELD` imprime `Field=0x2800`
- [ ] `VMCS_READ_FIELD` imprime `Readback=0xFFFFFFFFFFFFFFFF`
- [ ] `VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF` **PASS**
- [ ] Total **55/55 PASS**
- [ ] Sem BSOD
- [ ] Driver recarrega sem erros
