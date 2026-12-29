# Path profiler for C/C++ programs

Instrumentation code that is added inside the functions of a C or C++ program.
When the program ends, it writes two text files:

- `path_profile.txt`: how often each call path ran (for example
  `main calls f1 calls square`), its inclusive and exclusive time, a
  caller/callee table, totals per function, and the calling context tree
- `event_log.txt`: every function start and end, with its time and its caller

## Replicating the results

You need Windows and Visual Studio with the "Desktop development with C++" tools.
From this folder, in PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\run_all.ps1
```

This runs the five steps below, in about 10 seconds. Each can also be run alone.

| Script | What it does |
|---|---|
| `scripts/generate_inputs.ps1` | Writes the files in `inputs/` (fixed seed; change it with `-Seed`) |
| `scripts/build.ps1` | Compiles everything into `build/` |
| `scripts/run_examples.ps1` | Runs the three examples and saves their results in `outputs/` |
| `scripts/check_results.ps1` | Compares the counts with independently computed ones |
| `scripts/benchmark.ps1` | Measures the profiler's overhead, saved in `outputs/benchmark.csv` |

The counts will be identical on every run. The times will differ a little.

`scripts/build_report.ps1` creates `report/report.pdf` (using Microsoft Edge) and
`submission.zip`:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build_report.ps1 -Authors "Name One, Name Two" -RepoUrl "https://github.com/USER/REPO"
```

## Using it in your own program

C++: one line at the start of each function.

```cpp
#include "profiler.h"

int square(int x)
{
    PROFILE_FUNCTION();
    return x * x;
}
```

C: one line at the start, and one before every `return`.

```c
int square(int x)
{
    PROF_ENTER();
    x = x * x;
    PROF_EXIT();
    return x;
}
```

Compile your program together with `src/profiler.c`. Options:

- `PROF_DISABLE` (compiler define): removes the instrumentation
- `PROF_NO_EVENTS` (compiler define): path profile only, no event log
- `PROF_OUT_DIR` (environment variable): folder for the two text files, which must exist

With gcc the equivalent build is below. The code has a Linux timer branch, but it
has only been tested on Windows with Visual Studio.

```sh
gcc -O2 -c src/profiler.c -o profiler.o
g++ -O2 examples/instructor_example.cpp profiler.o -o instructor_example
```

## Folders

| Folder | Contents |
|---|---|
| `src/` | The profiler |
| `examples/` | `instructor_example.cpp`, `statistics.c`, `sort_search.c` |
| `bench/` | The overhead benchmark |
| `scripts/` | Input generation, build, run, check, benchmark, report |
| `inputs/`, `outputs/` | Input files and saved results |
| `report/` | The report and its template |

## Limits

- Recursion and object-oriented code are out of scope and were not tested.
- Single-threaded programs only.
- The event log stores at most 5,000,000 events. The path profile has no such limit.
- Very short functions are measured less accurately, because the timer advances in
  steps of about 0.1 microseconds on Windows.
