@echo off
setlocal
set "AKAR=%~dp0.."
set "KELUAR=%AKAR%\keluaran"
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"

if not defined VCVARS (
  echo Pasang Visual Studio dengan Desktop development with C++.
  exit /b 1
)

if not exist "%KELUAR%" mkdir "%KELUAR%"

call "%VCVARS%"
if errorlevel 1 exit /b 1

cd /d "%AKAR%"
rc /nologo /fo "%KELUAR%\snapdesk.res" /I"%AKAR%\src\platform\windows" "%AKAR%\src\platform\windows\snapdesk.rc"
if errorlevel 1 exit /b 1

cl /nologo /utf-8 /W3 /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS /I"%AKAR%\src" /I"%AKAR%\pihak_ketiga\qrcodegen" /Fe:"%KELUAR%\snapdesk.exe" ^
  src\inti\util.c src\jaringan\sandi.c src\jaringan\jsonmini.c src\jaringan\qr.c ^
  pihak_ketiga\qrcodegen\qrcodegen.c src\platform\windows\tangkap_win.c src\platform\windows\tangkap_dxgi_win.c src\platform\windows\audio_win.c ^
  src\platform\windows\masukan_win.cpp src\platform\windows\papan_win.cpp src\platform\windows\berkas_win.cpp ^
  src\platform\windows\wol_win.cpp src\platform\windows\h264_win.cpp src\jaringan\webrtc_win.cpp src\platform\windows\host_win.cpp src\platform\windows\peladen_win.cpp src\platform\windows\panel_win.cpp ^
  src\platform\windows\utama_win.cpp "%KELUAR%\snapdesk.res" ^
  /link /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup user32.lib gdi32.lib ws2_32.lib ole32.lib windowscodecs.lib bcrypt.lib shell32.lib iphlpapi.lib oleaut32.lib uuid.lib winmm.lib d3d11.lib dxgi.lib mfplat.lib mf.lib mfuuid.lib wmcodecdspuuid.lib strmiids.lib advapi32.lib secur32.lib crypt32.lib
if errorlevel 1 exit /b 1

cl /nologo /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"%AKAR%\src" /Fe:"%KELUAR%\uji_jsonmini.exe" uji\uji_jsonmini.c src\jaringan\jsonmini.c
if errorlevel 1 exit /b 1

cl /nologo /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /I"%AKAR%\src" /Fe:"%KELUAR%\uji_inti.exe" uji\uji_inti.c src\inti\util.c src\jaringan\sandi.c src\jaringan\jsonmini.c /link bcrypt.lib shell32.lib
if errorlevel 1 exit /b 1

if exist "%KELUAR%\web" rmdir /S /Q "%KELUAR%\web"
xcopy /E /I /Y "%AKAR%\web" "%KELUAR%\web" >nul
if exist "%AKAR%\docs\aset\snapdesk.ico" copy /Y "%AKAR%\docs\aset\snapdesk.ico" "%KELUAR%\snapdesk.ico" >nul
echo Selesai: %KELUAR%\snapdesk.exe
exit /b 0
