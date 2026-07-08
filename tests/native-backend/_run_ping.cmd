call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "C:\Users\Rian\Desktop\appex player\tests\native-backend"
cl /EHsc /Fe:test_appex_core_ping_offline.exe test_appex_core_ping_offline.cpp >nul 2>&1
.\test_appex_core_ping_offline.exe
