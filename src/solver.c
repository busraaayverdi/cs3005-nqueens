#include "solver.h"
#include "board.h"
#include "operators.h"
#include "timer.h"
#include <string.h>

void log_header(FILE *f)
{
    fprintf(f, "run_id,generation,individuals,best,average,worst,evaluations\n");
}

static void log_write(GenerationLog *log, int generation, const Population *pop,
                      int count, long evaluations)
{
    PopulationStats s;
    if (log == NULL || log->file == NULL || count < 1) return;
    s = population_stats(pop, count);
    fprintf(log->file, "%s,%d,%d,%d,%.4f,%d,%ld\n", log->run_id, generation,
            count, s.best, s.average, s.worst, evaluations);
}

const char *stop_reason_name(StopReason r)
{
    switch (r) {
    case STOP_SOLUTION:    return "solution_found";
    case STOP_GENERATIONS: return "generation_limit";
    case STOP_EVALUATIONS: return "evaluation_budget";
    default:               return "out_of_memory";
    }
}

/* Evaluate one individual, remember the best ever seen, and report whether
 * the search must stop now (validated solution or budget used up). */
static int evaluate(Individual *ind, const GAConfig *cfg, RunResult *out)
{
    ind->conflicts = board_conflicts(ind->genes, ind->n);
    out->evaluations++;
    if (out->best.conflicts < 0 || ind->conflicts < out->best.conflicts)
        individual_copy(&out->best, ind);
    if (ind->conflicts == 0 && board_validate(ind->genes, ind->n, NULL, 0)) {
        out->success = 1;
        out->reason = STOP_SOLUTION;
        return 1;
    }
    if (out->evaluations >= cfg->max_evaluations) {
        out->reason = STOP_EVALUATIONS;
        return 1;
    }
    return 0;
}

static int result_init(RunResult *out, int n)
{
    memset(out, 0, sizeof *out);
    out->reason = STOP_NO_MEMORY;
    return individual_init(&out->best, n);
}

void copy_elites(const Population *sorted_pop, Population *next, int count)
{
    int i;
    for (i = 0; i < count; i++)
        individual_copy(&next->items[i], &sorted_pop->items[i]);
}

/* Build the next generation. Parents are only read; children go to `next`.
 * Returns 1 if the search must stop. *filled = usable individuals in next. */
static int make_generation(Population *current, Population *next, Individual *spare,
                           const GAConfig *cfg, Rng *rng, RunResult *out, int *filled)
{
    int slot = cfg->elite_count;
    population_sort(current);
    copy_elites(current, next, cfg->elite_count);
    *filled = slot;
    while (slot < cfg->population_size) {
        const Individual *mother = &current->items[select_parent(current, cfg, rng)];
        const Individual *father = &current->items[select_parent(current, cfg, rng)];
        int two_fit = slot + 1 < cfg->population_size;
        Individual *child1 = &next->items[slot];
        /* If only one place is left, the second child is thrown away. */
        Individual *child2 = two_fit ? &next->items[slot + 1] : spare;

        crossover_pair(mother, father, child1, child2, cfg->crossover_probability, rng);
        mutate(child1, cfg->mutation, cfg->mutation_probability, rng);
        slot++;
        *filled = slot;
        if (evaluate(child1, cfg, out)) return 1;
        if (two_fit) {
            mutate(child2, cfg->mutation, cfg->mutation_probability, rng);
            slot++;
            *filled = slot;
            if (evaluate(child2, cfg, out)) return 1;
        }
    }
    return 0;
}

int ga_run(const GAConfig *cfg, GenerationLog *log, RunResult *out)
{
    Population *current = NULL, *next = NULL;
    Individual spare = {0};
    Rng rng;
    double start = timer_now_ms();
    int ok = 0, stop = 0, i, count = 0;

    memset(out, 0, sizeof *out);
    if (!config_validate(cfg, NULL, 0)) return 0;
    if (!result_init(out, cfg->board_size)) return 0;
    current = population_create(cfg->population_size, cfg->board_size);
    next = population_create(cfg->population_size, cfg->board_size);
    if (current == NULL || next == NULL || !individual_init(&spare, cfg->board_size))
        goto cleanup;

    rng_seed(&rng, cfg->seed);
    for (i = 0; i < cfg->population_size && !stop; i++) {
        board_shuffle(current->items[i].genes, cfg->board_size, &rng);
        stop = evaluate(&current->items[i], cfg, out);
        count++;
    }
    log_write(log, 0, current, count, out->evaluations);

    while (!stop) {
        Population *tmp;
        if (out->generations >= cfg->max_generations) {
            out->reason = STOP_GENERATIONS;
            break;
        }
        stop = make_generation(current, next, &spare, cfg, &rng, out, &count);
        log_write(log, out->generations + 1, next, count, out->evaluations);
        if (count == cfg->population_size) out->generations++;
        tmp = current;          /* children become the new parents */
        current = next;
        next = tmp;
    }
    ok = 1;

cleanup:
    individual_free(&spare);
    population_free(current);
    population_free(next);
    out->elapsed_ms = timer_now_ms() - start;
    return ok;
}

int random_search_run(const GAConfig *cfg, RunResult *out)
{
    Individual candidate = {0};
    Rng rng;
    double start = timer_now_ms();

    memset(out, 0, sizeof *out);
    if (!config_validate(cfg, NULL, 0)) return 0;
    if (!result_init(out, cfg->board_size)) return 0;
    if (!individual_init(&candidate, cfg->board_size)) return 0;
    rng_seed(&rng, cfg->seed);
    do {
        board_shuffle(candidate.genes, cfg->board_size, &rng);
    } while (!evaluate(&candidate, cfg, out));
    individual_free(&candidate);
    out->elapsed_ms = timer_now_ms() - start;
    return 1;
}

void result_free(RunResult *r) { individual_free(&r->best); }

void result_print(FILE *f, const char *method, const GAConfig *c, const RunResult *r)
{
    char msg[80];
    int valid = board_validate(r->best.genes, c->board_size, msg, sizeof msg);
    fprintf(f, "\n=== %s result ===\n", method);
    if (r->success && valid)
        fprintf(f, "Outcome            : VALID SOLUTION FOUND\n");
    else
        fprintf(f, "Outcome            : UNSUCCESSFUL SEARCH under the given limits\n"
                   "                     (this does not prove that no solution exists)\n");
    fprintf(f, "Validator          : %s\n", msg);
    fprintf(f, "Termination reason : %s\n", stop_reason_name(r->reason));
    fprintf(f, "Best conflicts     : %d\n", r->best.conflicts);
    fprintf(f, "Generations        : %d\n", r->generations);
    fprintf(f, "Evaluations        : %ld of %ld\n", r->evaluations, c->max_evaluations);
    fprintf(f, "Budget used        : %.1f%%\n", 100.0 * (double)r->evaluations / (double)c->max_evaluations);
    fprintf(f, "Elapsed time       : %.3f ms\n", r->elapsed_ms);
    fprintf(f, "Configuration      : N=%d seed=%llu", c->board_size, (unsigned long long)c->seed);
    if (strcmp(method, "Random search") != 0)
        fprintf(f, " population=%d elite=%d selection=%s tournament=%d\n"
                   "                     crossover=OX pc=%.2f mutation=%s pm=%.2f max_generations=%d",
                c->population_size, c->elite_count, selection_name(c->selection),
                c->tournament_size, c->crossover_probability, mutation_name(c->mutation),
                c->mutation_probability, c->max_generations);
    fprintf(f, "\n");
    board_print(f, r->best.genes, c->board_size);
}
