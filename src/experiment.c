#include "experiment.h"
#include "board.h"
#include "parse.h"
#include "solver.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- reading the experiment file ---------- */

static int read_int(const char *text, int *out)
{
    long v;
    if (!parse_long(text, &v) || v < INT_MIN || v > INT_MAX) return 0;
    *out = (int)v;
    return 1;
}

static int set_path(char *dst, const char *value)
{
    if (value[0] == '\0' || strlen(value) >= MAX_PATH_LEN) return 0;
    strcpy(dst, value);
    return 1;
}

/* "config = name, selection, mutation, probability" */
static int read_config_line(Experiment *e, char *value, const GAConfig *shared)
{
    NamedConfig *nc;
    char *part[4];
    int i;
    if (e->config_count >= MAX_LIST) return 0;
    for (i = 0; i < 4; i++) {
        part[i] = strtok(i == 0 ? value : NULL, ",");
        if (part[i] == NULL) return 0;
        part[i] = trim(part[i]);
    }
    if (strtok(NULL, ",") != NULL) return 0;
    nc = &e->configs[e->config_count];
    nc->cfg = *shared;
    if (part[0][0] == '\0' || strlen(part[0]) >= sizeof nc->name) return 0;
    strcpy(nc->name, part[0]);
    if (strcmp(part[1], "tournament") == 0) nc->cfg.selection = SELECT_TOURNAMENT;
    else if (strcmp(part[1], "rank") == 0)  nc->cfg.selection = SELECT_RANK;
    else return 0;
    if (strcmp(part[2], "swap") == 0)           nc->cfg.mutation = MUTATE_SWAP;
    else if (strcmp(part[2], "inversion") == 0) nc->cfg.mutation = MUTATE_INVERSION;
    else return 0;
    if (!parse_double(part[3], &nc->cfg.mutation_probability)) return 0;
    e->config_count++;
    return 1;
}

static int read_list(Experiment *e, const char *key, char *value)
{
    char *item;
    int count = 0;
    for (item = strtok(value, ","); item != NULL; item = strtok(NULL, ",")) {
        item = trim(item);
        if (count >= MAX_LIST) return 0;
        if (strcmp(key, "sizes") == 0) {
            if (!read_int(item, &e->sizes[count])) return 0;
        } else if (strcmp(key, "budgets") == 0) {
            if (!parse_long(item, &e->budgets[count])) return 0;
        } else if (!parse_u64(item, &e->seeds[count])) {
            return 0;
        }
        count++;
    }
    if (strcmp(key, "sizes") == 0) e->size_count = count;
    else if (strcmp(key, "budgets") == 0) e->budget_count = count;
    else e->seed_count = count;
    return count > 0;
}

/* Check every combination before the first run starts. */
static int check_experiment(const Experiment *e, char *msg, size_t size)
{
    char why[128];
    int i, j;
    if (e->size_count == 0 || e->seed_count == 0 || e->output[0] == '\0' ||
        (e->config_count == 0 && !e->random_baseline)) {
        snprintf(msg, size, "sizes, seeds (or base_seed + repetitions), output and "
                            "at least one config or random_baseline are required");
        return 0;
    }
    if (e->budget_count != e->size_count) {
        snprintf(msg, size, "give exactly one budget per board size");
        return 0;
    }
    for (i = 0; i < e->size_count; i++) {
        GAConfig c = config_default();
        c.board_size = e->sizes[i];
        c.max_evaluations = e->budgets[i];
        if (!config_validate(&c, why, sizeof why)) {
            snprintf(msg, size, "board size %d: %s", e->sizes[i], why);
            return 0;
        }
        for (j = 0; j < e->config_count; j++) {
            c = e->configs[j].cfg;
            c.board_size = e->sizes[i];
            c.max_evaluations = e->budgets[i];
            if (!config_validate(&c, why, sizeof why)) {
                snprintf(msg, size, "config %s: %s", e->configs[j].name, why);
                return 0;
            }
        }
    }
    return 1;
}

