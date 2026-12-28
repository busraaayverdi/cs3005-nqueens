#include "config.h"
#include "board.h"
#include <stdio.h>

GAConfig config_default(void)
{
    GAConfig c;
    c.board_size = 8;
    c.population_size = 100;
    c.max_generations = 10000;
    c.max_evaluations = 100000;
    c.selection = SELECT_TOURNAMENT;
    c.tournament_size = 3;
    c.crossover_probability = 0.80;
    c.mutation = MUTATE_SWAP;
    c.mutation_probability = 0.20;
    c.elite_count = 2;
    c.seed = 1;
    return c;
}

int config_validate(const GAConfig *c, char *msg, size_t size)
{
    const char *error = NULL;
    if (c->board_size < 1)
        error = "N must be a positive integer.";
    else if (c->board_size == 2 || c->board_size == 3)
        error = "N = 2 and N = 3 are proven to have no solution, so no search is run.";
    else if (c->board_size > MAX_BOARD)
        error = "N is above the supported maximum of 100.";
    else if (c->population_size < 2 || c->population_size > MAX_POPULATION)
        error = "Population size must be between 2 and 10000.";
    else if (c->max_generations < 1)
        error = "Maximum generations must be at least 1.";
    else if (c->max_evaluations < 1)
        error = "Evaluation budget must be at least 1.";
    else if (c->selection != SELECT_TOURNAMENT && c->selection != SELECT_RANK)
        error = "Unknown selection method.";
    else if (c->tournament_size < 1 || c->tournament_size > c->population_size)
        error = "Tournament size must be between 1 and the population size.";
    /* Written as !(inside range) so that NaN is rejected as well. */
    else if (!(c->crossover_probability >= 0.0 && c->crossover_probability <= 1.0))
        error = "Crossover probability must be between 0 and 1.";
    else if (c->mutation != MUTATE_SWAP && c->mutation != MUTATE_INVERSION)
        error = "Unknown mutation method.";
    else if (!(c->mutation_probability >= 0.0 && c->mutation_probability <= 1.0))
        error = "Mutation probability must be between 0 and 1.";
    else if (c->elite_count < 0 || c->elite_count >= c->population_size)
        error = "Elite count must be nonnegative and smaller than the population size.";
    if (msg) snprintf(msg, size, "%s", error ? error : "ok");
    return error == NULL;
}

const char *selection_name(SelectionMethod m)
{
    return m == SELECT_TOURNAMENT ? "tournament" : "rank";
}

const char *mutation_name(MutationMethod m)
{
    return m == MUTATE_SWAP ? "swap" : "inversion";
}
