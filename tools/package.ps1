# Builds a Release exe and gathers it with the Qt runtime into dist/AMQClient (double-click amqclient.exe).
# QtRoot holds the Qt version folder and Tools/ (MinGW, CMake), as installed by the Qt installer or aqtinstall.
param(
  [string]$QtRoot = $(if ($env:QT_ROOT) { $env:QT_ROOT } else { "C:/Qt" }),
  [string]$QtVersion = "6.10.3"
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$qt = "$QtRoot/$QtVersion/mingw_64"
$env:PATH = "$QtRoot/Tools/mingw1310_64/bin;$QtRoot/Tools/CMake_64/bin;$qt/bin;$env:PATH"

cmake -S $root -B "$root/build-release" -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=$qt -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
cmake --build "$root/build-release" -j8 --target amqclient
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

$dist = "$root/dist/AMQClient"
Remove-Item $dist -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item "$root/build-release/amqclient.exe" $dist
& "$qt/bin/windeployqt.exe" --qmldir "$root/qml" --no-translations --no-system-d3d-compiler --no-opengl-sw $dist/amqclient.exe
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }
Write-Host "Ready: $dist/amqclient.exe"
