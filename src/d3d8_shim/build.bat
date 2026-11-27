@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat" || exit /b 1
cd /d "%~dp0"
cl /nologo /O2 /MT /EHsc /W3 /LD d3d8_shim.cpp /Fe:d3d8.dll /link /DEF:d3d8.def user32.lib advapi32.lib || exit /b 1
if not exist "..\..\runtime" mkdir "..\..\runtime"
copy /y d3d8.dll "..\..\runtime\d3d8.dll" || exit /b 1
echo Built and deployed 32-bit runtime\d3d8.dll successfully!
