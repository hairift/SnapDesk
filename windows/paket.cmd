@echo off
setlocal
set "AKAR=%~dp0.."
set "KELUAR=%AKAR%\keluaran"
set "PAKET=%KELUAR%\SnapDesk-windows-x64"
set "ZIP=%KELUAR%\SnapDesk-windows-x64.zip"

if not exist "%KELUAR%\snapdesk.exe" (
  echo Bangun dulu dengan windows\bangun.cmd
  exit /b 1
)

if exist "%PAKET%" rmdir /S /Q "%PAKET%"
mkdir "%PAKET%"
copy /Y "%KELUAR%\snapdesk.exe" "%PAKET%\snapdesk.exe" >nul
if exist "%KELUAR%\snapdesk.ico" copy /Y "%KELUAR%\snapdesk.ico" "%PAKET%\snapdesk.ico" >nul
if exist "%PAKET%\web" rmdir /S /Q "%PAKET%\web"
xcopy /E /I /Y "%AKAR%\web" "%PAKET%\web" >nul
copy /Y "%AKAR%\THIRD_PARTY_LICENSES.md" "%PAKET%\" >nul
copy /Y "%AKAR%\pihak_ketiga\qrcodegen\qrcodegen.h" "%PAKET%\qrcodegen-LICENSE.txt" >nul
copy /Y "%AKAR%\LICENSE" "%PAKET%\LICENSE" >nul
copy /Y "%~dp0MULAI.txt" "%PAKET%\MULAI.txt" >nul

if exist "%ZIP%" del /F /Q "%ZIP%"
powershell -NoProfile -Command "Compress-Archive -Path '%PAKET%\*' -DestinationPath '%ZIP%' -Force"
if errorlevel 1 exit /b 1

echo SHA256 portable:
certutil -hashfile "%ZIP%" SHA256
for /f "skip=1 tokens=1" %%H in ('certutil -hashfile "%ZIP%" SHA256') do (
  echo %%H  SnapDesk-windows-x64.zip> "%ZIP%.sha256"
  goto :hash_selesai
)
:hash_selesai
echo %ZIP%
exit /b 0
