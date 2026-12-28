#ifndef OPERATORS_H
#define OPERATORS_H
#include "config.h"
#include "population.h"
#include "rng.h"

/* Selection: return the index of the chosen parent. */
int select_tournament(const Population *pop, int tournament_size, Rng *rng);
int select_rank(const Population *sorted_pop, Rng *rng); /* needs best-first order */
int select_parent(const Population *sorted_pop, const GAConfig *cfg, Rng *rng);

/* OX with given cut points (0 <= left <= right < n); deterministic. */
void crossover_ox_at(const int *keep, const int *fill, int *child,
                     int n, int left, int right);
/* With the given probability apply OX; otherwise copy the parents. */
void crossover_pair(const Individual *a, const Individual *b,
                    Individual *child1, Individual *child2,
                    double probability, Rng *rng);

/* With the configured probability, mutate once. Returns 1 if mutated. */
int mutate(Individual *ind, MutationMethod method, double probability, Rng *rng);
#endif
