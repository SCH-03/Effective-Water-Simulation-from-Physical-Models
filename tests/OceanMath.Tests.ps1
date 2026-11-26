param([ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug')
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$installation = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
if (-not $installation) { throw 'Visual Studio C++ build tools were not found.' }
$msbuild = Join-Path $installation 'MSBuild/Current/Bin/MSBuild.exe'
& $msbuild (Join-Path $PSScriptRoot 'OceanMath.Tests.vcxproj') /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw 'Ocean test build failed.' }
$root = Split-Path $PSScriptRoot -Parent
& (Join-Path $root "x64/$Configuration/tests/OceanMath.Tests.exe") (Join-Path $root 'simulator/shaders')
if ($LASTEXITCODE -ne 0) { throw 'Ocean tests failed.' }
