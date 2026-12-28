@echo off
rem Builds NoHud.asi and the pretend menu, runs the test.
setlocal
cd /d "%~dp0"
set "MENU=..\my-mods\upstream\menu-src"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /Brepro /d1trimfile:"%~dp0." /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" no_hud.cpp /Fo:build\ /Fe:build\NoHud.asi /link /NOLOGO /Brepro user32.lib || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" test\host.cpp /Fo:build\ /Fe:build\hudtest.exe /link /NOLOGO || exit /b 1
build\hudtest.exe build\NoHud.asi
