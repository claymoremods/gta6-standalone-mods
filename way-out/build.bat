@echo off
rem Builds WayOut.asi (and the offline bench, with "test").
setlocal
cd /d "%~dp0"
set "MENU=..\..\gravity-gun\menu\upstream\menu-src"
where cl >nul 2>&1 && goto have_cl
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
call "%VCVARS%" >nul
:have_cl
if not exist build mkdir build
set "OUT=out"
if not exist out mkdir out
if "%1"=="test" set "DEF=/DBENCH"
if "%1"=="test" set "OUT=build"
lib /nologo /machine:x64 /def:"%MENU%\sdk\vicehook\ViceHook.def" /out:build\ViceHook.lib >nul || goto fail
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" /I"%MENU%\sdk\vicehook\inc" %DEF% way_out.cpp /Fo:%OUT%\ /Fe:%OUT%\WayOut.asi /link /NOLOGO /LIBPATH:build ViceHook.lib user32.lib ole32.lib || goto fail
if "%1"=="test" (
  cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS test\fake_vicehook.cpp /Fo:build\ /Fe:build\ViceHook.dll /link /NOLOGO /IMPLIB:build\fake.lib || goto fail
  cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"%MENU%\include" /I"%MENU%\sdk\vicehook\inc" test\host.cpp /Fo:build\ /Fe:build\host.exe /link /NOLOGO || goto fail
)
echo Built.
exit /b 0
:fail
echo Build stopped.
exit /b 1
