# Makes the Windows release files from a finished build:
#   release\ksnip-<version>-portable.zip   (unzip anywhere and run, nothing is installed)
#   release\ksnip-<version>-setup.exe      (installer, only when Inno Setup 6 is installed)
# Usage:  powershell -ExecutionPolicy Bypass -File scripts\windows\package.ps1 -Version 1.11.0-modern16
# Set $env:QT_DIR if Qt is not in C:\Qt\5.15.2\msvc2019_64
param([Parameter(Mandatory = $true)][string]$Version)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$qt = if ($env:QT_DIR) { $env:QT_DIR } else { 'C:\Qt\5.15.2\msvc2019_64' }
$release = Join-Path $root 'release'
$app = Join-Path $release "ksnip-$Version"
if (Test-Path $app) { Remove-Item $app -Recurse -Force }
New-Item -ItemType Directory -Force $app | Out-Null

Copy-Item "$root\build\src\ksnip.exe" $app
& "$qt\bin\windeployqt.exe" --release --no-opengl-sw --no-system-d3d-compiler --no-compiler-runtime "$app\ksnip.exe" | Out-Null

# Visual C++ runtime next to the program, so a clean Windows needs nothing else installed
$vc = Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1
if ($vc) { Copy-Item "$($vc.FullName)\*.dll" $app }

$ort = "$root\third_party\ort_pkg\runtimes\win-x64\native"
if (Test-Path "$ort\onnxruntime.dll") {
    Copy-Item "$ort\onnxruntime.dll", "$ort\onnxruntime_providers_shared.dll" $app
    New-Item -ItemType Directory -Force "$app\models" | Out-Null
    Copy-Item "$root\third_party\models\*" "$app\models"
}
Copy-Item "$root\LICENSE.txt" $app
Copy-Item "$root\WINDOWS.md" $app -ErrorAction SilentlyContinue

# Portable zip: a portable.txt file makes ksnip keep its settings in the "data" folder next to it
$portable = Join-Path $release "ksnip-$Version-portable"
if (Test-Path $portable) { Remove-Item $portable -Recurse -Force }
Copy-Item $app $portable -Recurse
Set-Content "$portable\portable.txt" 'Delete this file to store settings in Windows instead of the data folder.'
$zip = Join-Path $release "ksnip-$Version-portable.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$portable\*" -DestinationPath $zip
Remove-Item $portable -Recurse -Force
Write-Host "Portable zip: $zip"

$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe", "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if ($iscc) {
    & $iscc "/DAppVersion=$Version" "/DSourceDir=$app" "/DOutputDir=$release" "$PSScriptRoot\installer.iss" | Out-Null
    Write-Host "Installer: $release\ksnip-$Version-setup.exe"
} else {
    Write-Host 'Inno Setup 6 not found, installer skipped.'
}
