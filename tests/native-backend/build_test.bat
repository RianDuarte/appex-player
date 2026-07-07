@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "%~dp0"
cl /EHsc /Fe:test_54_frankenport4_scaffold_audit_ioctl.exe test_54_frankenport4_scaffold_audit_ioctl.cpp
