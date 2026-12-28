#include "rng.h"

/* SplitMix64 generator. */
static uint64_t next_u64(Rng *rng)
{
    uint64_t z;
    rng->state += 0x9E3779B97F4A7C15ULL;
    z = rng->state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void rng_seed(Rng *rng, uint64_t seed) { rng->state = seed; }

int rng_below(Rng *rng, int limit)
{
    uint64_t range, cutoff, value;
    if (limit <= 1) return 0;
    range = (uint64_t)limit;
    /* Reject the incomplete last block so that "%" stays unbiased. */
    cutoff = UINT64_MAX - (UINT64_MAX % range);
    do { value = next_u64(rng); } while (value >= cutoff);
    return (int)(value % range);
}

double rng_unit(Rng *rng)
{
    return (double)(next_u64(rng) >> 11) / 9007199254740992.0; /* 2^53 */
}
