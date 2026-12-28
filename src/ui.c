#include "ui.h"
#include "board.h"
#include "experiment.h"
#include "parse.h"
#include "solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int input_closed = 0;   /* set when stdin ends, so no loop can hang */

/* Reads one trimmed line. Over-long lines are discarded and count as empty. */
static char *ask(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, size, stdin) == NULL) {
        input_closed = 1;
        buf[0] = '\0';
        return buf;
    }
    if (strchr(buf, '\n') == NULL && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
        printf("  Input too long, ignored.\n");
        buf[0] = '\0';
    }
    return trim(buf);
}

/* Enter keeps the current value; anything that is not a number is asked again. */
static long ask_long(const char *label, long current, long low, long high)
{
    char prompt[128], buf[64];
    snprintf(prompt, sizeof prompt, "%s [%ld]: ", label, current);
    while (!input_closed) {
        long v;
        char *text = ask(prompt, buf, sizeof buf);
        if (text[0] == '\0') return current;
        if (parse_long(text, &v) && v >= low && v <= high) return v;
        printf("  Enter a whole number between %ld and %ld.\n", low, high);
    }
    return current;
}

static double ask_probability(const char *label, double current)
{
    char prompt[128], buf[64];
    snprintf(prompt, sizeof prompt, "%s [%.2f]: ", label, current);
    while (!input_closed) {
        double v;
        char *text = ask(prompt, buf, sizeof buf);
        if (text[0] == '\0') return current;
        if (parse_double(text, &v) && v >= 0.0 && v <= 1.0) return v;
        printf("  Enter a number between 0 and 1, for example 0.20.\n");
    }
    return current;
}

static void show_settings(const GAConfig *c)
{
    printf("\nN=%d  population=%d  elite=%d  max generations=%d  budget=%ld  seed=%llu\n",
           c->board_size, c->population_size, c->elite_count, c->max_generations,
           c->max_evaluations, (unsigned long long)c->seed);
    printf("selection=%s (tournament size %d)  crossover=OX %.2f  mutation=%s %.2f\n",
           selection_name(c->selection), c->tournament_size, c->crossover_probability,
           mutation_name(c->mutation), c->mutation_probability);
}

/* Works on a copy: invalid settings never replace the current ones. */
static void edit_settings(GAConfig *cfg)
{
    GAConfig c = *cfg;
    char msg[128];
    printf("\nPress Enter to keep the value in brackets.\n");
    c.board_size = (int)ask_long("Board size N", c.board_size, -1000000, 1000000);
    c.population_size = (int)ask_long("Population size", c.population_size, 2, MAX_POPULATION);
    c.elite_count = (int)ask_long("Elite count", c.elite_count, 0, MAX_POPULATION);
    c.max_generations = (int)ask_long("Maximum generations", c.max_generations, 1, 1000000000);
    c.max_evaluations = ask_long("Evaluation budget", c.max_evaluations, 1, 2000000000);
    c.selection = ask_long("Selection (1 tournament, 2 rank)", (int)c.selection + 1, 1, 2) == 1
                      ? SELECT_TOURNAMENT : SELECT_RANK;
    c.tournament_size = (int)ask_long("Tournament size", c.tournament_size, 1, MAX_POPULATION);
    c.crossover_probability = ask_probability("Crossover probability", c.crossover_probability);
    c.mutation = ask_long("Mutation (1 swap, 2 inversion)", (int)c.mutation + 1, 1, 2) == 1
                     ? MUTATE_SWAP : MUTATE_INVERSION;
    c.mutation_probability = ask_probability("Mutation probability", c.mutation_probability);
    c.seed = (uint64_t)ask_long("Random seed", (long)c.seed, 0, 2000000000);
    if (config_validate(&c, msg, sizeof msg)) *cfg = c;
    else printf("\nSettings NOT changed: %s\n", msg);
}

static void run_ga(const GAConfig *cfg)
{
    char buf[MAX_PATH_LEN];
    GenerationLog log = {0};
    RunResult r;
    char *path = ask("Log file name, e.g. log.csv (Enter = no log): ", buf, sizeof buf);
    if (path[0] != '\0') {
        log.file = fopen(path, "w");
        if (log.file == NULL) { printf("Cannot create '%s'.\n", path); return; }
        snprintf(log.run_id, sizeof log.run_id, "N%d_S%llu", cfg->board_size,
                 (unsigned long long)cfg->seed);
        log_header(log.file);
    }
    if (ga_run(cfg, &log, &r)) result_print(stdout, "Genetic algorithm", cfg, &r);
    else printf("The run could not be completed (not enough memory).\n");
    result_free(&r);
    if (log.file && fclose(log.file) != 0) printf("Warning: the log was not fully written.\n");
}

static void run_random(const GAConfig *cfg)
{
    RunResult r;
    if (random_search_run(cfg, &r)) result_print(stdout, "Random search", cfg, &r);
    else printf("The run could not be completed (not enough memory).\n");
    result_free(&r);
}

static void check_board(void)
{
    char buf[1024], msg[128], *item;
    int board[MAX_BOARD], n = 0;
    char *text = ask("Rows separated by spaces, e.g. 1 3 0 2: ", buf, sizeof buf);
    for (item = strtok(text, " ,"); item != NULL; item = strtok(NULL, " ,")) {
        long v;
        if (n >= MAX_BOARD || !parse_long(item, &v) || v < -1000000 || v > 1000000) {
            printf("Not a valid list of numbers.\n");
            return;
        }
        board[n++] = (int)v;
    }
    printf("%s: %s\n", board_validate(board, n, msg, sizeof msg) ? "VALID" : "NOT VALID", msg);
}

int ui_batch(const char *path)
{
    char msg[512];
    int ok;
    Experiment *e = malloc(sizeof *e);
    if (e == NULL) { printf("Not enough memory.\n"); return 0; }
    ok = experiment_load(e, path, msg, sizeof msg) && experiment_run(e, msg, sizeof msg);
    if (ok) printf("Results written to %s\n", e->output);
    else printf("Batch failed: %s\n", msg);
    free(e);
    return ok;
}

void ui_menu(void)
{
    GAConfig cfg = config_default();
    char buf[MAX_PATH_LEN];
    while (!input_closed) {
        show_settings(&cfg);
        printf("\n1) Change settings\n2) Run genetic algorithm\n3) Run random search\n"
               "4) Run batch experiment from a file\n5) Check a board with the validator\n0) Exit\n");
        switch (ask_long("Choice", 0, 0, 5)) {
        case 1: edit_settings(&cfg); break;
        case 2: run_ga(&cfg); break;
        case 3: run_random(&cfg); break;
        case 4: {
            char *path = ask("Experiment file [experiments/main.txt]: ", buf, sizeof buf);
            if (!input_closed) ui_batch(path[0] ? path : "experiments/main.txt");
            break;
        }
        case 5: check_board(); break;
        default: printf("Goodbye.\n"); return;
        }
    }
}
