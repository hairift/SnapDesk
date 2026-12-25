@echo off
setlocal
set "TUJUAN=%LOCALAPPDATA%\SnapDesk"
set "MENU=%APPDATA%\Microsoft\Windows\Start Menu\Programs\SnapDesk.lnk"

taskkill /IM snapdesk.exe /F >nul 2>nul
if exist "%MENU%" del /F /Q "%MENU%"
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v SnapDesk /f >nul 2>nul
if exist "%TUJUAN%" rmdir /S /Q "%TUJUAN%"
echo SnapDesk dicopot dari akun ini. Folder data di AppData\SnapDesk tidak dihapus.
exit /b 0
