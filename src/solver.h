#ifndef SOLVER_H
#define SOLVER_H
#include <stdio.h>
#include "config.h"
#include "population.h"

typedef enum {
    STOP_SOLUTION, STOP_GENERATIONS, STOP_EVALUATIONS, STOP_NO_MEMORY
} StopReason;

typedef struct {
    int success;            /* 1 only after board_validate() accepted it */
    StopReason reason;
    Individual best;        /* owned: release with result_free() */
    int generations;        /* fully completed generations */
    long evaluations;
    double elapsed_ms;
} RunResult;

/* Optional per-generation CSV log. */
typedef struct { FILE *file; char run_id[96]; } GenerationLog;

void log_header(FILE *file);
const char *stop_reason_name(StopReason r);

/* Both return 1 on a completed run (solved or not), 0 on invalid settings
 * or no memory. log may be NULL. Always call result_free() afterwards. */
int  ga_run(const GAConfig *cfg, GenerationLog *log, RunResult *out);
int  random_search_run(const GAConfig *cfg, RunResult *out);
void result_free(RunResult *r);
void result_print(FILE *out, const char *method, const GAConfig *cfg, const RunResult *r);

/* One replacement step, exposed so that it can be tested by itself. */
void copy_elites(const Population *sorted_pop, Population *next, int count);
#endif
