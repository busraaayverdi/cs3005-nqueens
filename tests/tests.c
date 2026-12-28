/* Automatic tests. Each one prints input, expected, actual and PASS/FAIL,
 * and the same table is written to tests/TEST_RESULTS.md. */
#include "board.h"
#include "config.h"
#include "experiment.h"
#include "operators.h"
#include "parse.h"
#include "population.h"
#include "solver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TRIALS 10000

static int total, failed;
static FILE *report;

static void record(const char *kind, const char *name, const char *input,
                   const char *expected, const char *actual)
{
    int pass = strcmp(expected, actual) == 0;
    total++;
    if (!pass) failed++;
    printf("[%s] T%02d %s\n", pass ? "PASS" : "FAIL", total, name);
    if (!pass) printf("       expected: %s\n       actual:   %s\n", expected, actual);
    if (report) fprintf(report, "| T%02d | %s | %s | %s | %s | %s | %s |\n", total, kind,
                        name, input, expected, actual, pass ? "PASS" : "FAIL");
}

static void record_int(const char *kind, const char *name, const char *input,
                       long expected, long actual)
{
    char e[32], a[32];
    snprintf(e, sizeof e, "%ld", expected);
    snprintf(a, sizeof a, "%ld", actual);
    record(kind, name, input, e, a);
}

static void test_board(void)
{
    int good[] = {1, 3, 0, 2}, diag[] = {0, 1, 2, 3}, mixed[] = {0, 2, 1, 3};
    int dup[] = {1, 1, 0, 2}, range[] = {1, 4, 0, 2}, neg[] = {1, -1, 0, 2}, one[] = {0};
    char msg[80];
    record_int("normal", "Known solution has no conflicts", "[1,3,0,2]", 0, board_conflicts(good, 4));
    board_validate(good, 4, msg, sizeof msg);
    record("normal", "Validator accepts a known solution", "[1,3,0,2]", "valid solution", msg);
    record_int("normal", "All queens on one diagonal", "[0,1,2,3]", 6, board_conflicts(diag, 4));
    /* By hand: only the pair of columns (1,2) and the pair (0,3) conflict. */
    record_int("normal", "Hand-counted conflicts", "[0,2,1,3]", 2, board_conflicts(mixed, 4));
    board_validate(diag, 4, msg, sizeof msg);
    record("invalid", "Validator rejects a diagonal conflict", "[0,1,2,3]",
           "diagonal conflict at column 1", msg);
    board_validate(dup, 4, msg, sizeof msg);
    record("invalid", "Validator rejects a duplicate row", "[1,1,0,2]", "row 1 is duplicated", msg);
    board_validate(range, 4, msg, sizeof msg);
    record("invalid", "Validator rejects a row that is too large", "[1,4,0,2]",
           "row 4 out of range at column 1", msg);
    board_validate(neg, 4, msg, sizeof msg);
    record("invalid", "Validator rejects a negative row", "[1,-1,0,2]",
           "row -1 out of range at column 1", msg);
    record_int("boundary", "N = 1 is a trivial solution", "[0]", 1, board_validate(one, 1, NULL, 0));
    int five[] = {0, 2, 4, 1, 3};
    record_int("normal", "Validator accepts a 5-queens solution", "[0,2,4,1,3]", 1, board_validate(five, 5, NULL, 0));
    int pairs[] = {0, 1, 3, 2};
    record_int("normal", "Hand-counted conflicts on a second board", "[0,1,3,2]", 2, board_conflicts(pairs, 4));
}

/* Validator and conflict counter are separate code: they must agree. */
static void test_agreement(void)
{
    int board[8], i, disagree = 0, solutions = 0;
    Rng rng;
    rng_seed(&rng, 5);
    for (i = 0; i < TRIALS; i++) {
        int zero, valid;
        board_shuffle(board, 8, &rng);
        zero = board_conflicts(board, 8) == 0;
        valid = board_validate(board, 8, NULL, 0);
        if (zero != valid) disagree++;
        solutions += valid;
    }
    record_int("invariant", "Validator and conflict counter agree", "10000 random boards, N=8", 0, disagree);
    record_int("invariant", "That sample contained real solutions", "same boards; 1 = yes", 1, solutions > 0);
}

