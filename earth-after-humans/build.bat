@echo off
rem Builds EarthAfterHumans.asi; with "test" also the pretend game (Occupied's own, invasions) and the bench, and runs it.
setlocal
cd /d "%~dp0"
set "MENU=%~dp0..\clothes\saltwind\menu\upstream\menu-src"
if not defined WORLD set "WORLD=F:\dev\soldier-scratch\wm30\test"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
lib /nologo /machine:x64 /def:"%MENU%\sdk\vicehook\ViceHook.def" /out:build\ViceHook.lib >nul || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /Brepro /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" /I"%MENU%\sdk\vicehook\inc" earth.cpp /Fo:build\ /Fe:build\EarthAfterHumans.asi /link /NOLOGO /Brepro /LIBPATH:build ViceHook.lib user32.lib || exit /b 1
if not "%1"=="test" exit /b 0
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS "%WORLD%\fake_vicehook.cpp" /Fo:build\ /Fe:build\ViceHook.dll /link /NOLOGO /IMPLIB:build\fake.lib || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" /I"%WORLD%" test\host.cpp /Fo:build\ /Fe:build\earthtest.exe /link /NOLOGO || exit /b 1
cd build && .\earthtest.exe EarthAfterHumans.asi
