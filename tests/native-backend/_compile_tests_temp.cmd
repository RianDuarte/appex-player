call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "C:\Users\Rian\Desktop\appex player\tests\native-backend"
cl /EHsc /Fe:test_appex_core_dispatch_split_offline.exe test_appex_core_dispatch_split_offline.cpp 2>&1
if errorlevel 1 exit /b 1
cl /EHsc /Fe:test_appex_ioctl_inventory_offline.exe test_appex_ioctl_inventory_offline.cpp 2>&1
if errorlevel 1 exit /b 1
