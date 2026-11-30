@echo off
rem Test of the text input of the native client: the letters of the keyboard layout and the Ctrl shortcuts.
rem SDL is a script of events in the test, so it needs no window and no game file.
setlocal
set VSLANG=1033
where cl >nul 2>nul && goto have_cl
if not defined VCVARS set VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat
call "%VCVARS%" >nul 2>nul || (echo ERROR: vcvars32.bat not found & exit /b 1)
:have_cl
cd /d "%~dp0.."
if not exist build\text_input mkdir build\text_input
cl /nologo /std:c11 /W3 /arch:IA32 /utf-8 /DSR_CLIENT_NATIVE /D_CRT_SECURE_NO_WARNINGS /Isrc\include /Isrc\platform /Isrc\client /Isrc\client\native /Ithird_party\glee /Isrc\common /Isrc\net /Isrc\game ^
    /Fo:build\text_input\ /Fe:build\text_input\test_text_input.exe ^
    instrumentation\tests\test_text_input.c src\client\data\input.c src\client\data\menu.c src\client\data\editor.c > build\text_input\build.log 2>&1
if errorlevel 1 (
    findstr /c:"error" build\text_input\build.log
    echo BUILD FAILED, see build\text_input\build.log
    exit /b 1
)
build\text_input\test_text_input.exe
exit /b %errorlevel%
