#ifndef CONFIG_H
#define CONFIG_H
#include <stdint.h>
#include <stddef.h>

#define MAX_POPULATION 10000

typedef enum { SELECT_TOURNAMENT, SELECT_RANK } SelectionMethod;
typedef enum { MUTATE_SWAP, MUTATE_INVERSION } MutationMethod;

typedef struct {
    int board_size;
    int population_size;
    int max_generations;
    long max_evaluations;
    SelectionMethod selection;
    int tournament_size;
    double crossover_probability;
    MutationMethod mutation;
    double mutation_probability;   /* per offspring */
    int elite_count;
    uint64_t seed;
} GAConfig;

GAConfig config_default(void);
/* Returns 1 if usable; otherwise 0 and an explanation in msg. */
int config_validate(const GAConfig *cfg, char *msg, size_t msg_size);
const char *selection_name(SelectionMethod m);
const char *mutation_name(MutationMethod m);
#endif
