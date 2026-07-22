@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "C:\Users\Rian\Desktop\appex player\tests\native-backend"
cl /nologo /EHsc /Fe:test_vmlaunch_hlt_runtime.exe test_vmlaunch_hlt_runtime.cpp 2>&1
if errorlevel 1 exit /b 1

