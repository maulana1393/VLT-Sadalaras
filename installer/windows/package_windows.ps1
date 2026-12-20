$ErrorActionPreference = "Stop"

$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$artefacts = Join-Path $root "build\VLTSadalaras_artefacts\Release"
$stage = Join-Path $root "build\win_portable_stage\VLT Sadalaras"
$dist = Join-Path $root "dist"
$zipPath = Join-Path $dist "VLT-Sadalaras-Windows-Portable.zip"

if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force -Path $stage | Out-Null
New-Item -ItemType Directory -Force -Path $dist | Out-Null

Copy-Item (Join-Path $artefacts "Standalone\VLT Sadalaras.exe") $stage
Copy-Item -Recurse (Join-Path $artefacts "VST3\VLT Sadalaras.vst3") $stage
Copy-Item -Recurse (Join-Path $root "Samples") $stage
Copy-Item -Recurse (Join-Path $root "Assets") $stage
Copy-Item -Recurse (Join-Path $root "Presets") $stage
if (Test-Path (Join-Path $root "Sessions")) {
    Copy-Item -Recurse (Join-Path $root "Sessions") $stage
}
Copy-Item (Join-Path $root "README.md") $stage
if (Test-Path (Join-Path $root "PANDUAN.md")) {
    Copy-Item (Join-Path $root "PANDUAN.md") $stage
}
Copy-Item (Join-Path $root "docs\FORMAT-VLTALAT-v2.md") $stage
Copy-Item (Join-Path $PSScriptRoot "Install_VST3.bat") $stage

if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
Compress-Archive -Path $stage -DestinationPath $zipPath -CompressionLevel Optimal

$hash = (Get-FileHash -Path $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
Set-Content -Path "$zipPath.sha256" -Value "$hash  $(Split-Path $zipPath -Leaf)" -Encoding ascii

Write-Output "Created Windows portable package: $zipPath"
Write-Output "Created checksum: $zipPath.sha256"
