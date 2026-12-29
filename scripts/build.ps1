# Builds everything into build/ with the Visual Studio C++ compiler.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'build'
New-Item -ItemType Directory -Force $build | Out-Null

if (-not (Get-Command cl -ErrorAction SilentlyContinue)) {
    # Load the compiler's environment, as the "Developer PowerShell" does.
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { throw 'Visual Studio with the C++ tools was not found.' }
    $env:PATH += ";$(Split-Path $vswhere)"   # vcvars64.bat calls vswhere too
    $vs = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw 'Visual Studio is installed, but not its C++ tools.' }
    cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object {
        if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($Matches[1])" -Value $Matches[2] }
    }
}

# Each program is compiled by its own cl process, all at the same time.
function Start-Build([string]$Name, [string]$Source, [string]$Options = '') {
    $obj = Join-Path $build "obj_$Name"
    New-Item -ItemType Directory -Force $obj | Out-Null
    $arguments = "/nologo /W4 /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS $Options " +
        "`"$root\$Source`" `"$root\src\profiler.c`" `"/Fo$obj\\`" `"/Fe$build\$Name.exe`""
    $p = Start-Process cl -ArgumentList $arguments -NoNewWindow -PassThru -RedirectStandardOutput "$obj\compiler.txt"
    $null = $p.Handle      # needed for ExitCode to be available later
    return [pscustomobject]@{ Name = $Name; Process = $p; Log = "$obj\compiler.txt" }
}

$jobs = @(
    Start-Build 'instructor_example' 'examples\instructor_example.cpp'
    Start-Build 'statistics'         'examples\statistics.c'
    Start-Build 'sort_search'        'examples\sort_search.c'
    Start-Build 'overhead_none'      'bench\overhead.c' '/DPROF_DISABLE'
    Start-Build 'overhead_paths'     'bench\overhead.c' '/DPROF_NO_EVENTS'
    Start-Build 'overhead_full'      'bench\overhead.c'
)
$bad = @()
foreach ($job in $jobs) {
    $job.Process.WaitForExit()
    Get-Content $job.Log | Where-Object { $_ -match 'warning|error' } | Write-Host
    if ($job.Process.ExitCode -ne 0) { $bad += $job.Name } else { Write-Host "built $($job.Name)" }
}
if ($bad) { throw "Building failed: $($bad -join ', ')" }
