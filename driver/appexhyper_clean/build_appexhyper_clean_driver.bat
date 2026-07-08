@echo off
setlocal enabledelayedexpansion

echo ========================================
echo APPEXHyperClean - Build appexhyper_clean.sys
echo BOOTFAST-CORE-CLEAN-SCAFFOLD1
echo ========================================
echo.

cd /d "%~dp0"

REM Clean stale artifacts
echo [0/5] Cleaning stale objects...
if exist "build\*.obj" del /Q "build\*.obj" 2>nul
if exist "build\appexhyper_clean.sys" del /Q "build\appexhyper_clean.sys" 2>nul
if exist "build\appexhyper_clean.pdb" del /Q "build\appexhyper_clean.pdb" 2>nul
if exist "build\appexhyper_clean.map" del /Q "build\appexhyper_clean.map" 2>nul
if exist "build\build_info.txt" del /Q "build\build_info.txt" 2>nul
if exist "x64\Release\*.obj" del /Q "x64\Release\*.obj" 2>nul
if exist "x64\Release\appexhyper_clean.sys" del /Q "x64\Release\appexhyper_clean.sys" 2>nul
if exist "x64\Release\appexhyper_clean.pdb" del /Q "x64\Release\appexhyper_clean.pdb" 2>nul
if exist "x64\Release\appexhyper_clean.map" del /Q "x64\Release\appexhyper_clean.map" 2>nul
echo [0/5] Clean complete.
echo.

REM Find WDK
if not defined WDK_ROOT set WDK_ROOT=C:\Program Files (x86)\Windows Kits\10
if not defined WDK_VER set WDK_VER=10.0.28000.0
echo WDK: !WDK_ROOT! (version !WDK_VER!)
echo.

REM Find Visual Studio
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

REM Compile only appexhyper_clean.c (no other files)
echo [1/5] Compiling appexhyper_clean.c...
cl.exe /c /nologo /W4 /O2 /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /I. /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appexhyper_clean.c
if errorlevel 1 pause && exit /b %errorlevel%

move /Y appexhyper_clean.obj "%BLD%\" >nul 2>&1
echo [1/5] Compilation OK.
echo.

REM Link
echo [2/5] Linking appexhyper_clean.sys...
link.exe /OUT:"%BLD%\appexhyper_clean.sys" /NOLOGO /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry /MACHINE:AMD64 /DEBUG /PDB:"%BLD%\appexhyper_clean.pdb" /MAP:"%BLD%\appexhyper_clean.map" "%BLD%\appexhyper_clean.obj" /LIBPATH:"%WLIB%" ntoskrnl.lib hal.lib wmilib.lib
if errorlevel 1 pause && exit /b %errorlevel%
echo [2/5] Link OK.
echo.

REM Verify PDB exists
echo [3/5] Verifying artifacts...
if not exist "%BLD%\appexhyper_clean.pdb" echo ERROR: PDB not generated! && pause && exit /b 1
if not exist "%BLD%\appexhyper_clean.map" echo ERROR: MAP not generated! && pause && exit /b 1
echo [3/5] PDB and MAP present.
echo.

REM Copy to build directory
echo [4/5] Copying to build\...
copy /Y "%BLD%\appexhyper_clean.sys" build\ >nul
copy /Y "%BLD%\appexhyper_clean.pdb" build\ >nul
copy /Y "%BLD%\appexhyper_clean.map" build\ >nul
if not exist build\appexhyper_clean.sys echo ERROR: sys not in build\ && pause && exit /b 1
echo [4/5] Copy OK.
echo.

REM Generate build_info.txt with metadata
echo [5/5] Generating build_info.txt...

set GIT_HASH=unknown
for /f "tokens=*" %%a in ('git -C "%~dp0..\.." rev-parse HEAD 2^>nul') do set GIT_HASH=%%a

set SYS_HASH=unknown
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexhyper_clean.sys" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set SYS_HASH=%%a
set SYS_HASH=!SYS_HASH: =!

set PDB_HASH=unknown
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexhyper_clean.pdb" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set PDB_HASH=%%a
set PDB_HASH=!PDB_HASH: =!

set MAP_HASH=unknown
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexhyper_clean.map" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set MAP_HASH=%%a
set MAP_HASH=!MAP_HASH: =!

echo Build timestamp: %DATE% %TIME%>"build\build_info.txt"
echo Git commit: !GIT_HASH!>>"build\build_info.txt"
echo appexhyper_clean.sys SHA256: !SYS_HASH!>>"build\build_info.txt"
echo appexhyper_clean.pdb SHA256: !PDB_HASH!>>"build\build_info.txt"
echo appexhyper_clean.map SHA256: !MAP_HASH!>>"build\build_info.txt"

for %%f in ("%BLD%\appexhyper_clean.sys") do set SYS_SIZE=%%~zf
echo appexhyper_clean.sys size: !SYS_SIZE! bytes>>"build\build_info.txt"
for %%f in ("%BLD%\appexhyper_clean.pdb") do set PDB_SIZE=%%~zf
echo appexhyper_clean.pdb size: !PDB_SIZE! bytes>>"build\build_info.txt"
for %%f in ("%BLD%\appexhyper_clean.map") do set MAP_SIZE=%%~zf
echo appexhyper_clean.map size: !MAP_SIZE! bytes>>"build\build_info.txt"

echo.
echo ========================================
echo Build complete!
echo   %BLD%\appexhyper_clean.sys
echo   %BLD%\appexhyper_clean.pdb
echo   %BLD%\appexhyper_clean.map
echo.
echo   sys size: !SYS_SIZE! bytes
echo   sys SHA256: !SYS_HASH!
echo ========================================

REM Final validation
if not exist build\appexhyper_clean.sys echo ERROR: sys not found && pause && exit /b 1
if not exist build\appexhyper_clean.pdb echo ERROR: pdb not found && pause && exit /b 1
if not exist build\appexhyper_clean.map echo ERROR: map not found && pause && exit /b 1

REM Size check
if !SYS_SIZE! GTR 150000 (
    echo BLOCKED-SIZE: sys size !SYS_SIZE! exceeds 150 KB threshold.
    pause
    exit /b 1
)
if !SYS_SIZE! GTR 80000 (
    echo RISK-SIZE: sys size !SYS_SIZE! exceeds 80 KB. Investigate growth.
)

echo All artifacts verified.
endlocal
pause
