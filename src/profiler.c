/* profiler.c - records calls in a calling context tree and an event list.
 *
 * Each tree node is one distinct call path, e.g. main -> f1 -> square.
 * "current" is the node of the function that is running now:
 *     enter: move to the child with that name (create it the first time)
 *     exit : add the elapsed time to the node and move back to its parent
 *
 * Compile with -DPROF_NO_EVENTS to keep the path profile but not the event log.
 * Single-threaded programs only.
 */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 199309L
#endif
#include "profiler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
static double now_us(void)
{
    static double ticks_per_us = 0;
    LARGE_INTEGER t;
    if (ticks_per_us == 0) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        ticks_per_us = (double)f.QuadPart / 1e6;
    }
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / ticks_per_us;
}
#else
#include <time.h>
static double now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}
#endif

#define MAX_EVENTS 5000000UL   /* later events are counted but not stored */

typedef struct Node {
    const char *name;
    struct Node *parent, *first_child, *last_child, *next;
    unsigned long count;
    double inclusive;          /* time in this function and everything it calls */
    double children;           /* the part of it spent in the called functions  */
    double started;
} Node;

typedef struct { double time; const Node *node; int is_start; } Event;

/* One line of the "functions" or "caller -> callee" table. */
typedef struct {
    const char *caller, *callee;
    unsigned long count;
    double inclusive, exclusive;
} Row;

static Node root;              /* stands for "outside the program" */
static Node *current = NULL;
static double origin;
static unsigned long node_count = 0;
static Event *events = NULL;
static unsigned long event_count = 0, event_capacity = 0, events_dropped = 0;

static void write_reports(void);

static void *check(void *p)
{
    if (!p) { fprintf(stderr, "profiler: out of memory\n"); exit(1); }
    return p;
}

static int same(const char *a, const char *b)
{
    return a == b || strcmp(a, b) == 0;
}

static void add_event(double time, const Node *node, int is_start)
{
#ifdef PROF_NO_EVENTS
    (void)time; (void)node; (void)is_start;
#else
    if (event_count == MAX_EVENTS) { events_dropped++; return; }
    if (event_count == event_capacity) {
        event_capacity = event_capacity ? event_capacity * 2 : 4096;
        events = (Event *)check(realloc(events, event_capacity * sizeof(Event)));
    }
    events[event_count].time = time;
    events[event_count].node = node;
    events[event_count].is_start = is_start;
    event_count++;
#endif
}

void prof_enter(const char *function)
{
    Node *n;
    if (!current) {
        current = &root;
        origin = now_us();
        atexit(write_reports);
    }
    for (n = current->first_child; n; n = n->next)
        if (same(n->name, function)) break;
    if (!n) {
        n = (Node *)check(calloc(1, sizeof(Node)));
        n->name = function;
        n->parent = current;
        if (current->last_child) current->last_child->next = n;
        else current->first_child = n;
        current->last_child = n;
        node_count++;
    }
    n->count++;
    current = n;
    n->started = now_us();     /* read last, so this bookkeeping is not timed */
    add_event(n->started, n, 1);
}

static void close_current(double time)
{
    double elapsed = time - current->started;
    current->inclusive += elapsed;
    current->parent->children += elapsed;
    add_event(time, current, 0);
    current = current->parent;
}

void prof_exit(const char *function)
{
    double time = now_us();    /* read first, for the same reason */
    Node *n;
    for (n = current; n && n != &root; n = n->parent)
        if (same(n->name, function)) break;
    if (!n || n == &root) {
        fprintf(stderr, "profiler: end of %s without a start, ignored\n", function);
        return;
    }
    while (current != n) {
        fprintf(stderr, "profiler: missing PROF_EXIT in %s\n", current->name);
        close_current(time);
    }
    close_current(time);
}

/* ---------------------------- writing the results ------------------------- */

static FILE *open_output(const char *file)
{
    const char *dir = getenv("PROF_OUT_DIR");
    char path[1024];
    FILE *f;
    snprintf(path, sizeof path, "%s/%s", dir && *dir ? dir : ".", file);
    f = fopen(path, "w");
    if (!f) fprintf(stderr, "profiler: cannot write %s\n", path);
    return f;
}

