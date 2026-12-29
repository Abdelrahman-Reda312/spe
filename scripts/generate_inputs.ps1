# Writes the input files. The same seed always gives the same files.
param([int]$Seed = 2027, [int]$Numbers = 40, [int]$SortSize = 12, [int]$Searches = 5)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$dir = Join-Path $root 'inputs'
New-Item -ItemType Directory -Force $dir | Out-Null

# Small linear congruential generator, so results do not depend on the
# PowerShell version.
$script:state = [int64]$Seed
function Get-Next([int]$Max) {
    $script:state = ($script:state * 1103515245 + 12345) % 2147483648
    return [int]([math]::Floor($script:state / 65536) % $Max) + 1
}
function Save-Text([string]$Name, [string[]]$Lines) {
    Set-Content -Path (Join-Path $dir $Name) -Value $Lines -Encoding ascii
    Write-Host "wrote inputs/$Name"
}

# Loop limits of the course example.
Save-Text 'instructor_example.txt' @('99 49 49 6')

$values = 1..$Numbers | ForEach-Object { Get-Next 100 }
Save-Text 'statistics.txt' @("$Numbers", ($values -join ' '))

$list = 1..$SortSize | ForEach-Object { Get-Next 100 }
# Alternate between values that are in the list and random ones.
$queries = 1..$Searches | ForEach-Object {
    if ($_ % 2) { $list[(Get-Next $SortSize) - 1] } else { Get-Next 100 }
}
Save-Text 'sort_search.txt' @("$SortSize", ($list -join ' '), "$Searches", ($queries -join ' '))

# Benchmark inputs: number of calls, work per call.
foreach ($work in 0, 100, 1000, 10000) {
    $calls = if ($work -ge 10000) { 2000 } else { 20000 }
    Save-Text "bench_work_$work.txt" @("$calls $work")
}
