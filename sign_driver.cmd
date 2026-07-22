@echo off
"C:\Program Files (x86)\Windows Kits\10\bin\10.0.22621.0\x64\signtool.exe" sign /v /fd SHA256 /a "C:\Users\Rian\Desktop\appex player\driver\appexhyper\build\appexhyper.sys"
if %errorlevel% neq 0 (
  echo SIGN FAILED
  exit /b 1
) else (
  echo SIGN OK
  exit /b 0
)
