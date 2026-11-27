param([ValidateSet('Debug','Release')][string]$Configuration='Debug')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
& (Join-Path $root 'build.ps1') -Configuration $Configuration
$exe = Join-Path $root "x64/$Configuration/simulator.exe"
# 다른 작업 디렉터리에서 시작해도 실행 파일 옆 shaders 폴더를 찾아야 한다.
$process = Start-Process -FilePath $exe -ArgumentList '--smoke-test' -WorkingDirectory $env:TEMP -WindowStyle Hidden -PassThru
if (-not $process.WaitForExit(60000)) {
    Stop-Process -Id $process.Id
    throw 'Renderer smoke test exceeded 60 seconds.'
}
if ($process.ExitCode -ne 0) { throw "Renderer smoke test failed. Read x64/$Configuration/ocean-smoke.log" }
Get-Content (Join-Path $root "x64/$Configuration/ocean-smoke.log")
$captures=Join-Path $root "x64/$Configuration/captures"
$start=(Get-FileHash (Join-Path $captures '13-scroll-start.png')).Hash
$after=(Get-FileHash (Join-Path $captures '14-scroll-after.png')).Hash
$paused=(Get-FileHash (Join-Path $captures '15-scroll-paused.png')).Hash
if ($start -eq $after) { throw 'Scrolling must change the captured image.' }
if ($after -ne $paused) { throw 'Paused scrolling must preserve the captured image.' }
Write-Output 'PASS scrolling image changes with time and stays identical when paused'
$bumpLighting = (Get-FileHash (Join-Path $captures '17-bump-lighting.png')).Hash
$bumpHeight = (Get-FileHash (Join-Path $captures '18-bump-height.png')).Hash
$bumpNormal = (Get-FileHash (Join-Path $captures '19-bump-normal.png')).Hash
$bumpStatic = (Get-FileHash (Join-Path $captures '20-bump-static.png')).Hash
if ($bumpLighting -eq $bumpHeight -or $bumpLighting -eq $bumpNormal -or $bumpHeight -eq $bumpNormal) {
    throw 'Bump lighting, height and normal must produce different images.'
}
if ($bumpLighting -ne $bumpStatic) { throw 'Bump lesson must stay static as time passes.' }
Write-Output 'PASS distinct bump lighting/height/normal and static time behavior'
