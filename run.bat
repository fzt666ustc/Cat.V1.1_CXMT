@echo off
setlocal DisableDelayedExpansion
set "cat_exe=%~dp0cat-v1-cxmt\assets\Cat.exe"
if not exist "%cat_exe%" (
    echo Cat.exe is missing. Extract the entire ZIP, then run this file again.
    pause
    exit /b 1
)
start "" "%cat_exe%" --preview