int experiment_load(Experiment *e, const char *path, char *msg, size_t size)
{
    char line[2048];
    GAConfig shared = config_default();
    uint64_t base_seed = 0;
    int repetitions = 0, have_base = 0, number = 0, i;
    FILE *f = fopen(path, "r");

    memset(e, 0, sizeof *e);
    if (f == NULL) {
        snprintf(msg, size, "cannot open '%s'", path);
        return 0;
    }
    while (fgets(line, sizeof line, f)) {
        char *key = trim(line), *value, *equals;
        int ok;
        number++;
        if (key[0] == '\0' || key[0] == '#') continue;
        equals = strchr(key, '=');
        if (equals == NULL) { ok = 0; goto check; }
        *equals = '\0';
        value = trim(equals + 1);
        key = trim(key);
        if (!strcmp(key, "sizes") || !strcmp(key, "budgets") || !strcmp(key, "seeds"))
            ok = read_list(e, key, value);
        else if (!strcmp(key, "base_seed"))
            ok = have_base = parse_u64(value, &base_seed);
        else if (!strcmp(key, "repetitions"))
            ok = read_int(value, &repetitions) && repetitions >= 1 && repetitions <= MAX_LIST;
        else if (!strcmp(key, "population"))      ok = read_int(value, &shared.population_size);
        else if (!strcmp(key, "elite"))           ok = read_int(value, &shared.elite_count);
        else if (!strcmp(key, "tournament_size")) ok = read_int(value, &shared.tournament_size);
        else if (!strcmp(key, "max_generations")) ok = read_int(value, &shared.max_generations);
        else if (!strcmp(key, "crossover_probability"))
            ok = parse_double(value, &shared.crossover_probability);
        else if (!strcmp(key, "random_baseline"))
            ok = read_int(value, &e->random_baseline);
        else if (!strcmp(key, "output"))  ok = set_path(e->output, value);
        else if (!strcmp(key, "summary")) ok = set_path(e->summary, value);
        else if (!strcmp(key, "log"))     ok = set_path(e->log, value);
        else if (!strcmp(key, "config"))  ok = read_config_line(e, value, &shared);
        else ok = 0;
check:
        if (!ok) {
            snprintf(msg, size, "line %d of '%s' is not valid", number, path);
            fclose(f);
            return 0;
        }
    }
    fclose(f);
    if (have_base && repetitions > 0 && e->seed_count == 0) {
        for (i = 0; i < repetitions; i++) e->seeds[i] = base_seed + (uint64_t)i;
        e->seed_count = repetitions;
    }
    return check_experiment(e, msg, size);
}

/* ---------- running ---------- */

static void write_run(FILE *f, const char *run_id, const char *name, int is_ga,
                      const GAConfig *c, const RunResult *r)
{
    int i;
    fprintf(f, "%s,%s,%s,%d,%llu,", run_id, is_ga ? "GA" : "random", name,
            c->board_size, (unsigned long long)c->seed);
    if (is_ga)
        fprintf(f, "%s,%d,%s,%.3f,%.3f,%d,%d,%d,", selection_name(c->selection),
                c->tournament_size, mutation_name(c->mutation), c->mutation_probability,
                c->crossover_probability, c->population_size, c->elite_count,
                c->max_generations);
    else
        fprintf(f, ",,,,,,,,");
    fprintf(f, "%ld,%d,%s,%d,%d,%ld,%.3f,", c->max_evaluations, r->success,
            stop_reason_name(r->reason), r->best.conflicts, r->generations,
            r->evaluations, r->elapsed_ms);
    for (i = 0; i < c->board_size; i++)
        fprintf(f, "%s%d", i ? " " : "", r->best.genes[i]);
    fprintf(f, "\n");
}

