# BOOTFAST-VMX-CLEAN-CAPABILITY-RUNTIME1 — VMX Capability Runtime Execution

## Objetivo
Executar runtime seguro do IOCTL 0x90A GET_VMX_CAPABILITY para coletar dados reais de CPUID e MSRs de capacidade VMX, sem executar VMXON.

## Status: PASS

## Pré-requisitos
- **TestSigning:** ON ✅
- **SecureBoot:** OFF ✅
- **HVCI/Memory Integrity:** OFF (VBS=0) ✅
- **Build anterior:** PASS (BOOTFAST-VMX-CLEAN-CAPABILITY1) ✅

## Build
- sys size: 14336 bytes (unsigned)
- SHA256: 9c9de09cb8ee78a9640d886c13ddc0d69d9587ea32c49b062ccd9a9ed30f4391
- Legacy refs: Nenhuma

## Sign
- /pa: PASS
- Cert: APPEX Test / 66E6A4B9587B0DF2023C68AA4A5BBFC186ED1DAF

## Deploy / Verify
- MATCH: 1
- VERIFIED: 1

## Runtime

### Service Lifecycle
1. sc.exe create APPEXHyper type= kernel start= demand binPath= "\??\C:\APPEXTest\appexhyper.sys" → OK
2. BINARY_PATH_NAME: `\??\C:\APPEXTest\appexhyper.sys` ✅
3. sc.exe start APPEXHyper → RUNNING ✅
4. Teste executado → 35/35 PASS ✅
5. sc.exe stop APPEXHyper → STOPPED ✅
6. sc.exe delete APPEXHyper → OK ✅
7. sc.exe query APPEXHyper → 1060 ✅

### IOCTLs Chamados
- 0x900 BUILD_IDENTITY ✅
- 0x901 PING ✅
- 0x902 GET_VERSION ✅
- 0x906 GET_STATUS ✅
- 0x907 GET_SAFETY_FLAGS ✅
- 0x908 GET_BUILD_INFO ✅
- 0x909 GET_ABI_SUMMARY ✅
- **0x90A GET_VMX_CAPABILITY** ✅

Nenhum IOCTL proibido foi chamado.

### Resultado 0x90A

| Campo | Valor |
|-------|-------|
| RuntimeAllowed | 0 |
| FinalHardBlock | 1 |
| CpuidVmxSupported | 1 (YES) |
| CpuidHypervisorPresent | 0 (NO) |
| FeatureControlMsrReadable | 1 (YES) |
| FeatureControlLocked | 1 (YES) |
| FeatureControlVmxInsideSmx | 0 (NO) |
| FeatureControlVmxOutsideSmx | 1 (YES) |
| VmxBasicMsrReadable | 1 (YES) |
| VmxBasicRaw | 0x600000F000013 |
| VmxRevisionId | 0x13 |
| VmxRegionSize | 1280 (0x500) |
| VmxMemoryType | 6 (WB / Write-Back) |
| VmxTrueControlsSupported | 1 (YES) |
| VmxAllowedForNextPhase | 1 (YES) |
| VmxEnabled | 0 |
| VmcsAllocated | 0 |
| VmlaunchAllowed | 0 |
| AndroidBootAllowed | 0 |

### CPU
- Intel (CPUID VMX=1, Hypervisor=0, FEATURE_CONTROL locked/outsideSMX=1)
- VMX revision ID: 0x13 (VMCS revision)
- VMCS region size: 1280 bytes (0x500)
- Memory type: 6 (WB / Write-Back)
- True controls: supported

### Cleanup
- C:\APPEXTest\appexhyper.sys renomeado para `appexhyper.sys.LAST-PASS-VMX-CAPABILITY-RUNTIME1-CYCLE1`
- C:\APPEXTest\appexhyper.sys: não existe
- Minidumps: nenhum novo
- MEMORY.DMP: não existe
- Bugcheck: nenhum

## Próxima Fase Recomendada
**BOOTFAST-VMX-CLEAN-VMXON-OFF1** — pois `VmxAllowedForNextPhase = 1`.

## Garantias
- RuntimeAllowed=0 ✅
- FinalHardBlock=1 ✅
- VmxEnabled=0 ✅
- VmcsAllocated=0 ✅
- VmlaunchAllowed=0 ✅
- AndroidBootAllowed=0 ✅
- Nenhum VMXON executado ✅
- CR4.VMXE não alterado ✅
- Nenhum VMCS ✅
- Nenhum VMLAUNCH ✅
