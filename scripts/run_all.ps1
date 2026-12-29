# Repeats the whole experiment: inputs, build, runs, checks, benchmark.
$ErrorActionPreference = 'Stop'
foreach ($step in 'generate_inputs', 'build', 'run_examples', 'check_results', 'benchmark') {
    Write-Host "`n=== $step ==="
    $global:LASTEXITCODE = 0
    $clock = [Diagnostics.Stopwatch]::StartNew()
    & (Join-Path $PSScriptRoot "$step.ps1")
    if ($LASTEXITCODE -ne 0) { throw "$step failed." }
    Write-Host ("({0:F1} s)" -f $clock.Elapsed.TotalSeconds)
}
