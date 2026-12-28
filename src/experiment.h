#ifndef EXPERIMENT_H
#define EXPERIMENT_H
#include "config.h"

#define MAX_LIST 200     /* sizes, seeds or configurations in one experiment */
#define MAX_PATH_LEN 256

typedef struct { char name[32]; GAConfig cfg; } NamedConfig;

typedef struct {
    int sizes[MAX_LIST];      int size_count;
    long budgets[MAX_LIST];   int budget_count;   /* one per board size */
    uint64_t seeds[MAX_LIST]; int seed_count;     /* one per repetition */
    NamedConfig configs[MAX_LIST]; int config_count;
    int random_baseline;
    char output[MAX_PATH_LEN];    /* one row per run */
    char summary[MAX_PATH_LEN];   /* one row per method and board size */
    char log[MAX_PATH_LEN];       /* per-generation log; empty = off */
} Experiment;

/* Both return 1 on success; otherwise 0 and an explanation in msg. */
int experiment_load(Experiment *e, const char *path, char *msg, size_t msg_size);
int experiment_run(const Experiment *e, char *msg, size_t msg_size);
#endif
