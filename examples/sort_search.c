/* Plain C example: bubble sort, then binary search for some values.
 * Input file: n, n integers, m, m integers to look for. */
#include <stdio.h>
#include "../src/profiler.h"

#define MAX_N 10000
static int items[MAX_N], queries[MAX_N];

static int read_list(FILE *f, int *list)
{
    int n = 0, i;
    PROF_ENTER();
    if (fscanf(f, "%d", &n) != 1 || n < 1 || n > MAX_N) n = 0;
    for (i = 0; i < n; i++)
        if (fscanf(f, "%d", &list[i]) != 1) { n = 0; break; }
    PROF_EXIT();
    return n;
}

static void swap_items(int i, int j)
{
    int t;
    PROF_ENTER();
    t = items[i]; items[i] = items[j]; items[j] = t;
    PROF_EXIT();
}

static void bubble_sort(int n)
{
    int i, j;
    PROF_ENTER();
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (items[j] > items[j + 1]) swap_items(j, j + 1);
    PROF_EXIT();
}

static int compare(int a, int b)
{
    int result;
    PROF_ENTER();
    result = (a > b) - (a < b);
    PROF_EXIT();
    return result;
}

static int binary_search(int n, int value)
{
    int low = 0, high = n - 1, found = -1;
    PROF_ENTER();
    while (low <= high && found < 0) {
        int middle = (low + high) / 2;
        int c = compare(value, items[middle]);
        if (c == 0) found = middle;
        else if (c < 0) high = middle - 1;
        else low = middle + 1;
    }
    PROF_EXIT();
    return found;
}

int main(int argc, char **argv)
{
    FILE *f;
    int n, m, i;
    PROF_ENTER();
    f = fopen(argc > 1 ? argv[1] : "inputs/sort_search.txt", "r");
    if (!f) {
        fprintf(stderr, "cannot read the input file\n");
        PROF_EXIT();
        return 1;
    }
    n = read_list(f, items);
    m = read_list(f, queries);
    fclose(f);
    bubble_sort(n);
    printf("sorted:");
    for (i = 0; i < n; i++) printf(" %d", items[i]);
    printf("\n");
    for (i = 0; i < m; i++)
        printf("search %d: position %d\n", queries[i], binary_search(n, queries[i]));
    PROF_EXIT();
    return 0;
}
