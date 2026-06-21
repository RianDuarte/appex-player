@echo on 
@echo off
REM APPEXPlayer - Build Native Hypervisor Driver
REM
REM Prerequisites:
REM   1. Visual Studio 2022 + WDK (Windows Driver Kit)
REM   2. Enterprise WDK (build tools for drivers)
REM
REM WDK download: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
REM
REM This script uses the WDK's MSBuild environment.

echo ========================================
echo APPEXPlayer - Build appexhyper.sys
echo ========================================
echo.

REM Find WDK installation
if not defined WDK_ROOT (
    if exist "C:\Program Files (x86)\Windows Kits\10\Build\WindowsDriverKit.build.props" (
        set WDK_ROOT=C:\Program Files (x86)\Windows Kits\10
    ) else (
        if exist "C:\Program Files\Windows Kits\10\Build\WindowsDriverKit.build.props" (
            set WDK_ROOT=C:\Program Files\Windows Kits\10
        ) else (
            echo ERROR: WDK not found.
            echo Install WDK from: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
            pause
            exit /b 1
        )
    )
)

echo WDK: %WDK_ROOT%
echo.

REM Find Visual Studio
set VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist %VCVARS% (
    set VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
)
if not exist %VCVARS% (
    set VCVARS="C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
)
if not exist %VCVARS% (
    echo ERROR: Visual Studio 2022 not found.
    pause
    exit /b 1
)

echo Visual Studio: %VCVARS%
echo.

REM Set build environment
call %VCVARS%

REM Set WDK build environment
set BUILD_CONFIG=Release
set BUILD_PLATFORM=x64

REM Create build output directory
if not exist build mkdir build

REM Build using MSBuild with WDK targets
echo [1/3] Compiling driver...
msbuild appexhyper.vcxproj /p:Configuration=%BUILD_CONFIG% /p:Platform=%BUILD_PLATFORM% /t:Build
if %errorlevel% neq 0 (
    echo ERROR: Compilation failed.
    pause
    exit /b %errorlevel%
)

echo [2/3] Checking output...
if exist %BUILD_PLATFORM%\%BUILD_CONFIG%\appexhyper.sys (
    copy %BUILD_PLATFORM%\%BUILD_CONFIG%\appexhyper.sys build\
    echo Output: build\appexhyper.sys
    dir build\appexhyper.sys
) else (
    echo WARNING: Output not found at expected location.
    echo Searching for .sys file...
    dir /s *.sys
)

echo.
echo [3/3] Build complete!
echo.
echo To install driver:
echo   1. Enable test signing: bcdedit /set testsigning on
echo   2. Reboot
echo   3. sc create APPEXHyper type= kernel binPath= C:\full\path\to\build\appexhyper.sys
echo   4. sc start APPEXHyper
echo   5. Check with: appexhyper_test.exe
echo.
echo To uninstall:
echo   1. sc stop APPEXHyper
echo   2. sc delete APPEXHyper
echo   3. bcdedit /set testsigning off
echo   4. Reboot
echo.

pause
