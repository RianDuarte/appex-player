@echo off
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
msbuild appexhyper.vcxproj /p:"VCTargetsPath=C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Microsoft\VC\v180" /p:Configuration=Release /p:Platform=x64 /t:Build
pause
