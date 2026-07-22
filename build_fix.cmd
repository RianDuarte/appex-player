@echo off
setlocal enabledelayedexpansion
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "C:\Users\Rian\Desktop\appex player\driver\appexhyper" || exit /b 1

set WDK_ROOT=C:\Program Files (x86)\Windows Kits\10
set WDK_VER=10.0.28000.0
set WLIB=%WDK_ROOT%\Lib\%WDK_VER%\km\x64
set BLD=x64\Release

echo === STEP 1: ASM ===
ml64.exe /Fo"%BLD%\vmx_helpers.obj" /c vmx_helpers.asm >nul 2>&1
if errorlevel 1 exit /b 1
ml64.exe /Fo"%BLD%\vmx_asm.obj" /c vmx_asm.asm >nul 2>&1
if errorlevel 1 exit /b 1
ml64.exe /Fo"%BLD%\appex_54_vmx_entry_stub.obj" /c appex_54_vmx_entry_stub.asm >nul 2>&1
if errorlevel 1 exit /b 1

echo === STEP 2: C ===
cl.exe /c /nologo /W4 /Od /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /Iinc /I"%WDK_ROOT%\Include\%WDK_VER%\km" /I"%WDK_ROOT%\Include\%WDK_VER%\shared" /I"%WDK_ROOT%\Include\%WDK_VER%\um" driver.c
if errorlevel 1 exit /b 1
move /Y driver.obj "%BLD%\" >nul
cl.exe /c /nologo /W4 /Od /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /Iinc /I"%WDK_ROOT%\Include\%WDK_VER%\km" /I"%WDK_ROOT%\Include\%WDK_VER%\shared" /I"%WDK_ROOT%\Include\%WDK_VER%\um" appex_51v_entry0.c
if errorlevel 1 exit /b 1
move /Y appex_51v_entry0.obj "%BLD%\" >nul
cl.exe /c /nologo /W4 /Od /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /Iinc /I"%WDK_ROOT%\Include\%WDK_VER%\km" /I"%WDK_ROOT%\Include\%WDK_VER%\shared" /I"%WDK_ROOT%\Include\%WDK_VER%\um" appex_bootfast_3b2_runtime.c
if errorlevel 1 exit /b 1
move /Y appex_bootfast_3b2_runtime.obj "%BLD%\" >nul
cl.exe /c /nologo /W4 /Od /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /Iinc /I"%WDK_ROOT%\Include\%WDK_VER%\km" /I"%WDK_ROOT%\Include\%WDK_VER%\shared" /I"%WDK_ROOT%\Include\%WDK_VER%\um" appex_vmcs_validator.c
if errorlevel 1 exit /b 1
move /Y appex_vmcs_validator.obj "%BLD%\" >nul
cl.exe /c /nologo /W4 /Od /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /Iinc /I"%WDK_ROOT%\Include\%WDK_VER%\km" /I"%WDK_ROOT%\Include\%WDK_VER%\shared" /I"%WDK_ROOT%\Include\%WDK_VER%\um" appex_vmx_consistency.c
if errorlevel 1 exit /b 1
move /Y appex_vmx_consistency.obj "%BLD%\" >nul
cl.exe /c /nologo /W4 /Od /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /Iinc /I"%WDK_ROOT%\Include\%WDK_VER%\km" /I"%WDK_ROOT%\Include\%WDK_VER%\shared" /I"%WDK_ROOT%\Include\%WDK_VER%\um" appex_vmcs_dump.c
if errorlevel 1 exit /b 1
move /Y appex_vmcs_dump.obj "%BLD%\" >nul

echo === STEP 3: LINK ===
set OBJFILES=
for %%f in (%BLD%\*.obj) do set OBJFILES=!OBJFILES! "%%f"
link.exe /OUT:"%BLD%\appexhyper.sys" /NOLOGO /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry /MACHINE:AMD64 /DEBUG /PDB:"%BLD%\appexhyper.pdb" /MAP:"%BLD%\appexhyper.map" /LIBPATH:"%WLIB%" %OBJFILES% ntoskrnl.lib hal.lib
if errorlevel 1 exit /b 1

echo === STEP 4: COPY ===
copy /Y "%BLD%\appexhyper.sys" build\ >nul
if exist "%BLD%\appexhyper.map" copy /Y "%BLD%\appexhyper.map" build\ >nul
echo BUILD_OK
endlocal
