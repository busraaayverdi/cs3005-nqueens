#include "population.h"
#include <stdlib.h>
#include <string.h>

int individual_init(Individual *ind, int n)
{
    ind->n = n;
    ind->conflicts = -1;
    ind->genes = calloc((size_t)n, sizeof *ind->genes);
    return ind->genes != NULL;
}

/* Copies the numbers, not the pointer: the two never share memory. */
void individual_copy(Individual *dst, const Individual *src)
{
    memcpy(dst->genes, src->genes, (size_t)src->n * sizeof *src->genes);
    dst->conflicts = src->conflicts;
}

void individual_free(Individual *ind)
{
    free(ind->genes);
    ind->genes = NULL;
}

Population *population_create(int size, int n)
{
    int i;
    Population *pop = malloc(sizeof *pop);
    if (pop == NULL) return NULL;
    pop->size = size;
    pop->items = calloc((size_t)size, sizeof *pop->items);
    if (pop->items == NULL) { free(pop); return NULL; }
    for (i = 0; i < size; i++) {
        if (!individual_init(&pop->items[i], n)) {
            population_free(pop);   /* free(NULL) is safe for the rest */
            return NULL;
        }
    }
    return pop;
}

void population_free(Population *pop)
{
    int i;
    if (pop == NULL) return;
    for (i = 0; i < pop->size; i++) individual_free(&pop->items[i]);
    free(pop->items);
    free(pop);
}

/* Insertion sort: stable, so ties keep their order on every platform.
 * Moving a struct moves its pointer too, so ownership stays unique. */
void population_sort(Population *pop)
{
    int i;
    for (i = 1; i < pop->size; i++) {
        Individual key = pop->items[i];
        int j = i - 1;
        while (j >= 0 && pop->items[j].conflicts > key.conflicts) {
            pop->items[j + 1] = pop->items[j];
            j--;
        }
        pop->items[j + 1] = key;
    }
}

PopulationStats population_stats(const Population *pop, int count)
{
    PopulationStats s;
    long total = 0;
    int i;
    s.best = s.worst = pop->items[0].conflicts;
    for (i = 0; i < count; i++) {
        int c = pop->items[i].conflicts;
        if (c < s.best) s.best = c;
        if (c > s.worst) s.worst = c;
        total += c;
    }
    s.average = (double)total / count;
    return s;
}
