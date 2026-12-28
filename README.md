# N-Queens Genetic Algorithm Solver (CS3005 Term Project 3)

Büşra Ayverdi (230-201-064), Deniz Destina Pala (230-201-043)

## Requirements
GCC (C11) and GNU Make. No other library is needed.
Ubuntu / WSL: `sudo apt install build-essential`

## Build and run (from the project folder)
```
make              # build
./nqueens         # interactive menu
make test         # run all tests, rewrites tests/TEST_RESULTS.md
make experiment   # run the main experiment, rewrites results/
make clean
```
Without Make: `gcc -std=c11 -O2 -Wall -Wextra src/*.c -o nqueens -lm`

## Windows
Install GCC once with `winget install --id BrechtSanders.WinLibs.POSIX.UCRT --exact`, open a new
terminal in the project folder, then:
```
gcc -std=c11 -O2 -Wall -Wextra src/rng.c src/timer.c src/board.c src/population.c src/config.c src/operators.c src/solver.c src/parse.c src/experiment.c src/ui.c src/main.c -o nqueens.exe -lm
.\nqueens.exe
gcc -std=c11 -O2 -Wall -Wextra -Isrc src/rng.c src/timer.c src/board.c src/population.c src/config.c src/operators.c src/solver.c src/parse.c src/experiment.c tests/tests.c -o run_tests.exe -lm
.\run_tests.exe
.\nqueens.exe batch experiments/main.txt
```

## Menu example
Choose `2`, press Enter for no log: the program solves N = 8 with the default settings.
Choose `1` to change N or any parameter, `5` and `1 3 0 2` to try the validator.

## Batch experiment
`./nqueens batch experiments/main.txt`. The file format is explained by the comments inside it.
`seeds = 5, 17, 99` can replace `base_seed` and `repetitions`.

## Inversion experiment
This extra experiment compares swap mutation (A) with inversion mutation (E). All other settings and the 30 seeds are the same.

./nqueens batch experiments/inversion.txt

| N | A: swap | E: inversion |
|---|---|---|
| 16 | 22 of 30 solved | 14 of 30 solved |
| 32 | 30 of 30 solved | 1 of 30 solved |

Swap mutation solved more boards at both sizes. A possible reason is that swap moves only two queens, while inversion can move many queens at once and break a board that is almost solved. We did not test this reason directly.


## Sample files (`samples/`)
```
./nqueens batch samples/quick.txt     # small experiment, about a second
./nqueens batch samples/invalid.txt   # must be rejected with an explanation
./nqueens < samples/menu_input.txt    # menu session with prepared input
```

## Charts
`python3 tools/plot.py` redraws `charts/` from `results/` (needs `pip install matplotlib`).

## Files
| File | Job |
|---|---|
| `src/rng` | random numbers, identical on every platform |
| `src/board` | shuffle, conflict count, independent validator, printing |
| `src/population` | individuals, memory ownership, sorting, statistics |
| `src/config` | parameters and their validation |
| `src/operators` | tournament and rank selection, OX, swap and inversion mutation |
| `src/solver` | GA loop, elitism, stopping rules, log, random search |
| `src/experiment` | batch mode and CSV results |
| `src/parse`, `src/timer` | strict number reading, time measurement |
| `src/ui`, `src/main` | menu and program start |
| `tests/tests.c` | automatic tests |
| `experiments/` | experiment settings and plan |
| `tests/TEST_RESULTS.md` | input, expected, actual and result of every test |
| `docs/Report.pdf`, `docs/Report.docx` | technical report |
| `results/` | raw runs, summary, per-generation log |

## Design decisions
- Supported N: 1 and 4-100. N = 2 and 3 have no solution and are reported as such.
- Rank selection: with P individuals the best has weight P, the worst 1.
- Mutation probability is per offspring. Both positions are drawn uniformly and always differ.
- Every initial individual and every offspring costs one evaluation. Elites are not evaluated again.
- The search stops inside a generation when it finds a solution or uses up the budget. The last
  log row can therefore cover fewer individuals (column `individuals`) and is not counted as a
  completed generation.
- A log ends when its run ends. Later generations are missing, not zero.
- Runs with the same seed and settings are identical except for time.
- Time is processor time on Linux/macOS and wall-clock time on Windows.
