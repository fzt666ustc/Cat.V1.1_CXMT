@echo off
setlocal DisableDelayedExpansion
set "CAT_START_TRACE=%RANDOM%%RANDOM%"
echo [1] Diagnostic script started. Keep this window open.
echo Log name in Windows TEMP is CatBoot-11605-%CAT_START_TRACE%.log
"%~dp0run.bat"