static int compare_doubles(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

/* Writes "mean,sd,median"; empty cells when there is nothing to average.
 * sd is the sample standard deviation and needs at least two values. */
static void write_stats(FILE *f, double *v, int count)
{
    double mean = 0.0, squares = 0.0, median;
    int i;
    if (count == 0) { fprintf(f, ",,"); return; }
    for (i = 0; i < count; i++) mean += v[i];
    mean /= count;
    for (i = 0; i < count; i++) squares += (v[i] - mean) * (v[i] - mean);
    qsort(v, (size_t)count, sizeof *v, compare_doubles);
    median = count % 2 ? v[count / 2] : (v[count / 2 - 1] + v[count / 2]) / 2.0;
    fprintf(f, "%.3f,", mean);
    if (count > 1) fprintf(f, "%.3f", sqrt(squares / (count - 1)));
    fprintf(f, ",%.3f", median);
}

int experiment_run(const Experiment *e, char *msg, size_t size)
{
    FILE *raw = NULL, *sum = NULL, *log = NULL;
    int s, c, k, ok = 0;

    raw = fopen(e->output, "w");
    if (e->summary[0]) sum = fopen(e->summary, "w");
    if (e->log[0]) log = fopen(e->log, "w");
    if (raw == NULL || (e->summary[0] && sum == NULL) || (e->log[0] && log == NULL)) {
        snprintf(msg, size, "cannot create an output file (does the folder exist?)");
        goto cleanup;
    }
    fprintf(raw, "run_id,method,config,n,seed,selection,tournament_size,mutation,"
                 "mutation_probability,crossover_probability,population,elite,"
                 "max_generations,budget,success,termination,best_conflicts,"
                 "generations,evaluations,time_ms,best_board\n");
    if (sum) fprintf(sum, "n,config,budget,runs,successes,success_rate_percent,"
                 "evals_mean_successful_only,evals_sd_successful_only,evals_median_successful_only,"
                 "time_ms_mean_all,time_ms_sd_all,time_ms_median_all,"
                 "conflicts_mean_failed_only,conflicts_sd_failed_only,conflicts_median_failed_only\n");
    if (log) log_header(log);

    for (s = 0; s < e->size_count; s++) {
        /* Index config_count stands for the random-search baseline. */
        int methods = e->config_count + (e->random_baseline ? 1 : 0);
        for (c = 0; c < methods; c++) {
            int is_ga = c < e->config_count;
            const char *name = is_ga ? e->configs[c].name : "RANDOM";
            GAConfig cfg = is_ga ? e->configs[c].cfg : config_default();
            double evals[MAX_LIST], times[MAX_LIST], fails[MAX_LIST];
            int wins = 0, losses = 0;
            cfg.board_size = e->sizes[s];
            cfg.max_evaluations = e->budgets[s];
            for (k = 0; k < e->seed_count; k++) {
                GenerationLog glog;
                RunResult r;
                int done;
                cfg.seed = e->seeds[k];
                glog.file = log;
                snprintf(glog.run_id, sizeof glog.run_id, "%s_N%d_S%llu", name,
                         cfg.board_size, (unsigned long long)cfg.seed);
                done = is_ga ? ga_run(&cfg, &glog, &r) : random_search_run(&cfg, &r);
                if (!done) {
                    result_free(&r);
                    snprintf(msg, size, "run %s could not be completed", glog.run_id);
                    goto cleanup;
                }
                write_run(raw, glog.run_id, name, is_ga, &cfg, &r);
                times[k] = r.elapsed_ms;
                if (r.success) evals[wins++] = (double)r.evaluations;
                else fails[losses++] = r.best.conflicts;
                result_free(&r);
            }
            if (sum) {
                fprintf(sum, "%d,%s,%ld,%d,%d,%.1f,", cfg.board_size, name,
                        cfg.max_evaluations, e->seed_count, wins,
                        100.0 * wins / e->seed_count);
                write_stats(sum, evals, wins);
                fprintf(sum, ",");
                write_stats(sum, times, e->seed_count);
                fprintf(sum, ",");
                write_stats(sum, fails, losses);
                fprintf(sum, "\n");
            }
            printf("N=%-3d config=%-8s solved %d of %d runs (%.1f%%)\n",
                   cfg.board_size, name, wins, e->seed_count,
                   100.0 * wins / e->seed_count);
        }
    }
    ok = 1;

cleanup:
    /* fclose also reports delayed write errors such as a full disk. */
    if (raw && (ferror(raw) | fclose(raw)) && ok) ok = 0, snprintf(msg, size, "write error in run file");
    if (sum && (ferror(sum) | fclose(sum)) && ok) ok = 0, snprintf(msg, size, "write error in summary file");
    if (log && (ferror(log) | fclose(log)) && ok) ok = 0, snprintf(msg, size, "write error in log file");
    return ok;
}