static void print_path(FILE *f, const Node *n)
{
    if (n->parent != &root) {
        print_path(f, n->parent);
        fprintf(f, " calls ");
    }
    fprintf(f, "%s", n->name);
}

static void write_paths(FILE *f, const Node *n, int *id)
{
    for (; n; n = n->next) {
        fprintf(f, "%4d %10lu %14.1f %14.1f  ", (*id)++, n->count,
                n->inclusive, n->inclusive - n->children);
        print_path(f, n);
        fprintf(f, "\n");
        write_paths(f, n->first_child, id);
    }
}

static void write_tree(FILE *f, const Node *n, int depth)
{
    for (; n; n = n->next) {
        fprintf(f, "%*s%s  [calls %lu, inclusive %.1f us, exclusive %.1f us]\n",
                depth * 4, "", n->name, n->count,
                n->inclusive, n->inclusive - n->children);
        write_tree(f, n->first_child, depth + 1);
    }
}

/* Adds every node to its row; caller is "" when rows are per function. */
static void collect(const Node *n, Row *rows, int *used, int by_edge)
{
    for (; n; n = n->next) {
        const char *caller = !by_edge ? "" :
                             n->parent == &root ? "(system)" : n->parent->name;
        int i;
        for (i = 0; i < *used; i++)
            if (same(rows[i].callee, n->name) && same(rows[i].caller, caller)) break;
        if (i == *used) {
            memset(&rows[i], 0, sizeof(Row));
            rows[i].caller = caller;
            rows[i].callee = n->name;
            (*used)++;
        }
        rows[i].count += n->count;
        rows[i].inclusive += n->inclusive;
        rows[i].exclusive += n->inclusive - n->children;
        collect(n->first_child, rows, used, by_edge);
    }
}

static void write_reports(void)
{
    FILE *f;
    Row *rows;
    int i, used, id = 0;

    while (current != &root) {
        fprintf(stderr, "profiler: %s was still running at exit\n", current->name);
        close_current(now_us());
    }

    f = open_output("path_profile.txt");
    if (f) {
        rows = (Row *)check(calloc(node_count, sizeof(Row)));

        fprintf(f, "PATH PROFILE (times in microseconds)\n\n");
        fprintf(f, "  id      calls      inclusive      exclusive  path\n");
        write_paths(f, root.first_child, &id);

        fprintf(f, "\nCALLER -> CALLEE\n\n%-20s %-20s %10s\n", "caller", "callee", "calls");
        used = 0;
        collect(root.first_child, rows, &used, 1);
        for (i = 0; i < used; i++)
            fprintf(f, "%-20s %-20s %10lu\n", rows[i].caller, rows[i].callee, rows[i].count);

        fprintf(f, "\nFUNCTION TOTALS (times in microseconds)\n\n%-20s %10s %14s %14s\n",
                "function", "calls", "inclusive", "exclusive");
        used = 0;
        collect(root.first_child, rows, &used, 0);
        for (i = 0; i < used; i++)
            fprintf(f, "%-20s %10lu %14.1f %14.1f\n", rows[i].callee, rows[i].count,
                    rows[i].inclusive, rows[i].exclusive);

        fprintf(f, "\nCALLING CONTEXT TREE\n\n");
        write_tree(f, root.first_child, 0);
        free(rows);
        fclose(f);
    }

#ifndef PROF_NO_EVENTS
    f = open_output("event_log.txt");
    if (f) {
        unsigned long k;
        fprintf(f, "EVENT LOG (time in microseconds since the first recorded event)\n\n");
        fprintf(f, "%8s %14s  %-5s %-20s %s\n", "event", "time", "type", "function", "called by");
        for (k = 0; k < event_count; k++) {
            const Node *n = events[k].node;
            fprintf(f, "%8lu %14.1f  %-5s %-20s %s\n", k + 1, events[k].time - origin,
                    events[k].is_start ? "start" : "end", n->name,
                    n->parent == &root ? "(system)" : n->parent->name);
        }
        if (events_dropped)
            fprintf(f, "\n%lu later events were not stored (limit %lu)\n",
                    events_dropped, MAX_EVENTS);
        fclose(f);
    }
#endif
}