static void test_operators(void)
{
    static const int sizes[] = {4, 5, 8, 16, 32, 100};
    int bad_init = 0, bad_cross = 0, bad_swap = 0, bad_inv = 0, parent_changed = 0;
    int wrong_swap = 0, t;
    int keep[] = {0,1,2,3,4,5}, fill[] = {5,3,1,0,2,4}, child[6];
    char text[64];
    Rng rng;
    rng_seed(&rng, 42);
    for (t = 0; t < TRIALS; t++) {
        int n = sizes[t % 6], i, diff = 0;
        Individual a, b, c, d, a0, b0;
        if (!individual_init(&a, n) || !individual_init(&b, n) || !individual_init(&c, n) ||
            !individual_init(&d, n) || !individual_init(&a0, n) || !individual_init(&b0, n)) {
            printf("no memory for tests\n");
            exit(EXIT_FAILURE);
        }
        board_shuffle(a.genes, n, &rng);
        board_shuffle(b.genes, n, &rng);
        if (!board_is_permutation(a.genes, n) || !board_is_permutation(b.genes, n)) bad_init++;
        individual_copy(&a0, &a);
        individual_copy(&b0, &b);
        crossover_pair(&a, &b, &c, &d, 1.0, &rng);
        if (!board_is_permutation(c.genes, n) || !board_is_permutation(d.genes, n)) bad_cross++;
        individual_copy(&a, &c);                 /* a = child before the swap */
        mutate(&c, MUTATE_SWAP, 1.0, &rng);
        for (i = 0; i < n; i++) diff += a.genes[i] != c.genes[i];
        if (diff != 2) wrong_swap++;
        individual_copy(&a, &a0);
        if (!board_is_permutation(c.genes, n)) bad_swap++;
        mutate(&d, MUTATE_INVERSION, 1.0, &rng);
        if (!board_is_permutation(d.genes, n)) bad_inv++;
        /* skipped crossover copies parents; changing a child must not leak back */
        crossover_pair(&a, &b, &c, &d, 0.0, &rng);
        c.genes[0] = -7;
        d.genes[0] = -7;
        if (memcmp(a.genes, a0.genes, (size_t)n * sizeof(int)) ||
            memcmp(b.genes, b0.genes, (size_t)n * sizeof(int))) parent_changed++;
        individual_free(&a); individual_free(&b); individual_free(&c);
        individual_free(&d); individual_free(&a0); individual_free(&b0);
    }
    record_int("invariant", "Initialization always gives permutations", "20000 boards, N=4..100", 0, bad_init);
    record_int("invariant", "Crossover always gives permutations", "20000 children, N=4..100", 0, bad_cross);
    record_int("invariant", "Swap mutation keeps permutations", "10000 mutations", 0, bad_swap);
    record_int("invariant", "Swap mutation changes exactly 2 positions", "10000 mutations", 0, wrong_swap);
    record_int("invariant", "Inversion mutation keeps permutations", "10000 mutations", 0, bad_inv);
    record_int("invariant", "Changing a child never changes a parent", "10000 pairs", 0, parent_changed);

    crossover_ox_at(keep, fill, child, 6, 2, 3);
    snprintf(text, sizeof text, "%d %d %d %d %d %d", child[0], child[1], child[2], child[3], child[4], child[5]);
    record("normal", "OX matches the hand-worked example",
           "keep 0 1 2 3 4 5; fill 5 3 1 0 2 4; cut 2..3", "1 0 2 3 4 5", text);
    int keep2[] = {4, 0, 3, 1, 5, 2}, fill2[] = {1, 2, 5, 0, 4, 3};
    crossover_ox_at(keep2, fill2, child, 6, 1, 2);
    snprintf(text, sizeof text, "%d %d %d %d %d %d", child[0], child[1], child[2],
             child[3], child[4], child[5]);
    record("normal", "OX matches a second worked example",
           "keep 4 0 3 1 5 2; fill 1 2 5 0 4 3; cut 1..2", "5 0 3 4 1 2", text);
}

