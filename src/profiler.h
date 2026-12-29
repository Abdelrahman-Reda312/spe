/* profiler.h - instrumentation to be added inside the functions of a program.
 *
 * C++ : put PROFILE_FUNCTION(); as the first line of a function.
 *       The matching "end" is recorded automatically when the function returns.
 * C   : put PROF_ENTER(); after the declarations at the top of a function and
 *       PROF_EXIT(); immediately before every return (and before the final }).
 *
 * When the program ends, two text files are written to the folder named by the
 * PROF_OUT_DIR environment variable (default: the current folder):
 *       path_profile.txt   and   event_log.txt
 *
 * Compile with -DPROF_DISABLE to remove all the instrumentation.
 */
#ifndef PROFILER_H
#define PROFILER_H

#ifdef __cplusplus
extern "C" {
#endif

void prof_enter(const char *function);
void prof_exit(const char *function);

#ifdef __cplusplus
}
#endif

#ifdef PROF_DISABLE
  #define PROF_ENTER()       ((void)0)
  #define PROF_EXIT()        ((void)0)
  #define PROFILE_FUNCTION() ((void)0)
#else
  #define PROF_ENTER()       prof_enter(__func__)
  #define PROF_EXIT()        prof_exit(__func__)
  #ifdef __cplusplus
    /* The constructor records "start", the destructor records "end". */
    struct ProfScope {
        const char *name;
        explicit ProfScope(const char *n) : name(n) { prof_enter(n); }
        ~ProfScope() { prof_exit(name); }
    };
    #define PROFILE_FUNCTION() ProfScope prof_scope_(__func__)
  #endif
#endif

#endif
