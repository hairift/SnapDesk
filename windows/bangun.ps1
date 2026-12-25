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

$sumber = @(
    "src\inti\util.c",
    "src\jaringan\sandi.c",
    "src\jaringan\jsonmini.c",
    "src\jaringan\qr.c",
    "pihak_ketiga\qrcodegen\qrcodegen.c",
    "src\platform\windows\tangkap_win.c",
    "src\platform\windows\masukan_win.c",
    "src\platform\windows\papan_win.c",
    "src\platform\windows\berkas_win.c",
    "src\platform\windows\audio_win.c",
    "src\platform\windows\wol_win.c",
    "src\platform\windows\peladen_win.c",
    "src\platform\windows\panel_win.c",
    "src\platform\windows\utama_win.c"
) | ForEach-Object { Join-Path $akar $_ }

$exe = Join-Path $keluar "snapdesk.exe"
$perintah = "`"$vcvars`" && cl /nologo /utf-8 /W3 /O2 /D_CRT_SECURE_NO_WARNINGS /I`"$akar\src`" /I`"$akar\pihak_ketiga\qrcodegen`" /Fe:`"$exe`" $($sumber -join ' ') /link user32.lib gdi32.lib ws2_32.lib ole32.lib windowscodecs.lib bcrypt.lib shell32.lib iphlpapi.lib oleaut32.lib uuid.lib winmm.lib"
cmd /c $perintah
if ($LASTEXITCODE -ne 0) { throw "Kompilasi gagal." }

Copy-Item -Recurse -Force (Join-Path $akar "web") (Join-Path $keluar "web")
Copy-Item -Force (Join-Path $akar "docs\aset\snapdesk.ico") (Join-Path $keluar "snapdesk.ico")
Write-Host "Selesai: $exe"

if ($Jalankan) {
    Start-Process $exe
}
