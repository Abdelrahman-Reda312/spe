/* Measures the cost of the instrumentation. The same loop is built three ways:
 * no profiler, path profile only, and path profile + event log.
 * Input file: number of calls, work per call (loop iterations).
 * Prints the average time of one call in nanoseconds. */
#include <stdio.h>
#include "../src/profiler.h"

#ifdef _WIN32
#include <windows.h>
#define NOINLINE __declspec(noinline)
static double now_ns(void)
{
    LARGE_INTEGER t, f;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1e9 / (double)f.QuadPart;
}
#else
#include <time.h>
#define NOINLINE __attribute__((noinline))
static double now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}
#endif

static volatile unsigned sink;  /* stops the compiler removing the work */

/* NOINLINE keeps the call itself in all three builds. */
static NOINLINE void work(int amount)
{
    int i;
    PROF_ENTER();
    for (i = 0; i < amount; i++) sink = sink + 1;
    PROF_EXIT();
}

int main(int argc, char **argv)
{
    int calls, amount, i;
    double t;
    FILE *f = argc > 1 ? fopen(argv[1], "r") : NULL;
    if (!f || fscanf(f, "%d %d", &calls, &amount) != 2 || calls < 1) {
        fprintf(stderr, "usage: overhead <input file: calls work>\n");
        return 1;
    }
    fclose(f);
    PROF_ENTER();
    t = now_ns();
    for (i = 0; i < calls; i++) work(amount);
    t = now_ns() - t;
    PROF_EXIT();
    printf("%.2f\n", t / calls);
    return 0;
}
