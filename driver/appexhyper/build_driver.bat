@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
echo ========================================
echo APPEXPlayer - Build appexhyper.sys (BOOTFAST-CORE-BUILD-DISPATCH-FIX1)
echo ========================================
echo.

REM BOOTFAST-CORE-BUILD-DISPATCH-FIX1: Clean stale objects before build
echo [0/4] Cleaning stale objects...
if exist "build\*.obj" del /Q "build\*.obj" 2>nul
if exist "build\appexhyper.sys" del /Q "build\appexhyper.sys" 2>nul
if exist "build\appexhyper.pdb" del /Q "build\appexhyper.pdb" 2>nul
if exist "build\appexhyper.map" del /Q "build\appexhyper.map" 2>nul
if exist "build\build_info.txt" del /Q "build\build_info.txt" 2>nul
if exist "x64\Release\*.obj" del /Q "x64\Release\*.obj" 2>nul
if exist "x64\Release\appexhyper.sys" del /Q "x64\Release\appexhyper.sys" 2>nul
if exist "x64\Release\appexhyper.pdb" del /Q "x64\Release\appexhyper.pdb" 2>nul
if exist "x64\Release\appexhyper.map" del /Q "x64\Release\appexhyper.map" 2>nul
echo [0/4] Clean complete.
echo.

if not defined WDK_ROOT set WDK_ROOT=C:\Program Files (x86)\Windows Kits\10
if not defined WDK_VER set WDK_VER=10.0.28000.0
echo WDK: %WDK_ROOT% (version %WDK_VER%)
echo.

set VCVARS="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% set VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% set VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% set VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% echo ERROR: Visual Studio not found. && pause && exit /b 1
echo Visual Studio: %VCVARS%
echo.

call %VCVARS%

set "BLD=x64\Release"
set "INCKM=%WDK_ROOT%\Include\%WDK_VER%\km"
set "INCSH=%WDK_ROOT%\Include\%WDK_VER%\shared"
set "INCUM=%WDK_ROOT%\Include\%WDK_VER%\um"
set "WLIB=%WDK_ROOT%\Lib\%WDK_VER%\km\x64"

if not exist build mkdir build
if not exist "%BLD%" mkdir "%BLD%"

echo [1/4] Assembling ASM files...
ml64.exe /Fo"%BLD%\vmx_helpers.obj" /c vmx_helpers.asm
if errorlevel 1 pause && exit /b %errorlevel%
ml64.exe /Fo"%BLD%\appex_54_vmx_entry_stub.obj" /c appex_54_vmx_entry_stub.asm
if errorlevel 1 pause && exit /b %errorlevel%
ml64.exe /Fo"%BLD%\vmx_asm.obj" /c vmx_asm.asm
if errorlevel 1 pause && exit /b %errorlevel%

