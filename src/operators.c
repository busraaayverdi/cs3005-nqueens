#include "operators.h"
#include "board.h"

/* Pick k random candidates (repeats allowed); the best one wins. */
int select_tournament(const Population *pop, int k, Rng *rng)
{
    int winner = rng_below(rng, pop->size);
    int i;
    for (i = 1; i < k; i++) {
        int rival = rng_below(rng, pop->size);
        if (pop->items[rival].conflicts < pop->items[winner].conflicts)
            winner = rival;
    }
    return winner;
}

/* Linear ranking: with P individuals the best has weight P, the second
 * P-1, ..., the worst 1. Probability = weight / (P(P+1)/2). */
int select_rank(const Population *pop, Rng *rng)
{
    int size = pop->size;
    int ticket = rng_below(rng, size * (size + 1) / 2);
    int i;
    for (i = 0; i < size - 1; i++) {
        int weight = size - i;
        if (ticket < weight) return i;
        ticket -= weight;
    }
    return size - 1;
}

int select_parent(const Population *pop, const GAConfig *cfg, Rng *rng)
{
    if (cfg->selection == SELECT_TOURNAMENT)
        return select_tournament(pop, cfg->tournament_size, rng);
    return select_rank(pop, rng);
}

/* Two different positions with *left < *right (needs n >= 2). */
static void two_positions(int n, Rng *rng, int *left, int *right)
{
    int a = rng_below(rng, n);
    int b = rng_below(rng, n - 1);
    if (b >= a) b++;                     /* skip a, so b != a */
    *left  = a < b ? a : b;
    *right = a < b ? b : a;
}

/* Example: keep = 0 1 2 3 4 5, fill = 5 3 1 0 2 4, left = 2, right = 3
 *   1) copy the segment from keep      : _ _ 2 3 _ _
 *   2) read fill from position 4, wrap : 2 4 5 3 1 0 -> without 2,3: 4 5 1 0
 *   3) write from position 4, wrap     : 1 0 2 3 4 5                         */
void crossover_ox_at(const int *keep, const int *fill, int *child,
                     int n, int left, int right)
{
    char used[MAX_BOARD] = {0};
    int i, write;
    for (i = left; i <= right; i++) {
        child[i] = keep[i];
        used[keep[i]] = 1;
    }
    write = (right + 1) % n;
    for (i = 0; i < n; i++) {
        int value = fill[(right + 1 + i) % n];
        if (!used[value]) {
            child[write] = value;
            write = (write + 1) % n;
        }
    }
}

void crossover_pair(const Individual *a, const Individual *b,
                    Individual *child1, Individual *child2,
                    double probability, Rng *rng)
{
    if (a->n >= 2 && rng_unit(rng) < probability) {
        int left, right;
        two_positions(a->n, rng, &left, &right);
        crossover_ox_at(a->genes, b->genes, child1->genes, a->n, left, right);
        crossover_ox_at(b->genes, a->genes, child2->genes, a->n, left, right);
        child1->conflicts = child2->conflicts = -1;
    } else {
        individual_copy(child1, a);
        individual_copy(child2, b);
    }
}

int mutate(Individual *ind, MutationMethod method, double probability, Rng *rng)
{
    int left, right;
    if (ind->n < 2 || rng_unit(rng) >= probability) return 0;
    two_positions(ind->n, rng, &left, &right);
    do {   /* swap: one exchange; inversion: exchange pairs moving inwards */
        int tmp = ind->genes[left];
        ind->genes[left] = ind->genes[right];
        ind->genes[right] = tmp;
        left++;
        right--;
    } while (method == MUTATE_INVERSION && left < right);
    ind->conflicts = -1;
    return 1;
}