static void test_probabilities(void)
{
    Individual a, b, c, d;
    Rng rng;
    int t, copies = 1, mutations = 0, tenth = 0;
    if (!individual_init(&a, 8) || !individual_init(&b, 8) ||
        !individual_init(&c, 8) || !individual_init(&d, 8)) exit(EXIT_FAILURE);
    rng_seed(&rng, 9);
    board_shuffle(a.genes, 8, &rng);
    board_shuffle(b.genes, 8, &rng);
    for (t = 0; t < TRIALS; t++) {
        crossover_pair(&a, &b, &c, &d, 0.0, &rng);
        if (memcmp(a.genes, c.genes, 8 * sizeof(int)) || memcmp(b.genes, d.genes, 8 * sizeof(int))) copies = 0;
        mutations += mutate(&c, MUTATE_SWAP, 0.0, &rng);
        tenth += mutate(&d, MUTATE_SWAP, 0.10, &rng);
    }
    record_int("boundary", "Crossover probability 0 copies both parents", "10000 pairs; 1 = all copied", 1, copies);
    record_int("boundary", "Mutation probability 0 never mutates", "10000 offspring", 0, mutations);
    record_int("normal", "Mutation probability 0.10 mutates about 10%", "10000 offspring; 1 = between 900 and 1100",
               1, tenth >= 900 && tenth <= 1100);
    individual_free(&a); individual_free(&b); individual_free(&c); individual_free(&d);
}

static void test_selection_and_elites(void)
{
    static const int values[] = {5, 1, 4, 0, 3};
    int i, r[5] = {0}, k[5] = {0}, ordered = 1, separate;
    char text[64];
    Rng rng;
    Population *p = population_create(5, 4), *next = population_create(5, 4);
    if (!p || !next) exit(EXIT_FAILURE);
    for (i = 0; i < 5; i++) { p->items[i].conflicts = values[i]; p->items[i].genes[0] = values[i]; }
    population_sort(p);
    copy_elites(p, next, 2);
    snprintf(text, sizeof text, "%d %d", next->items[0].conflicts, next->items[1].conflicts);
    record("normal", "Elitism keeps the best two", "conflicts 5 1 4 0 3, elite 2", "0 1", text);
    next->items[0].genes[0] = 99;
    separate = p->items[0].genes[0] == 0;
    record_int("invariant", "An elite copy has its own memory", "change the copy; 1 = original intact", 1, separate);
    rng_seed(&rng, 3);
    for (i = 0; i < 30000; i++) { r[select_rank(p, &rng)]++; k[select_tournament(p, 3, &rng)]++; }
    for (i = 1; i < 5; i++) if (r[i] >= r[i - 1] || k[i] >= k[i - 1]) ordered = 0;
    record_int("normal", "Both selections prefer better individuals", "30000 picks each; 1 = yes", 1, ordered);
    record_int("normal", "Rank selection still picks the worst one", "30000 picks; expected share 1/15; 1 = 1700..2300",
               1, r[4] >= 1700 && r[4] <= 2300);
    population_free(p);
    population_free(next);
}

