@echo off
setlocal EnableExtensions

echo ========================================
echo APPEXPlayer - Compile appexhyper.sys
echo ========================================
echo.

if "%VisualStudioVersion%"=="" (
    echo [FAIL] Not running in Visual Studio Developer Prompt.
    pause
    exit /b 1
)

echo [OK] Visual Studio %VisualStudioVersion% detected
echo.

set "WDK_VERSION=10.0.28000.0"
set "WDK_DIR="

if exist "C:\Program Files (x86)\Windows Kits\10\build\%WDK_VERSION%\WindowsDriver.Common.props" set "WDK_DIR=C:\Program Files (x86)\Windows Kits\10"
if exist "C:\Program Files\Windows Kits\10\build\%WDK_VERSION%\WindowsDriver.Common.props" set "WDK_DIR=C:\Program Files\Windows Kits\10"

if "%WDK_DIR%"=="" (
    echo [FAIL] WDK not found.
    pause
    exit /b 2
)

echo [OK] WDK found: "%WDK_DIR%"
echo.

set "BUILD_DIR=build"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

set "BUILD_LOG=%BUILD_DIR%\msbuild_output.txt"

echo [BUILD] Starting MSBuild...
echo.

msbuild appexhyper.vcxproj /p:Configuration=Release /p:Platform=x64 /p:OutDir="%CD%\%BUILD_DIR%\\" > "%BUILD_LOG%" 2>&1

set "MSBUILD_EXIT=%errorlevel%"

if "%MSBUILD_EXIT%"=="0" (
    echo [OK] Build succeeded!
) else (
    echo [FAIL] Build failed. errorlevel=%MSBUILD_EXIT%
    echo Check log: "%BUILD_LOG%"
)

echo.
echo ========================================
echo BUILD RESULTS
echo ========================================
echo.

if exist "%BUILD_DIR%\appexhyper.sys" (
    for %%F in ("%BUILD_DIR%\appexhyper.sys") do echo [OK] appexhyper.sys: %%~zF bytes
) else (
    echo [--] appexhyper.sys: NOT FOUND
)

if exist "%BUILD_DIR%\appexhyper.pdb" (
    for %%F in ("%BUILD_DIR%\appexhyper.pdb") do echo [OK] appexhyper.pdb: %%~zF bytes
) else (
    echo [--] appexhyper.pdb: NOT FOUND
)

echo.
echo Build log: "%BUILD_LOG%"
echo.

pause
exit /b %MSBUILD_EXIT%
