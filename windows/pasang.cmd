@echo off
setlocal
set "AKAR=%~dp0.."
set "SUMBER=%AKAR%\keluaran"
set "TUJUAN=%LOCALAPPDATA%\SnapDesk"
set "MENU=%APPDATA%\Microsoft\Windows\Start Menu\Programs"

if not exist "%SUMBER%\snapdesk.exe" (
  echo Bangun atau ekstrak paket dulu.
  exit /b 1
)

if not exist "%TUJUAN%" mkdir "%TUJUAN%"
copy /Y "%SUMBER%\snapdesk.exe" "%TUJUAN%\snapdesk.exe" >nul
if exist "%SUMBER%\snapdesk.ico" copy /Y "%SUMBER%\snapdesk.ico" "%TUJUAN%\snapdesk.ico" >nul
xcopy /E /I /Y "%SUMBER%\web" "%TUJUAN%\web" >nul

powershell -NoProfile -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut('%MENU%\SnapDesk.lnk'); $s.TargetPath='%TUJUAN%\snapdesk.exe'; $s.WorkingDirectory='%TUJUAN%'; $s.IconLocation='%TUJUAN%\snapdesk.exe,0'; $s.Save()"
echo Terpasang di %TUJUAN%
echo Pintasan ada di menu Mulai.
echo Autostart tetap mati sampai Anda nyalakan dari panel atau: snapdesk autostart nyala
exit /b 0
