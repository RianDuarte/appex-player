@echo off
setlocal enabledelayedexpansion

echo ========================================
echo APPEXCoreProbe - Build appexcoreprobe.sys
echo BOOTFAST-CORE-MICRODRIVER-PROBE1
echo ========================================
echo.

cd /d "%~dp0"

REM Clean stale artifacts
echo [0/5] Cleaning stale objects...
if exist "build\*.obj" del /Q "build\*.obj" 2>nul
if exist "build\appexcoreprobe.sys" del /Q "build\appexcoreprobe.sys" 2>nul
if exist "build\appexcoreprobe.pdb" del /Q "build\appexcoreprobe.pdb" 2>nul
if exist "build\appexcoreprobe.map" del /Q "build\appexcoreprobe.map" 2>nul
if exist "build\build_info.txt" del /Q "build\build_info.txt" 2>nul
if exist "x64\Release\*.obj" del /Q "x64\Release\*.obj" 2>nul
if exist "x64\Release\appexcoreprobe.sys" del /Q "x64\Release\appexcoreprobe.sys" 2>nul
if exist "x64\Release\appexcoreprobe.pdb" del /Q "x64\Release\appexcoreprobe.pdb" 2>nul
if exist "x64\Release\appexcoreprobe.map" del /Q "x64\Release\appexcoreprobe.map" 2>nul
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

REM Compile only appexcoreprobe.c (no other files)
echo [1/5] Compiling appexcoreprobe.c...
cl.exe /c /nologo /W4 /O2 /GS- /D_AMD64_ /DAMD64 /D_WIN64 /DWIN64 /D_KERNEL_MODE /I. /I"%INCKM%" /I"%INCSH%" /I"%INCUM%" appexcoreprobe.c
if errorlevel 1 pause && exit /b %errorlevel%

move /Y appexcoreprobe.obj "%BLD%\" >nul 2>&1
echo [1/5] Compilation OK.
echo.

REM Link
echo [2/5] Linking appexcoreprobe.sys...
link.exe /OUT:"%BLD%\appexcoreprobe.sys" /NOLOGO /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry /MACHINE:AMD64 /DEBUG /PDB:"%BLD%\appexcoreprobe.pdb" /MAP:"%BLD%\appexcoreprobe.map" "%BLD%\appexcoreprobe.obj" /LIBPATH:"%WLIB%" ntoskrnl.lib hal.lib wmilib.lib
if errorlevel 1 pause && exit /b %errorlevel%
echo [2/5] Link OK.
echo.

REM Verify PDB exists
echo [3/5] Verifying artifacts...
if not exist "%BLD%\appexcoreprobe.pdb" echo ERROR: PDB not generated! && pause && exit /b 1
if not exist "%BLD%\appexcoreprobe.map" echo ERROR: MAP not generated! && pause && exit /b 1
echo [3/5] PDB and MAP present.
echo.

REM Copy to build directory
echo [4/5] Copying to build\...
copy /Y "%BLD%\appexcoreprobe.sys" build\ >nul
copy /Y "%BLD%\appexcoreprobe.pdb" build\ >nul
copy /Y "%BLD%\appexcoreprobe.map" build\ >nul
if not exist build\appexcoreprobe.sys echo ERROR: sys not in build\ && pause && exit /b 1
echo [4/5] Copy OK.
echo.

REM Generate build_info.txt with metadata
echo [5/5] Generating build_info.txt...

set GIT_HASH=unknown
for /f "tokens=*" %%a in ('git -C "%~dp0..\.." rev-parse HEAD 2^>nul') do set GIT_HASH=%%a

set SYS_HASH=unknown
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexcoreprobe.sys" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set SYS_HASH=%%a
set SYS_HASH=!SYS_HASH: =!

set PDB_HASH=unknown
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexcoreprobe.pdb" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set PDB_HASH=%%a
set PDB_HASH=!PDB_HASH: =!

set MAP_HASH=unknown
for /f "tokens=*" %%a in ('certutil -hashfile "%BLD%\appexcoreprobe.map" SHA256 ^| find /v "hash" ^| find /v "SHA256"') do set MAP_HASH=%%a
set MAP_HASH=!MAP_HASH: =!

echo Build timestamp: %DATE% %TIME%>"build\build_info.txt"
echo Git commit: !GIT_HASH!>>"build\build_info.txt"
echo appexcoreprobe.sys SHA256: !SYS_HASH!>>"build\build_info.txt"
echo appexcoreprobe.pdb SHA256: !PDB_HASH!>>"build\build_info.txt"
echo appexcoreprobe.map SHA256: !MAP_HASH!>>"build\build_info.txt"

for %%f in ("%BLD%\appexcoreprobe.sys") do set SYS_SIZE=%%~zf
echo appexcoreprobe.sys size: !SYS_SIZE! bytes>>"build\build_info.txt"
for %%f in ("%BLD%\appexcoreprobe.pdb") do set PDB_SIZE=%%~zf
echo appexcoreprobe.pdb size: !PDB_SIZE! bytes>>"build\build_info.txt"
for %%f in ("%BLD%\appexcoreprobe.map") do set MAP_SIZE=%%~zf
echo appexcoreprobe.map size: !MAP_SIZE! bytes>>"build\build_info.txt"

echo.
echo ========================================
echo Build complete!
echo   %BLD%\appexcoreprobe.sys
echo   %BLD%\appexcoreprobe.pdb
echo   %BLD%\appexcoreprobe.map
echo.
echo   sys size: !SYS_SIZE! bytes
echo   sys SHA256: !SYS_HASH!
echo ========================================

REM Final validation
if not exist build\appexcoreprobe.sys echo ERROR: sys not found && pause && exit /b 1
if not exist build\appexcoreprobe.pdb echo ERROR: pdb not found && pause && exit /b 1
if not exist build\appexcoreprobe.map echo ERROR: map not found && pause && exit /b 1

echo All artifacts verified.
endlocal
pause
