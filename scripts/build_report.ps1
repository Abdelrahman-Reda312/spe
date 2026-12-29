# Fills the report template with the saved results, prints it to PDF with
# Microsoft Edge, and packs everything into submission.zip.
param([string]$Authors = '[ADD NAMES]', [string]$RepoUrl = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
function Protect-Html([string]$Text) { $Text.Replace('&', '&amp;').Replace('<', '&lt;').Replace('>', '&gt;') }

$example = Join-Path $root 'outputs\instructor_example'
$profileText = (Get-Content -Raw "$example\path_profile.txt") -replace "`r", ''
$paths = [regex]::Match($profileText, '(?s)  id .*?(?=\n\nCALLER)').Value
$edges = [regex]::Match($profileText, '(?s)caller  .*?(?=\n\nFUNCTION)').Value
$log = Get-Content "$example\event_log.txt"
$events = $log[2..18] -join "`n"
$eventCount = @($log | Where-Object { $_ -match '^\s*\d+\s' }).Count

$counts = @{}
foreach ($line in $paths -split "`n") {
    if ($line -match '^\s*\d+\s+(\d+)\s+\S+\s+\S+\s+(main.*)$') { $counts[$Matches[2]] = $Matches[1] }
}
$sheet = [ordered]@{
    'main calls square' = 148; 'main calls f1 calls square' = 245; 'main calls f2 calls square' = 215
    'main calls cube' = 99; 'main calls f1 calls cube' = 245; 'main calls f2 calls cube' = 430
}
$compare = '<table class="n"><tr><th>Path</th><th>Course sheet</th><th>Our profiler</th></tr>'
foreach ($p in $sheet.Keys) { $compare += "<tr><td>$p</td><td>$($sheet[$p])</td><td>$($counts[$p])</td></tr>" }
$compare += '</table>'

$bench = '<table class="n"><tr><th>Work</th><th>No profiler</th><th>Paths only</th><th>Paths + log</th><th>Added, paths only</th><th>Added, paths + log</th></tr>'
foreach ($r in Import-Csv (Join-Path $root 'outputs\benchmark.csv')) {
    $bench += "<tr><td>$($r.work_per_call)</td><td>$($r.none_ns)</td><td>$($r.paths_ns)</td><td>$($r.full_ns)</td><td>$($r.added_paths_ns)</td><td>$($r.added_full_ns)</td></tr>"
}
$bench += '</table>'

$check = Get-Content (Join-Path $root 'outputs\check_results.txt')
$passed = @($check | Where-Object { $_ -match '^PASS' }).Count
$total = @($check | Where-Object { $_ -match '^(PASS|FAIL)' }).Count
$machine = ((Get-CimInstance Win32_Processor | Select-Object -First 1).Name).Trim()
$repo = if ($RepoUrl) { $u = Protect-Html $RepoUrl; "<a href=`"$u`">$u</a>" } else { '[ADD GITHUB LINK]' }

$html = [IO.File]::ReadAllText((Join-Path $root 'report\template.html'))
$values = @{
    AUTHORS = Protect-Html $Authors; REPO = $repo; PATHS = Protect-Html $paths; EDGES = Protect-Html $edges
    EVENTS = Protect-Html $events; EVENT_COUNT = "$eventCount"; COMPARE = $compare; BENCH = $bench
    CHECKS = "$passed of $total checks passed"; MACHINE = Protect-Html $machine
}
foreach ($k in $values.Keys) { $html = $html.Replace("{{$k}}", $values[$k]) }
$htmlFile = Join-Path $root 'report\report.html'
$pdf = Join-Path $root 'report\report.pdf'
[IO.File]::WriteAllText($htmlFile, $html, (New-Object Text.UTF8Encoding $false))

$edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe" |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $edge) { throw "Microsoft Edge was not found. Open $htmlFile in a browser and print it to PDF." }
if (Test-Path $pdf) { Remove-Item $pdf }
$userData = Join-Path $root 'build\edge_profile'
$p = Start-Process $edge -PassThru -Wait -ArgumentList '--headless', '--disable-gpu', '--no-first-run', '--no-pdf-header-footer',
    "`"--user-data-dir=$userData`"", "`"--print-to-pdf=$pdf`"", "`"$(([Uri]$htmlFile).AbsoluteUri)`""
if (-not (Test-Path $pdf)) { throw 'Edge did not create the PDF.' }
Write-Host 'wrote report/report.pdf'

$zip = Join-Path $root 'submission.zip'
if (Test-Path $zip) { Remove-Item $zip }
& "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $root README.md src examples bench scripts inputs outputs report/template.html report/report.pdf
if ($LASTEXITCODE -ne 0) { throw 'Creating the zip failed.' }
Write-Host 'wrote submission.zip'
if (-not $RepoUrl -or $Authors -eq '[ADD NAMES]') { Write-Warning 'This is a draft: pass -Authors and -RepoUrl before you submit it.' }
