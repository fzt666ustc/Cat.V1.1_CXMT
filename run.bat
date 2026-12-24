@echo off
setlocal DisableDelayedExpansion
set "ERRORLEVEL="
set "cat_exe=%~dp0cat-v1-cxmt\assets\Cat.exe"
if defined CAT_START_TRACE echo [2] Checking Cat.exe
if not exist "%cat_exe%" (
    echo Cat.exe is missing or inaccessible. Check the extracted folder.
    pause
    exit /b 1
)
if defined CAT_START_TRACE echo [3] Starting Cat.exe
start "" "%cat_exe%" --preview
set "cat_result=%errorlevel%"
if defined CAT_START_TRACE (
    echo [4] START returned %cat_result%. This does not confirm Cat is ready.
    echo After 15 seconds, look for the log in Windows TEMP.
    pause
)
exit /b %cat_result%
