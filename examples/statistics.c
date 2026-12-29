/* Plain C example: mean and standard deviation of a list of numbers.
 * mean() is reached by two different paths, which a flat profile would hide.
 * Input file: n, then n integers. */
#include <math.h>
#include <stdio.h>
#include "../src/profiler.h"

#define MAX_N 10000
static double data[MAX_N];

static int read_numbers(const char *file)
{
    FILE *f;
    int n = 0, i;
    PROF_ENTER();
    f = fopen(file, "r");
    if (!f) { PROF_EXIT(); return 0; }
    if (fscanf(f, "%d", &n) != 1 || n < 1 || n > MAX_N) n = 0;
    for (i = 0; i < n; i++)
        if (fscanf(f, "%lf", &data[i]) != 1) { n = 0; break; }
    fclose(f);
    PROF_EXIT();
    return n;
}

static double sum(int n)
{
    double total = 0;
    int i;
    PROF_ENTER();
    for (i = 0; i < n; i++) total += data[i];
    PROF_EXIT();
    return total;
}

static double mean(int n)
{
    double m;
    PROF_ENTER();
    m = sum(n) / n;
    PROF_EXIT();
    return m;
}

static double square(double x)
{
    PROF_ENTER();
    x = x * x;
    PROF_EXIT();
    return x;
}

static double variance(int n)
{
    double m, total = 0;
    int i;
    PROF_ENTER();
    m = mean(n);
    for (i = 0; i < n; i++) total += square(data[i] - m);
    PROF_EXIT();
    return total / n;
}

static double std_dev(int n)
{
    double s;
    PROF_ENTER();
    s = sqrt(variance(n));
    PROF_EXIT();
    return s;
}

int main(int argc, char **argv)
{
    int n;
    PROF_ENTER();
    n = read_numbers(argc > 1 ? argv[1] : "inputs/statistics.txt");
    if (n == 0) {
        fprintf(stderr, "cannot read the input file\n");
        PROF_EXIT();
        return 1;
    }
    printf("n       = %d\n", n);
    printf("mean    = %.3f\n", mean(n));
    printf("std dev = %.3f\n", std_dev(n));
    PROF_EXIT();
    return 0;
}
