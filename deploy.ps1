<#
.SYNOPSIS
    1-Click Build, Package, Git Commit, and Optional Release Deploy for VLT Sadalaras.
.EXAMPLE
    .\deploy.ps1
    (Builds Windows Release, updates "For Windows\" and ZIP, commits changes locally)
.EXAMPLE
    .\deploy.ps1 -Version v1.0.0 -Push
    (Commits, tags v1.0.0, pushes to GitHub so GitHub Actions publishes Windows .exe/.zip + macOS .dmg Release)
#>
param(
    [string]$Message = "chore: build and package VLT Sadalaras release",
    [string]$Version = "",
    [switch]$Push
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$cmake = "C:\Program Files\CMake\bin\cmake.exe"

Write-Host "=== [1/4] Stopping running app & Building Windows Release ===" -ForegroundColor Cyan
Stop-Process -Name "VLT Sadalaras" -Force -ErrorAction SilentlyContinue

if (-not (Test-Path (Join-Path $root "build\CMakeCache.txt"))) {
    & $cmake -S $root -B (Join-Path $root "build") -G "Visual Studio 17 2022" -A x64
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

& $cmake --build (Join-Path $root "build") --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "=== [2/4] Packaging Windows Portable ZIP & Updating 'For Windows' ===" -ForegroundColor Cyan
& (Join-Path $root "installer\windows\package_windows.ps1")

$winDir = Join-Path $root "For Windows"
New-Item -ItemType Directory -Force -Path $winDir | Out-Null
Copy-Item -Force (Join-Path $root "build\VLTSadalaras_artefacts\Release\Standalone\VLT Sadalaras.exe") $winDir
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue (Join-Path $winDir "VLT Sadalaras.vst3")
Copy-Item -Recurse -Force (Join-Path $root "build\VLTSadalaras_artefacts\Release\VST3\VLT Sadalaras.vst3") $winDir
Copy-Item -Force (Join-Path $root "installer\windows\Install_VST3.bat") $winDir
Copy-Item -Force (Join-Path $root "dist\VLT-Sadalaras-Windows-Portable.zip") $winDir
foreach ($sub in @("Samples","Assets","Presets","Sessions")) {
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue (Join-Path $winDir $sub)
    if (Test-Path (Join-Path $root $sub)) {
        Copy-Item -Recurse -Force (Join-Path $root $sub) $winDir
    }
}

Write-Host "=== [3/4] Git Commit ===" -ForegroundColor Cyan
git -C $root add -A
$pending = git -C $root status --porcelain
if ($pending) {
    git -C $root commit -m $Message
} else {
    Write-Host "Working tree already clean; nothing new to commit."
}

if ($Version -ne "") {
    Write-Host "Creating Git tag $Version..." -ForegroundColor Yellow
    git -C $root tag -f $Version
}

if ($Push) {
    Write-Host "=== [4/4] Pushing to GitHub (triggers Windows + macOS DMG Release build) ===" -ForegroundColor Green
    git -C $root push origin main
    if ($Version -ne "") {
        git -C $root push origin $Version --force
    }
} else {
    Write-Host "=== [4/4] Local Deploy Complete (not pushed to GitHub) ===" -ForegroundColor Green
    Write-Host "Tip: Run '.\deploy.ps1 -Version v1.0.0 -Push' when ready to publish Windows .exe + macOS .dmg on GitHub Releases."
}
