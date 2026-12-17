@echo off
setlocal
cd /d "%~dp0"
adb.exe shell -T sh -s -- remove <device.sh
if errorlevel 1 echo Removal failed. Check ADB and the launcher.
pause
