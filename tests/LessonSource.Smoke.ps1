param([ValidateSet('Debug','Release')][string]$Configuration='Debug')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
& (Join-Path $root 'build.ps1') -Configuration $Configuration
$output=Join-Path $root "x64/$Configuration"
$copy=Join-Path $output 'shaders/PlaneLesson.hlsl'
$saved=[IO.File]::ReadAllBytes($copy)
$process=$null
try {
    # 원본은 건드리지 않는다. 복사본이 잘못되어도 학습 모드는 원본으로 실행되어야 한다.
    [IO.File]::WriteAllText($copy,'#error Copied lesson shader must not be used in development mode')
    $process=Start-Process -FilePath (Join-Path $output 'simulator.exe') -ArgumentList '--smoke-test' -WorkingDirectory $env:TEMP -WindowStyle Hidden -PassThru
    if (-not $process.WaitForExit(30000)) { throw 'Source shader smoke timed out.' }
    Get-Content (Join-Path $output 'ocean-smoke.log')
    if ($process.ExitCode -ne 0) { throw 'Lesson still depends on the copied shader, or renderer smoke failed.' }
    Write-Output 'PASS lesson startup and F5 use source shader even when output copy is invalid'
} finally {
    if ($process -and -not $process.HasExited) { Stop-Process -Id $process.Id }
    [IO.File]::WriteAllBytes($copy,$saved)
}
