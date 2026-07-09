# BOOTFAST-VMX-CLEAN-CAPABILITY1 — Safe VMX Capability Reporting

## Objetivo
Adicionar relatório seguro de capacidade VMX ao driver APPEXHyper oficial limpo, consultando CPUID e MSRs de capacidade VMX **somente para leitura**, sem executar VMXON.

## Status: PASS-OFFLINE

Runtime test não foi executado porque TestSigning está OFF (exigiria reboot). Será executado em fase dedicada futura quando autorizado.

## Resultados

### Build
- **Status:** PASS
- **Arquitetura:** x64 (AMD64)
- **WDK:** 10.0.28000.0
- **Visual Studio:** 2026 Community v18.7.3
- **sys:** `driver/appexhyper_official_clean/build/appexhyper.sys`
- **Tamano:** 14336 bytes (unsigned), 21456 bytes (após assinatura)
- **SHA256 (unsigned):** `824eb2f480a05d136faffe8edbdb0526fd3151ec47dfb2e65d2ff2cbad17a729`
- **PDB:** `build/appexhyper.pdb` (225280 bytes)
- **MAP:** `build/appexhyper.map` (20382 bytes)
- **Legacy refs:** Nenhuma
- **HyperPlatform refs:** Nenhuma

### Sign
- **/pa:** PASS
- **/kp:** FAIL (esperado para self-signed)
- **Certificado:** APPEX Test, thumbprint `6765932ED32B498E117EB7E7186F31255B02BCEB`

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
- Seções validadas: IOCTL 0x90A, struct VMX_CAPABILITY_RESULT, ABI v2, IOCTLs proibidos ausentes, fonte sem VMXON/VMCS/VMLAUNCH, sem QEMU, sem HyperPlatform, driver offline tratado

### Runtime Test
- **Teste criado:** `tests/native-backend/test_appexhyper_vmx_capability_runtime.exe` (compilado, NÃO executado)
- **Motivo:** TestSigning OFF exige reboot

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
