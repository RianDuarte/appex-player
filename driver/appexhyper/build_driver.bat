@echo off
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

set BUILD_CONFIG=Release
set BUILD_PLATFORM=x64
if not exist build mkdir build

echo [1/3] Compiling driver...
msbuild appexhyper.vcxproj /p:Configuration=%BUILD_CONFIG% /p:Platform=%BUILD_PLATFORM% /t:Build
if %errorlevel% neq 0 echo ERROR: Compilation failed. && pause && exit /b %errorlevel%

echo [2/3] Checking output...
if exist %BUILD_PLATFORM%\%BUILD_CONFIG%\appexhyper.sys copy %BUILD_PLATFORM%\%BUILD_CONFIG%\appexhyper.sys build\
echo Output: build\appexhyper.sys
dir build\appexhyper.sys

echo.
echo [3/3] Build complete!
echo.
pause
