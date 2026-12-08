@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall-WiggleFX.ps1"
if errorlevel 1 echo Uninstallation failed. See the message above.
pause
