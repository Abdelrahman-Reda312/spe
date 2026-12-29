# Runs each example and saves its results in outputs/<example>/.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
foreach ($name in 'instructor_example', 'statistics', 'sort_search') {
    $out = Join-Path $root "outputs\$name"
    New-Item -ItemType Directory -Force $out | Out-Null
    $env:PROF_OUT_DIR = $out
    try {
        $text = & (Join-Path $root "build\$name.exe") (Join-Path $root "inputs\$name.txt")
        if ($LASTEXITCODE -ne 0) { throw "$name failed." }
    } finally { Remove-Item env:PROF_OUT_DIR }
    Set-Content -Path (Join-Path $out 'program_output.txt') -Value $text -Encoding ascii
    Write-Host "ran $name -> outputs/$name"
}
