# Checks the saved outputs against counts worked out independently of the profiler.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$script:failed = 0
$script:lines = @()

function Write-Line([string]$Text) { $script:lines += $Text; Write-Host $Text }
function Assert-Equal([string]$What, $Actual, $Expected) {
    $ok = "$Actual" -eq "$Expected"
    if (-not $ok) { $script:failed++ }
    Write-Line ('{0}  {1}: got {2}, expected {3}' -f $(if ($ok) { 'PASS' } else { 'FAIL' }), $What, $Actual, $Expected)
}
function Read-Paths([string]$Name) {
    $paths = @{}
    foreach ($line in Get-Content (Join-Path $root "outputs\$Name\path_profile.txt")) {
        if ($line -match '^CALLER') { break }
        if ($line -match '^\s*\d+\s+(\d+)\s+[\d.]+\s+-?[\d.]+\s+(\S.*)$') { $paths[$Matches[2]] = [int]$Matches[1] }
    }
    return $paths
}
function Read-Numbers([string]$Name) {
    return @((Get-Content -Raw (Join-Path $root "inputs\$Name.txt")).Trim() -split '\s+' | ForEach-Object { [int]$_ })
}
function Test-Paths([string]$Name, $Expected) {
    Write-Line "`n[$Name]"
    $paths = Read-Paths $Name
    foreach ($p in $Expected.Keys) { Assert-Equal $p $paths[$p] $Expected[$p] }
    Assert-Equal 'number of different paths' $paths.Count $Expected.Count

    # Replay the log with a stack: every end must close the latest start.
    $stack = New-Object System.Collections.Stack
    $starts = 0; $errors = 0; $last = -1.0
    foreach ($line in Get-Content (Join-Path $root "outputs\$Name\event_log.txt")) {
        if ($line -notmatch '^\s*\d+\s+([\d.]+)\s+(start|end)\s+(\S+)\s+(\S+)$') { continue }
        $time = [double]::Parse($Matches[1], [Globalization.CultureInfo]::InvariantCulture)
        if ($time -lt $last) { $errors++ }
        $last = $time
        if ($Matches[2] -eq 'start') {
            $caller = if ($stack.Count) { $stack.Peek() } else { '(system)' }
            if ($caller -ne $Matches[4]) { $errors++ }
            $stack.Push($Matches[3]); $starts++
        } elseif (-not $stack.Count -or $stack.Pop() -ne $Matches[3]) { $errors++ }
    }
    Assert-Equal 'event log: ordering, nesting and caller errors' ($errors + $stack.Count) 0
    Assert-Equal 'event log: starts equal the sum of path counts' $starts ($paths.Values | Measure-Object -Sum).Sum
}

# Counts printed in the course sheet; f1 and f2 follow from the loop limits.
Test-Paths 'instructor_example' ([ordered]@{
    'main' = 1
    'main calls square' = 148
    'main calls cube' = 99
    'main calls f1' = 49
    'main calls f1 calls square' = 245
    'main calls f1 calls cube' = 245
    'main calls f2' = 43
    'main calls f2 calls square' = 215
    'main calls f2 calls cube' = 430
})

$n = (Read-Numbers 'statistics')[0]
Test-Paths 'statistics' ([ordered]@{
    'main' = 1
    'main calls read_numbers' = 1
    'main calls mean' = 1
    'main calls mean calls sum' = 1
    'main calls std_dev' = 1
    'main calls std_dev calls variance' = 1
    'main calls std_dev calls variance calls mean' = 1
    'main calls std_dev calls variance calls mean calls sum' = 1
    'main calls std_dev calls variance calls square' = $n
})

# Bubble sort swaps once per out-of-order pair; binary search is replayed here.
$all = Read-Numbers 'sort_search'
$n = $all[0]; $list = $all[1..$n]; $queries = $all[($n + 2)..($all.Count - 1)]
$swaps = 0
for ($i = 0; $i -lt $n; $i++) { for ($j = $i + 1; $j -lt $n; $j++) { if ($list[$i] -gt $list[$j]) { $swaps++ } } }
$sorted = @($list | Sort-Object); $compares = 0
foreach ($q in $queries) {
    $low = 0; $high = $n - 1
    while ($low -le $high) {
        $mid = [math]::Floor(($low + $high) / 2); $compares++
        if ($sorted[$mid] -eq $q) { break } elseif ($q -lt $sorted[$mid]) { $high = $mid - 1 } else { $low = $mid + 1 }
    }
}
Test-Paths 'sort_search' ([ordered]@{
    'main' = 1
    'main calls read_list' = 2
    'main calls bubble_sort' = 1
    'main calls bubble_sort calls swap_items' = $swaps
    'main calls binary_search' = $queries.Count
    'main calls binary_search calls compare' = $compares
})

Write-Line "`n$(if ($failed) { "$failed check(s) FAILED" } else { 'All checks passed.' })"
Set-Content -Path (Join-Path $root 'outputs\check_results.txt') -Value $lines -Encoding ascii
if ($failed) { exit 1 }
