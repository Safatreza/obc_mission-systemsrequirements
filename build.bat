@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64
if errorlevel 1 goto fail

mkdir "D:\OBC-SAD\build" 2>nul

cl.exe /std:c++17 /W4 /WX /EHsc ^
    /Fo"D:\OBC-SAD\build\\" ^
    /Fe"D:\OBC-SAD\build\test_fsm.exe" ^
    "D:\OBC-SAD\fsm\fsm.cpp" ^
    "D:\OBC-SAD\tests\test_fsm.cpp" ^
    /I"D:\OBC-SAD"

if errorlevel 1 goto fail
echo BUILD OK
exit /b 0
:fail
echo BUILD FAILED
exit /b 1
