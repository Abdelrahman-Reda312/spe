# Compares the cost of a call without the profiler, with the path profile only,
# and with the path profile + event log. Reports the median of several runs.
param([int]$Runs = 11)
$ErrorActionPreference = 'Stop'
$inv = [Globalization.CultureInfo]::InvariantCulture
$root = Split-Path $PSScriptRoot -Parent
$temp = Join-Path $root 'build\bench_output'   # large logs, deleted at the end
New-Item -ItemType Directory -Force $temp | Out-Null
$modes = 'none', 'paths', 'full'
$rows = @()
$env:PROF_OUT_DIR = $temp
try {
    foreach ($work in 0, 100, 1000, 10000) {
        $times = @{ none = @(); paths = @(); full = @() }
        for ($r = 0; $r -lt $Runs; $r++) {
            foreach ($mode in $modes) {       # interleaved, so drift affects all
                $t = & (Join-Path $root "build\overhead_$mode.exe") (Join-Path $root "inputs\bench_work_$work.txt")
                if ($LASTEXITCODE -ne 0) { throw "overhead_$mode failed." }
                $times[$mode] += [double]::Parse($t, $inv)
            }
        }
        $median = @{}
        foreach ($mode in $modes) { $median[$mode] = @($times[$mode] | Sort-Object)[[math]::Floor($Runs / 2)] }
        $rows += [pscustomobject]@{
            work_per_call = $work
            none_ns       = $median.none.ToString('F1', $inv)
            paths_ns      = $median.paths.ToString('F1', $inv)
            full_ns       = $median.full.ToString('F1', $inv)
            added_paths_ns = ($median.paths - $median.none).ToString('F1', $inv)
            added_full_ns  = ($median.full - $median.none).ToString('F1', $inv)
            slowdown_full  = ($median.full / $median.none).ToString('F2', $inv)
        }
    }
} finally {
    Remove-Item env:PROF_OUT_DIR
    Remove-Item -Recurse -Force $temp
}
$rows | Export-Csv -NoTypeInformation -Encoding ascii (Join-Path $root 'outputs\benchmark.csv')
$rows | Format-Table -AutoSize
