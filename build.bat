@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
if not exist bin\loader mkdir bin\loader
rc /nologo /fo build\sound.res sound.rc || exit /b 1
ml64 /nologo /c /Fobuild\pose.obj pose.asm || exit /b 1
cl /nologo /std:c++20 /utf-8 /O2 /MT /W4 /EHa /DUNICODE /Ishared /Fobuild\ /LD main.cpp shared\layout_table.cpp build\pose.obj build\sound.res /link /IMPLIB:build\air-time.lib /OUT:bin\loader\air-time.dll user32.lib kernel32.lib || exit /b 1
copy /y mod.json bin\loader\mod.json >nul
