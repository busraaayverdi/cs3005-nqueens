# Experiment plan (written before the main experiment was run)

**Question.** How do the selection method and the mutation rate influence the
success and search effort of a genetic algorithm for N-Queens?

**Hypotheses**
1. H1: The GA beats random search clearly at N = 16 and N = 32, but not at N = 4.
2. H2: Tournament selection (size 3) needs fewer evaluations than rank selection,
   because its selection pressure is stronger.
3. H3: A mutation probability that is too low (0.05) lowers the success rate,
   because the population loses diversity and gets stuck.

**Changed variables:** selection method (A vs B); mutation probability (C, A, D).

**Kept constant:** population 100, elite 2, OX with probability 0.80, swap mutation,
tournament size 3, the 30 seeds 1000-1029, and the evaluation budget per board size.

**Measured:** success rate, evaluations to the first solution (successful runs only),
time, final conflicts (failed runs only), standard deviation and median.

**Budgets:** N=4: 2,000; N=8: 20,000; N=16: 100,000; N=32: 500,000 evaluations,
the same for every method, including random search.
