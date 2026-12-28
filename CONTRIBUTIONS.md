# Contribution table

This table lists our own work on the project. We chose the project and planned the work, built and ran the program on our computer, checked results by hand, and extended the code and the tests. The use of AI tools, including for the first version of the code, is described in `AI_USE.md`.

| Task or module | Main contributor | Reviewer | Evidence |
|---|---|---|---|
| Research of the project options and choice of Project 3 | Büşra and Deniz | Joint work | Joint discussion |
| Decisions on how to carry out the project | Büşra and Deniz | Joint work | Joint discussion |
| Code change: budget-used line in the result screen | Büşra | Deniz | `src/solver.c`, commit b7585b9 |
| New test T10: 5-queens board, checked by hand on paper | Büşra | Deniz | `tests/tests.c`, commit 9cf1c50 |
| New test T11: conflicts of a second board, counted by hand | Büşra | Deniz | `tests/tests.c`, commit 6b7f8c7 |
| Code change: success rate in the batch output | Deniz | Büşra | `src/experiment.c`, commit 18c2e9d |
| New experiment: inversion compared with swap mutation | Deniz | Büşra | `experiments/inversion.txt`, commit 8617eb3 |
| New test T21: second OX example, worked by hand | Deniz | Büşra | `tests/tests.c`, commit a13801d |
| New test T54: unknown mutation name is rejected | Deniz | Büşra (ran the test) | `tests/tests.c`, commit 90ed82b |
| Inversion experiment described in the README | Deniz | Büşra (repeated the experiment) | `README.md`, commits 8dfd29d and c677799 |
| Build, tests and full experiment on Windows | Büşra | Deniz (ran the tests) | Result files, `tests/TEST_RESULTS.md` |
| Manual validator checks in the menu | Büşra | Deniz (repeated the checks) | AI-use statement |

Repository: https://github.com/busraaayverdi/cs3005-nqueens. Deniz's commits appear there under the GitHub name `denizdestinapala03-tech`.
