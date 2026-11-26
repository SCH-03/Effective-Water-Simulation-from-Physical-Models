param([string]$Configuration = 'Debug')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $root "x64/$Configuration/simulator.exe"
$stdout = Join-Path $root "x64/$Configuration/buoyancy.stdout.log"
$stderr = Join-Path $root "x64/$Configuration/buoyancy.stderr.log"
$process = Start-Process -FilePath $exe -ArgumentList '--buoyancy-test' -WindowStyle Hidden -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
if (-not $process.WaitForExit(5000)) {
    Stop-Process -Id $process.Id
    throw 'Buoyancy test must terminate and report equilibrium, gravity, and righting results.'
}
$output = Get-Content $stdout -Raw
Get-Content $stderr
if ($process.ExitCode -ne 0) { throw "Buoyancy test exited with $($process.ExitCode): $output" }
foreach ($case in @('equilibrium', 'gravity', 'righting', 'submerged', 'cpu-only')) {
    if ($output -notmatch "PASS buoyancy $case") { throw "Missing successful physical check: $case" }
}
$output
