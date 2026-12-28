# AI-use statement

| Tool | Purpose |
|---|---|
| Claude (Anthropic) | Explained the project requirements; generated the first version of the C source code and tests, the experiment settings and the chart script; ran the tests and the experiment; suggested the later code, test and README changes that we applied; drafted the report |
| Google Antigravity | Produced a separate earlier version, which is not used in this submission; reviewed a late version of this project and pointed out a missing Makefile and empty table cells |
| Google Gemini | Reviewed the final report and charts; its comments were checked against the CSV files with Claude, and the run counts and the Table 2 caption were clarified |

**How the output was checked:** 55 automatic tests including hand-calculated examples; compiler
warnings and memory checkers; the full experiment repeated on Ubuntu and Windows with identical results except for time;
random search compared with its theoretical success rate.

**Our own checks and corrections:** we built the program on our own Windows computer, where all
tests passed and the full experiment gave the same results as before. We also tried the validator by
hand in the menu: it accepted `1 3 0 2`, rejected a board in which row 3 was used twice, and rejected
`1302` typed without spaces as out of range. We added a new validator test for the board
`0 2 4 1 3` and checked its rows and diagonals by hand on paper. We also
counted the conflicts of the board `0 1 3 2` by hand, found two, and added a test that confirms it. We also worked through a second
order-crossover example by hand and added it as a test. We corrected the description of
AI use in an earlier draft of this statement.
