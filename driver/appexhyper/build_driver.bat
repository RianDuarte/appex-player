@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
echo ========================================
echo APPEXPlayer - Build appexhyper.sys
echo ========================================
echo.

if not defined WDK_ROOT set WDK_ROOT=C:\Program Files (x86)\Windows Kits\10
echo WDK: %WDK_ROOT%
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
set "INCKM=%WDK_ROOT%\Include\10.0.28000.0\km"
set "INCSH=%WDK_ROOT%\Include\10.0.28000.0\shared"
set "INCUM=%WDK_ROOT%\Include\10.0.28000.0\um"
set "WLIB=%WDK_ROOT%\Lib\10.0.28000.0\km\x64"

if not exist build mkdir build
if not exist "%BLD%" mkdir "%BLD%"

echo [1/4] Assembling vmx_helpers.asm...
ml64.exe /Fo"%BLD%\vmx_helpers.obj" /c vmx_helpers.asm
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

echo [3/4] Linking appexhyper.sys...
link.exe /OUT:"%BLD%\appexhyper.sys" /NOLOGO /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry /MACHINE:AMD64 /DEBUG /PDB:"%BLD%\appexhyper.pdb" /MAP:"%BLD%\appexhyper.map" "%BLD%\driver.obj" "%BLD%\cpuid.obj" "%BLD%\appex_vcpu.obj" "%BLD%\appex_vmcs.obj" "%BLD%\appex_vmexit.obj" "%BLD%\appex_stage0.obj" "%BLD%\appex_aehd_adapter.obj" "%BLD%\appex_cpuid.obj" "%BLD%\appex_msr.obj" "%BLD%\appex_guest_memory.obj" "%BLD%\appex_ept.obj" "%BLD%\appex_vmxon.obj" "%BLD%\appex_vmcs_smoke.obj" "%BLD%\appex_full_vmcs_smoke.obj" "%BLD%\appex_eptp_invept_smoke.obj" "%BLD%\appex_final_prelaunch_vmcs_ept.obj" "%BLD%\appex_first_vmlaunch_cpuid_exit.obj" "%BLD%\appex_48c_open_source_guided.obj" "%BLD%\vmx_helpers.obj" /LIBPATH:"%WLIB%" ntoskrnl.lib hal.lib
if errorlevel 1 pause && exit /b %errorlevel%

echo [4/4] Copying output...
copy /Y "%BLD%\appexhyper.sys" build\
if exist "%BLD%\appexhyper.pdb" copy /Y "%BLD%\appexhyper.pdb" build\
if exist "%BLD%\appexhyper.map" copy /Y "%BLD%\appexhyper.map" build\
if not exist "C:\APPEXTest\symbols" mkdir "C:\APPEXTest\symbols"
if exist "%BLD%\appexhyper.pdb" copy /Y "%BLD%\appexhyper.pdb" "C:\APPEXTest\symbols\"
if exist "%BLD%\appexhyper.map" copy /Y "%BLD%\appexhyper.map" "C:\APPEXTest\symbols\"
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
endlocal
pause
