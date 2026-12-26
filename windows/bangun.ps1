param([switch]$Jalankan)
$ErrorActionPreference = "Stop"
& "$PSScriptRoot\bangun.cmd"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
if ($Jalankan) { Start-Process -FilePath "$PSScriptRoot\..\keluaran\snapdesk.exe" }
