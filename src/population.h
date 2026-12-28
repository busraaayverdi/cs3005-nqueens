#ifndef POPULATION_H
#define POPULATION_H

typedef struct {
    int *genes;      /* owned by this individual only */
    int  n;
    int  conflicts;  /* lower is better; -1 = not evaluated yet */
} Individual;

typedef struct {
    Individual *items;
    int size;
} Population;

typedef struct { int best; double average; int worst; } PopulationStats;

int  individual_init(Individual *ind, int n);               /* 1 = ok */
void individual_copy(Individual *dst, const Individual *src); /* deep copy */
void individual_free(Individual *ind);

Population *population_create(int size, int n);             /* NULL = no memory */
void population_free(Population *pop);
void population_sort(Population *pop);                      /* best first */
PopulationStats population_stats(const Population *pop, int count);
#endif