static void test_config(void)
{
    static const struct { const char *name; int field; double value; } bad[] = {
        {"N = 0", 0, 0}, {"N = -5", 0, -5}, {"N = 2", 0, 2}, {"N = 3", 0, 3}, {"N = 101", 0, 101},
        {"population = 1", 1, 1}, {"elite = population", 2, 100}, {"elite = -1", 2, -1},
        {"mutation probability = 1.5", 3, 1.5}, {"crossover probability = -0.1", 4, -0.1},
        {"tournament size = 0", 5, 0}, {"budget = 0", 6, 0}, {"max generations = 0", 7, 0}
    };
    size_t i;
    char msg[128];
    GAConfig c;
    for (i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        c = config_default();
        switch (bad[i].field) {
        case 0: c.board_size = (int)bad[i].value; break;
        case 1: c.population_size = (int)bad[i].value; break;
        case 2: c.elite_count = (int)bad[i].value; break;
        case 3: c.mutation_probability = bad[i].value; break;
        case 4: c.crossover_probability = bad[i].value; break;
        case 5: c.tournament_size = (int)bad[i].value; break;
        case 6: c.max_evaluations = (long)bad[i].value; break;
        default: c.max_generations = (int)bad[i].value; break;
        }
        record("invalid", "Invalid setting is rejected", bad[i].name, "rejected",
               config_validate(&c, msg, sizeof msg) ? "accepted" : "rejected");
    }
}

static void test_parse(void)
{
    long v;
    double d;
    record_int("invalid", "Text is not accepted as a number", "'abc', '12x', ''; count accepted", 0,
               parse_long("abc", &v) + parse_long("12x", &v) + parse_long("", &v) + parse_double("0.2.1", &d));
}

static void test_ga(void)
{
    GAConfig c = config_default();
    RunResult a, b;
    char text[128];
    int seed, claims = 0, invalid = 0, missing = 0;

    c.board_size = 1;
    ga_run(&c, NULL, &a);
    record_int("boundary", "GA solves N = 1 at once", "N=1; evaluations", 1, a.success ? a.evaluations : -1);
    result_free(&a);

    c = config_default(); c.board_size = 16; c.seed = 77; c.max_evaluations = 5000;
    ga_run(&c, NULL, &a);
    ga_run(&c, NULL, &b);
    record_int("normal", "Same seed gives the same run", "N=16, seed 77, twice; 1 = identical", 1,
               a.evaluations == b.evaluations && a.generations == b.generations &&
               !memcmp(a.best.genes, b.best.genes, 16 * sizeof(int)));
    result_free(&a); result_free(&b);

    c = config_default(); c.board_size = 32; c.population_size = 51; c.max_evaluations = 1234;
    ga_run(&c, NULL, &a);
    snprintf(text, sizeof text, "%d %s %ld", a.success, stop_reason_name(a.reason), a.evaluations);
    record("boundary", "Odd population; stops exactly at the budget; failure reported",
           "N=32, population 51, budget 1234", "0 evaluation_budget 1234", text);
    result_free(&a);

    c.max_evaluations = 10;
    ga_run(&c, NULL, &a);
    snprintf(text, sizeof text, "%d %s %ld", a.success, stop_reason_name(a.reason), a.evaluations);
    record("boundary", "Budget smaller than the population", "N=32, population 51, budget 10",
           "0 evaluation_budget 10", text);
    result_free(&a);

    c.max_evaluations = 1000000; c.max_generations = 3;
    ga_run(&c, NULL, &a);
    /* 51 initial + 3 generations * (51 - 2 elites) = 198 evaluations */
    snprintf(text, sizeof text, "%s %d %ld", stop_reason_name(a.reason), a.generations, a.evaluations);
    record("boundary", "Stops at the generation limit", "N=32, population 51, elite 2, 3 generations",
           "generation_limit 3 198", text);
    result_free(&a);

    for (seed = 1; seed <= 100; seed++) {
        c = config_default();
        c.seed = (uint64_t)seed;
        c.selection = seed % 2 ? SELECT_TOURNAMENT : SELECT_RANK;
        c.mutation = seed % 3 ? MUTATE_SWAP : MUTATE_INVERSION;
        ga_run(&c, NULL, &a);
        random_search_run(&c, &b);
        if (a.success) { claims++; if (!board_validate(a.best.genes, 8, NULL, 0)) invalid++; }
        if (b.success) { claims++; if (!board_validate(b.best.genes, 8, NULL, 0)) invalid++; }
        if (!a.success && a.reason == STOP_SOLUTION) missing++;
        result_free(&a); result_free(&b);
    }
    record_int("invariant", "Every claimed solution passes the validator", "100 GA + 100 random runs, N=8", 0, invalid + missing);
    record_int("invariant", "Those runs did claim solutions", "same runs; 1 = yes", 1, claims > 0);
}

