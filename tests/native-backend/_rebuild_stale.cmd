@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "C:\Users\Rian\Desktop\appex player\tests\native-backend"
cl /nologo /EHsc /Fe:test_appexhyper_vmx_capability_runtime.exe test_appexhyper_vmx_capability_runtime.cpp 2>&1
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Fe:test_appexhyper_vmx_msr_caps_runtime.exe test_appexhyper_vmx_msr_caps_runtime.cpp 2>&1
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Fe:test_appexhyper_vmxon_off_runtime.exe test_appexhyper_vmxon_off_runtime.cpp 2>&1
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Fe:test_appexhyper_vmcs_alloc_load_runtime.exe test_appexhyper_vmcs_alloc_load_runtime.cpp 2>&1
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Fe:test_appexhyper_vmcs_write_hlt_state_runtime.exe test_appexhyper_vmcs_write_hlt_state_runtime.cpp 2>&1
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Fe:test_appexhyper_contract_runtime.exe test_appexhyper_contract_runtime.cpp 2>&1
if errorlevel 1 exit /b 1
cl /nologo /EHsc /Fe:test_appexhyper_official_clean_ping.exe test_appexhyper_official_clean_ping.cpp 2>&1
