$env:Path = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build;" + $env:Path
& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 2>$null
Set-Location "C:\Users\Rian\Desktop\appex player\driver\appexhyper"
msbuild appexhyper.vcxproj /p:Configuration=Release /p:Platform=x64 /t:Build 2>&1
