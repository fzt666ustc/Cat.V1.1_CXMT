@echo off
setlocal
cd /d "%~dp0"

where cl >nul 2>nul
if errorlevel 1 (
    echo Open an x64 Native Tools Command Prompt for Visual Studio and run this file again.
    exit /b 1
)

rc /nologo /fo resource.res resource.rc
if errorlevel 1 exit /b 1

cl /nologo /std:c11 /O1 /MT /c ..\shared\photo-head.c
if errorlevel 1 exit /b 1

cl /nologo /std:c++17 /O1 /Gw /Gy /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 ^
   /W3 src\main.cpp photo-head.obj resource.res /Fe:Cat.exe ^
   /link /SUBSYSTEM:WINDOWS /MANIFEST:NO /OPT:REF /OPT:ICF ^
   user32.lib gdi32.lib gdiplus.lib shell32.lib advapi32.lib wtsapi32.lib ole32.lib oleaut32.lib comctl32.lib uuid.lib dwmapi.lib imm32.lib
if errorlevel 1 exit /b 1

copy /y "..\cat-v1-cxmt\assets\Interaction.tsv" "Interaction.tsv" >nul
if errorlevel 1 exit /b 1

xcopy "..\cat-v1-cxmt\assets\SkinWorkshop" "SkinWorkshop\" /E /I /Y /Q >nul
if errorlevel 1 exit /b 1

xcopy "..\cat-v1-cxmt\assets\DogArt" "DogArt\" /E /I /Y /Q >nul
if errorlevel 1 exit /b 1

xcopy "..\cat-v1-cxmt\assets\DogFetch" "DogFetch\" /E /I /Y /Q >nul
if errorlevel 1 exit /b 1

del /q main.obj photo-head.obj resource.res 2>nul
echo Built Cat-CXMT V1.17.1 [11705] at %~dp0Cat.exe
