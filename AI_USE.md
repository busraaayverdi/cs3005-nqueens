# AI-use statement

| Tool | Purpose |
|---|---|
| Claude (Anthropic) | Explained the project requirements; generated the C source code, tests, experiment settings and chart script; ran the tests and the experiment; drafted the report |
| Google Antigravity | Produced a separate earlier version, which is not used in this submission |

**How the output was checked:** 51 automatic tests including hand-calculated examples; compiler
warnings and memory checkers; the full experiment repeated on Ubuntu and Windows with identical results except for time;
random search compared with its theoretical success rate.

**Our own checks and corrections:** we built the program on our own Windows computer, where all 51
tests passed and the full experiment gave the same results as before. We also tried the validator by
hand in the menu: it accepted `1 3 0 2`, rejected a board in which row 3 was used twice, and rejected
`1302` typed without spaces as out of range. We corrected the description of AI use in an earlier
draft of this statement.
