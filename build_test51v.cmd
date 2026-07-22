@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /EHsc /Fe"C:\Users\Rian\Desktop\appex player\tests\native-backend\test_51v.exe" "C:\Users\Rian\Desktop\appex player\tests\native-backend\test_51v_entry0_vmlaunch_smoke.cpp"
