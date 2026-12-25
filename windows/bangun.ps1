param(
    [switch]$Jalankan
)

$ErrorActionPreference = "Stop"
$akar = Split-Path -Parent $PSScriptRoot
$keluar = Join-Path $akar "keluaran"
New-Item -ItemType Directory -Force -Path $keluar | Out-Null

$vcvars = "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vcvars)) {
    throw "Visual Studio 2022 Community tidak ditemukan."
}

$sumberC = @(
    "src\inti\util.c",
    "src\jaringan\sandi.c",
    "src\jaringan\jsonmini.c",
    "src\jaringan\qr.c",
    "pihak_ketiga\qrcodegen\qrcodegen.c",
    "src\platform\windows\tangkap_win.c",
    "src\platform\windows\tangkap_dxgi_win.c",
    "src\platform\windows\audio_win.c"
) | ForEach-Object { Join-Path $akar $_ }

$sumberCpp = @(
    "src\platform\windows\masukan_win.cpp",
    "src\platform\windows\papan_win.cpp",
    "src\platform\windows\berkas_win.cpp",
    "src\platform\windows\wol_win.cpp",
    "src\platform\windows\h264_win.cpp",
    "src\jaringan\webrtc_win.cpp",
    "src\platform\windows\host_win.cpp",
    "src\platform\windows\peladen_win.cpp",
    "src\platform\windows\panel_win.cpp",
    "src\platform\windows\utama_win.cpp"
) | ForEach-Object { Join-Path $akar $_ }

$exe = Join-Path $keluar "snapdesk.exe"
$res = Join-Path $keluar "snapdesk.res"
$rc = Join-Path $akar "src\platform\windows\snapdesk.rc"
$perintahRc = "`"$vcvars`" && rc /nologo /fo `"$res`" /I`"$akar\src\platform\windows`" `"$rc`""
cmd /c $perintahRc
if ($LASTEXITCODE -ne 0) { throw "Kompilasi ikon gagal." }

$perintah = "`"$vcvars`" && cl /nologo /utf-8 /W3 /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS /I`"$akar\src`" /I`"$akar\pihak_ketiga\qrcodegen`" /Fe:`"$exe`" $($sumberC -join ' ') $($sumberCpp -join ' ') `"$res`" /link /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup user32.lib gdi32.lib ws2_32.lib ole32.lib windowscodecs.lib bcrypt.lib shell32.lib iphlpapi.lib oleaut32.lib uuid.lib winmm.lib d3d11.lib dxgi.lib mfplat.lib mf.lib mfuuid.lib wmcodecdspuuid.lib strmiids.lib advapi32.lib secur32.lib crypt32.lib"
cmd /c $perintah
if ($LASTEXITCODE -ne 0) { throw "Kompilasi gagal." }

Copy-Item -Recurse -Force (Join-Path $akar "web") (Join-Path $keluar "web")
Copy-Item -Force (Join-Path $akar "docs\aset\snapdesk.ico") (Join-Path $keluar "snapdesk.ico")
Write-Host "Selesai: $exe"

if ($Jalankan) {
    Start-Process $exe
}