/* With elitism the best conflict count must never get worse. */
static void test_log(void)
{
    const char *path = "test_log.tmp";
    GAConfig c = config_default();
    GenerationLog log;
    RunResult r;
    char line[256];
    int prev = 1 << 30, worse = 0, rows = 0;
    FILE *f = fopen(path, "w");
    if (!f) { record("normal", "Log file can be created", path, "yes", "no"); return; }
    c.board_size = 32; c.max_generations = 200; c.max_evaluations = 1000000;
    log.file = f;
    strcpy(log.run_id, "t");
    ga_run(&c, &log, &r);
    fclose(f);
    f = fopen(path, "r");
    while (f && fgets(line, sizeof line, f)) {
        int g, count, best;
        if (sscanf(line, "t,%d,%d,%d,", &g, &count, &best) != 3) continue;
        if (best > prev) worse++;
        prev = best;
        rows++;
    }
    if (f) fclose(f);
    remove(path);
    record_int("invariant", "With elitism the best never gets worse", "N=32 log, elite 2", 0, worse);
    /* generation 0, the completed ones, and one cut short if any */
    record_int("normal", "Log has a row for every generation", "N=32 log; 1 = yes", 1,
               rows == r.generations + 1 || rows == r.generations + 2);
    result_free(&r);
}

static void try_experiment(const char *name, const char *content, const char *expected)
{
    const char *path = "test_exp.tmp";
    char msg[512] = "";
    Experiment *e = malloc(sizeof *e);
    FILE *f = fopen(path, "w");
    if (!e || !f) exit(EXIT_FAILURE);
    fputs(content, f);
    fclose(f);
    record("invalid", "Bad experiment file is rejected", name, expected,
           experiment_load(e, path, msg, sizeof msg) ? "accepted" : msg);
    remove(path);
    free(e);
}

int main(void)
{
    report = fopen("tests/TEST_RESULTS.md", "w");
    if (report) fprintf(report, "# Test results\n\nGenerated by `make test`. The Actual column is what the "
        "program really returned.\n\n| ID | Type | Test | Input | Expected | Actual | Result |\n"
        "|---|---|---|---|---|---|---|\n");
    test_board();
    test_agreement();
    test_operators();
    test_probabilities();
    test_selection_and_elites();
    test_config();
    test_parse();
    test_ga();
    test_log();
    try_experiment("board size 3", "sizes=3\nbudgets=10\nseeds=1\noutput=x.csv\nrandom_baseline=1\n",
        "board size 3: N = 2 and N = 3 are proven to have no solution, so no search is run.");
    try_experiment("unknown selection name", "sizes=8\nconfig=A,magic,swap,0.1\n",
        "line 2 of 'test_exp.tmp' is not valid");
    try_experiment("unknown mutation name", "sizes=8\nconfig=A,rank,shake,0.1\n",
                   "line 2 of 'test_exp.tmp' is not valid");
    try_experiment("two sizes, one budget", "sizes=4,8\nbudgets=10\nseeds=1\noutput=x.csv\nrandom_baseline=1\n",
        "give exactly one budget per board size");
    printf("\n%d tests, %d failed\n", total, failed);
    if (report) { fprintf(report, "\n**%d tests, %d failed.**\n", total, failed); fclose(report); }
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
