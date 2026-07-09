# BOOTFAST-VMX-CLEAN-CAPABILITY1 — Safe VMX Capability Reporting

## Objetivo
Adicionar relatório seguro de capacidade VMX ao driver APPEXHyper oficial limpo, consultando CPUID e MSRs de capacidade VMX **somente para leitura**, sem executar VMXON.

## Status: PASS

Executado como PASS-OFFLINE inicialmente, depois promovido a PASS via BOOTFAST-VMX-CLEAN-CAPABILITY-RUNTIME1 (TestSigning ON, runtime 0x90A executado).

## Resultados

### Build
- **Status:** PASS
- **Arquitetura:** x64 (AMD64)
- **WDK:** 10.0.28000.0
- **Visual Studio:** 2026 Community v18.7.3
- **sys:** `driver/appexhyper_official_clean/build/appexhyper.sys`
- **Tamano:** 14336 bytes (unsigned), 21456 bytes (após assinatura)
- **SHA256 (unsigned):** `9c9de09cb8ee78a9640d886c13ddc0d69d9587ea32c49b062ccd9a9ed30f4391`
- **PDB:** `build/appexhyper.pdb` (225280 bytes)
- **MAP:** `build/appexhyper.map` (20382 bytes)
- **Legacy refs:** Nenhuma
- **HyperPlatform refs:** Nenhuma

### Sign
- **/pa:** PASS
- **/kp:** FAIL (esperado para self-signed)
- **Certificado:** APPEX Test, thumbprint `66E6A4B9587B0DF2023C68AA4A5BBFC186ED1DAF`

### Deploy
- **MATCH:** 1
- **Destino:** `C:\APPEXTest\appexhyper.sys`

### Verify
- **VERIFIED:** 1
- **Signed:** 1
- **Service state:** 1060 (não instalado)

### Offline Test
- **Teste:** `tests/native-backend/test_appexhyper_vmx_capability_offline.exe`
- **Resultado:** 35/35 PASS, 0/35 FAIL

### Runtime Test
- **Executado via BOOTFAST-VMX-CLEAN-CAPABILITY-RUNTIME1**
- **Resultado:** 35/35 PASS, 0/35 FAIL
- **1 ciclo executado**
- **VMX capability real coletada:** CPUID VMX=YES, FeatureControl locked=YES outsideSMX=YES, VMX_BASIC readable=YES revision=0x13 regionSize=1280 memType=6 trueCtrls=YES
- **VmxAllowedForNextPhase:** YES

### Player
- **AppexHyperClient atualizado:** chamada `GetVmxCapability` incluída em `GetFullStatusSnapshot`
- **Engine.cpp atualizado:** exibe campos de VMX capability no console

## Garantias
- RuntimeAllowed = 0 ✅
- FinalHardBlock = 1 ✅
- VmxEnabled = 0 ✅
- VmcsAllocated = 0 ✅
- VmlaunchAllowed = 0 ✅
- AndroidBootAllowed = 0 ✅
- Nenhum VMXON executado ✅
- CR4.VMXE não alterado ✅
- Nenhum VMCS ✅
- Nenhum VMLAUNCH ✅
- Apenas CPUID/MSR read-only ✅
