@echo off
setlocal
cd /d "%~dp0"
where adb.exe >nul 2>&1 || goto noadb
set "folder="
for /f "delims=" %%A in ('adb.exe shell -T mktemp -d /tmp/cp0snow.XXXXXXXX') do set "folder=%%A"
if not defined folder goto fail
echo %folder%|findstr /r /x /c:"/tmp/cp0snow\.[a-zA-Z0-9]*" >nul || goto fail
adb.exe push snow.deb "%folder%/" || goto cleanfail
adb.exe shell -T sh -s -- install "%folder%" <device.sh || goto cleanfail
adb.exe shell -T rm -rf "%folder%"
pause
exit /b 0
:cleanfail
adb.exe shell -T rm -rf "%folder%"
:fail
echo Installation failed. Check the messages above.
pause
exit /b 1
:noadb
echo Please install Android SDK Platform-Tools or copy this folder's files next to adb.exe.
pause
exit /b 1
