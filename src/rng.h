#ifndef RNG_H
#define RNG_H
#include <stdint.h>

/* Our own random generator: the same seed gives the same numbers on every
 * operating system, which the standard rand() does not guarantee. */
typedef struct { uint64_t state; } Rng;

void   rng_seed(Rng *rng, uint64_t seed);
int    rng_below(Rng *rng, int limit);   /* uniform integer in [0, limit) */
double rng_unit(Rng *rng);               /* uniform real in [0, 1)        */
#endif