echo [2/4] Compiling C files...
set "CLFLAGS=/c /nologo /W4 /O2 /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE"

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" driver.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" cpuid.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vcpu.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vmcs.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vmexit.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_stage0.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_aehd_adapter.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_cpuid.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_msr.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_guest_memory.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ept.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vmxon.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vmcs_smoke.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_full_vmcs_smoke.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_eptp_invept_smoke.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_final_prelaunch_vmcs_ept.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_first_vmlaunch_cpuid_exit.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_48c_open_source_guided.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51k_vm_lifecycle.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51r_vmcs3.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51s_vmcs4.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51t_guest0.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51u_guest1.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51v_entry0.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vcpu_lifecycle.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51l_vmcs_state_audit.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51m_per_cpu_state.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_51n_ept_builder.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4B-HOSTSTACK-PREFLIGHT: Dedicated host stack for VMX transitions (offline, no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_host_stack.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4C-STUB4-AUDIT: Incremental 4-HLT guest stub builder/validator (offline, no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_54_stub4.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4D-TRANSITION-CONTEXT-PREFLIGHT: VMX transition context contract (offline, no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_54_transition_context.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4E-ASM-CONTINUATION-AUDIT: Safe ASM continuation contract (offline, no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_54_asm_contract.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4G-INTEGRATION-PREFLIGHT: Offline integration plan for safe vCPU loop (no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_54_integration_preflight.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4H-ASM-WRAPPER-PREP: Context-aware ASM wrapper placeholders (no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_54_asm_wrapper_prep.c
if errorlevel 1 pause && exit /b %errorlevel%

REM 5.4I-RUNTIME-PLAN-CLOSE: Final offline runtime plan before first safe VMX re-entry (no VMX)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_54_runtime_plan.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-2: Offline VMX lifecycle contract (no VMX execution)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_vmx.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_5a_vmxonoff.c
if errorlevel 1 pause && exit /b %errorlevel%
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_5b_vmxon_state.c
if errorlevel 1 pause && exit /b %errorlevel%
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_5c_vmxon_controls.c
if errorlevel 1 pause && exit /b %errorlevel%
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_5e_vmcs_alloc.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-5E2-OSS-VMCS-ALLOC-IMPL1: HyperPlatform-style VMCS allocation scaffold
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_5e2_vmcs_alloc.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_build_identity.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3B-REPLAN1: Offline guest memory/state contract (no VMX, no runtime)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_guest_contract.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3B2-PREFLIGHT1: Offline VMCS preflight using safe guest contract (no VMX, no runtime)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3b2_vmcs_plan.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3B2-RUNTIME1: Safe VMCS + VMLAUNCH 1-HLT using guest contract (VMX runtime)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3b2_runtime.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3B2-VMENTRY-ERROR7-DIAG1: Offline VM-entry guest state diagnostic
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3b2_vmentry_diag.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3B2-RUNTIME2: Identity paging tables for VM-entry error 7 fix
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3b2_identity_paging.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3B2-VMCS-AUDIT1: Offline VMCS audit for error 7 diagnosis
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3b2_vmcs_audit.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1: Offline minimal VMCS plan (no VMX, no runtime)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3c_minimal_vmcs.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3C-RUNTIME1-PREFLIGHT: Real CPU capability/fixed-bits preflight (no VMCS setup, no launch)
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_bootfast_3c_runtime_preflight.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-3C-RUNTIME2-1HLT: REMOVED from safe commit (runtime 1HLT)

REM 5.1OSS-REFCORE1: OSS refcore source files
cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ref_vmx.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ref_controls.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ref_vmcs.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ref_ept.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ref_cpu.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_ref_vmx_lifecycle.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vmx_engine.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appex_vmx_metadata.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" oss\hyperplatform_adapter\appex_hyperplatform_adapter.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" oss\hyperplatform_adapter\appex_hyperplatform_bridge.c
if errorlevel 1 pause && exit /b %errorlevel%

cl.exe %CLFLAGS% /Iinc /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" /Ioss\hyperplatform_subset\include oss\hyperplatform_subset\appex_hyperplatform_subset.c
if errorlevel 1 pause && exit /b %errorlevel%

REM BOOTFAST-CORE-BUILD-DISPATCH-FIX1: IOCTL dispatch in driver.c (Handle_* functions in driver.c to access static backends)
REM appex_ioctl_dispatch.c removed from build - dispatch logic integrated into driver.c
REM Move .obj files to build directory
move /Y driver.obj "%BLD%\"
move /Y cpuid.obj "%BLD%\"
move /Y appex_vcpu.obj "%BLD%\"
move /Y appex_vmcs.obj "%BLD%\"
move /Y appex_vmexit.obj "%BLD%\"
move /Y appex_stage0.obj "%BLD%\"
move /Y appex_aehd_adapter.obj "%BLD%\"
move /Y appex_cpuid.obj "%BLD%\"
move /Y appex_msr.obj "%BLD%\"
move /Y appex_guest_memory.obj "%BLD%\"
move /Y appex_ept.obj "%BLD%\"
move /Y appex_vmxon.obj "%BLD%\"
move /Y appex_vmcs_smoke.obj "%BLD%\"
move /Y appex_full_vmcs_smoke.obj "%BLD%\"
move /Y appex_eptp_invept_smoke.obj "%BLD%\"
move /Y appex_final_prelaunch_vmcs_ept.obj "%BLD%\"
move /Y appex_first_vmlaunch_cpuid_exit.obj "%BLD%\"
move /Y appex_48c_open_source_guided.obj "%BLD%\"
move /Y appex_51k_vm_lifecycle.obj "%BLD%\"
move /Y appex_51r_vmcs3.obj "%BLD%\"
move /Y appex_51s_vmcs4.obj "%BLD%\"
move /Y appex_51t_guest0.obj "%BLD%\"
move /Y appex_51u_guest1.obj "%BLD%\"
move /Y appex_51v_entry0.obj "%BLD%\"
move /Y appex_vcpu_lifecycle.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_51l_vmcs_state_audit.obj "%BLD%\"
move /Y appex_51m_per_cpu_state.obj "%BLD%\"
move /Y appex_51n_ept_builder.obj "%BLD%\"
move /Y appex_ref_vmx.obj "%BLD%\"
move /Y appex_ref_controls.obj "%BLD%\"
move /Y appex_ref_vmcs.obj "%BLD%\"
move /Y appex_ref_ept.obj "%BLD%\"
move /Y appex_ref_cpu.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_ref_vmx_lifecycle.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_vmx_engine.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_vmx_metadata.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_hyperplatform_adapter.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_hyperplatform_bridge.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_hyperplatform_subset.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_host_stack.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_54_stub4.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_54_transition_context.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_54_asm_contract.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_54_integration_preflight.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_54_asm_wrapper_prep.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_54_runtime_plan.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_vmx.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_5a_vmxonoff.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_5b_vmxon_state.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_5c_vmxon_controls.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_5e_vmcs_alloc.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_5e2_vmcs_alloc.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_build_identity.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_guest_contract.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3b2_vmcs_plan.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3b2_runtime.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3b2_vmentry_diag.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3b2_identity_paging.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3b2_vmcs_audit.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3c_minimal_vmcs.obj "%BLD%\"
if errorlevel 1 pause && exit /b %errorlevel%
move /Y appex_bootfast_3c_runtime_preflight.obj "%BLD%\"
REM appex_bootfast_3c_runtime_1hlt.obj: REMOVED from safe commit (runtime 1HLT)

echo [3/4] Linking appexhyper.sys...
link.exe /OUT:"%BLD%\appexhyper.sys" /NOLOGO /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry /MACHINE:AMD64 /DEBUG /PDB:"%BLD%\appexhyper.pdb" /MAP:"%BLD%\appexhyper.map" "%BLD%\driver.obj" "%BLD%\cpuid.obj" "%BLD%\appex_vcpu.obj" "%BLD%\appex_vmcs.obj" "%BLD%\appex_vmexit.obj" "%BLD%\appex_stage0.obj" "%BLD%\appex_aehd_adapter.obj" "%BLD%\appex_cpuid.obj" "%BLD%\appex_msr.obj" "%BLD%\appex_guest_memory.obj" "%BLD%\appex_ept.obj" "%BLD%\appex_vmxon.obj" "%BLD%\appex_vmcs_smoke.obj" "%BLD%\appex_full_vmcs_smoke.obj" "%BLD%\appex_eptp_invept_smoke.obj" "%BLD%\appex_final_prelaunch_vmcs_ept.obj" "%BLD%\appex_first_vmlaunch_cpuid_exit.obj" "%BLD%\appex_48c_open_source_guided.obj" "%BLD%\appex_51k_vm_lifecycle.obj" "%BLD%\appex_51r_vmcs3.obj" "%BLD%\appex_51s_vmcs4.obj" "%BLD%\appex_51t_guest0.obj" "%BLD%\appex_51u_guest1.obj" "%BLD%\appex_51v_entry0.obj" "%BLD%\appex_vcpu_lifecycle.obj" "%BLD%\appex_51l_vmcs_state_audit.obj" "%BLD%\appex_51m_per_cpu_state.obj" "%BLD%\appex_51n_ept_builder.obj" "%BLD%\appex_ref_vmx.obj" "%BLD%\appex_ref_controls.obj" "%BLD%\appex_ref_vmcs.obj" "%BLD%\appex_ref_ept.obj" "%BLD%\appex_ref_cpu.obj" "%BLD%\appex_ref_vmx_lifecycle.obj" "%BLD%\appex_vmx_engine.obj" "%BLD%\appex_vmx_metadata.obj" "%BLD%\appex_hyperplatform_adapter.obj" "%BLD%\appex_hyperplatform_bridge.obj" "%BLD%\appex_hyperplatform_subset.obj" "%BLD%\appex_host_stack.obj" "%BLD%\appex_54_stub4.obj" "%BLD%\appex_54_transition_context.obj" "%BLD%\appex_54_asm_contract.obj" "%BLD%\appex_54_integration_preflight.obj" "%BLD%\appex_54_asm_wrapper_prep.obj" "%BLD%\appex_54_runtime_plan.obj" "%BLD%\appex_bootfast_vmx.obj" "%BLD%\appex_5a_vmxonoff.obj" "%BLD%\appex_5b_vmxon_state.obj" "%BLD%\appex_5c_vmxon_controls.obj" "%BLD%\appex_5e_vmcs_alloc.obj" "%BLD%\appex_5e2_vmcs_alloc.obj" "%BLD%\appex_bootfast_guest_contract.obj" "%BLD%\appex_bootfast_3b2_vmcs_plan.obj" "%BLD%\appex_bootfast_3b2_runtime.obj" "%BLD%\appex_bootfast_3b2_vmentry_diag.obj" "%BLD%\appex_bootfast_3b2_identity_paging.obj" "%BLD%\appex_bootfast_3b2_vmcs_audit.obj" "%BLD%\appex_bootfast_3c_minimal_vmcs.obj" "%BLD%\appex_bootfast_3c_runtime_preflight.obj" "%BLD%\appex_build_identity.obj" "%BLD%\appex_54_vmx_entry_stub.obj" "%BLD%\vmx_helpers.obj" "%BLD%\vmx_asm.obj" /LIBPATH:"%WLIB%" ntoskrnl.lib hal.lib wmilib.lib
if errorlevel 1 pause && exit /b %errorlevel%

echo [4/4] Copying output...
copy /Y "%BLD%\appexhyper.sys" build\
if exist "%BLD%\appexhyper.pdb" copy /Y "%BLD%\appexhyper.pdb" build\
if exist "%BLD%\appexhyper.map" copy /Y "%BLD%\appexhyper.map" build\

REM Generate build_info.txt with metadata
set GIT_HASH=unknown
for /f "tokens=*" %%a in ('git -C "%~dp0" rev-parse HEAD 2^>nul') do set GIT_HASH=%%a
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexhyper.sys" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set SYS_HASH=%%a
set SYS_HASH=!SYS_HASH: =!
set PDB_HASH=unknown
if exist "%BLD%\appexhyper.pdb" for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexhyper.pdb" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set PDB_HASH=%%a
set PDB_HASH=!PDB_HASH: =!
echo Build timestamp: %DATE% %TIME%>"build\build_info.txt"
echo Git commit: !GIT_HASH!>>"build\build_info.txt"
echo appexhyper.sys SHA256: !SYS_HASH!>>"build\build_info.txt"
echo appexhyper.pdb SHA256: !PDB_HASH!>>"build\build_info.txt"
echo Compiler: MSVC %VSCMD_VER%>>"build\build_info.txt"
for /f "tokens=*" %%a in ('for /f "tokens=*" %%b in (''%BLD%\appexhyper.sys'') do echo %%b 2^>nul') do echo Size: %%~za>>"build\build_info.txt"
if exist "%BLD%\appexhyper.pdb" for /f "tokens=*" %%a in ('for /f "tokens=*" %%b in (''%BLD%\appexhyper.pdb'') do echo %%b 2^>nul') do echo PDB Size: %%~za>>"build\build_info.txt"
if exist build\appexhyper.sys (
    echo Output: build\appexhyper.sys
    dir build\appexhyper.sys
) else (
    echo ERROR: .sys not found.
    pause
    exit /b 1
)

echo.
echo Build complete!
echo Offline build artifacts preserved under driver\appexhyper\build only.
endlocal
pause
