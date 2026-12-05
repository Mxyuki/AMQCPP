# Builds the Windows installer, release/AMQClient-<version>-windows-setup.exe, from a fresh dist/AMQClient.
# Needs the Qt Installer Framework under QtRoot/Tools/QtInstallerFramework.
param(
  [string]$QtRoot = $(if ($env:QT_ROOT) { $env:QT_ROOT } else { "C:/Qt" })
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

& "$PSScriptRoot/package.ps1" -QtRoot $QtRoot

$version = (Select-String -Path "$root/CMakeLists.txt" -Pattern 'project\(\w+ VERSION ([\d.]+)').Matches[0].Groups[1].Value
$date = Get-Date -Format "yyyy-MM-dd"
$stage = "$root/build-installer"
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
Copy-Item "$root/installer" $stage -Recurse
Copy-Item "$root/assets/app/icon.ico" "$stage/config/icon.ico"
Copy-Item "$root/assets/app/icon.png" "$stage/config/icon.png"
foreach ($file in "$stage/config/config.xml", "$stage/packages/app/meta/package.xml") {
  (Get-Content $file -Raw).Replace("@VERSION@", $version).Replace("@DATE@", $date) |
    Set-Content $file -Encoding utf8 -NoNewline
}
Copy-Item "$root/dist/AMQClient" "$stage/packages/app/data" -Recurse

$creator = Get-ChildItem "$QtRoot/Tools/QtInstallerFramework/*/bin/binarycreator.exe" | Select-Object -First 1
New-Item -ItemType Directory -Force "$root/release" | Out-Null
$setup = "$root/release/AMQClient-$version-windows-setup.exe"
& $creator.FullName --offline-only -c "$stage/config/config.xml" -p "$stage/packages" $setup
if ($LASTEXITCODE -ne 0) { throw "binarycreator failed" }
Write-Host "Ready: $setup"
