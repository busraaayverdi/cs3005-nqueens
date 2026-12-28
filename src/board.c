#include "board.h"
#include <stdlib.h>

/* Fisher-Yates shuffle: every permutation is equally likely. */
void board_shuffle(int *board, int n, Rng *rng)
{
    int i;
    for (i = 0; i < n; i++) board[i] = i;
    for (i = n - 1; i > 0; i--) {
        int j = rng_below(rng, i + 1);
        int tmp = board[i];
        board[i] = board[j];
        board[j] = tmp;
    }
}

/* Number of queen pairs on a common diagonal; each pair counted once. */
int board_conflicts(const int *board, int n)
{
    int i, j, conflicts = 0;
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++)
            if (abs(board[i] - board[j]) == j - i) conflicts++;
    return conflicts;
}

int board_is_permutation(const int *board, int n)
{
    char seen[MAX_BOARD] = {0};
    int i;
    if (n < 1 || n > MAX_BOARD) return 0;
    for (i = 0; i < n; i++) {
        if (board[i] < 0 || board[i] >= n || seen[board[i]]) return 0;
        seen[board[i]] = 1;
    }
    return 1;
}

int board_validate(const int *board, int n, char *msg, size_t msg_size)
{
    /* Written separately from board_conflicts() on purpose: it marks used
     * rows and diagonals, so one bug cannot hide in both functions. */
    char row_used[MAX_BOARD] = {0};
    char sum_used[2 * MAX_BOARD] = {0};
    char diff_used[2 * MAX_BOARD] = {0};
    int col;

    if (board == NULL || n < 1 || n > MAX_BOARD) {
        if (msg) snprintf(msg, msg_size, "invalid board size");
        return 0;
    }
    for (col = 0; col < n; col++) {   /* one array cell = one queen per column */
        int row = board[col];
        if (row < 0 || row >= n) {
            if (msg) snprintf(msg, msg_size, "row %d out of range at column %d", row, col);
            return 0;
        }
        if (row_used[row]) {
            if (msg) snprintf(msg, msg_size, "row %d is duplicated", row);
            return 0;
        }
        if (sum_used[row + col] || diff_used[row - col + n]) {
            if (msg) snprintf(msg, msg_size, "diagonal conflict at column %d", col);
            return 0;
        }
        row_used[row] = 1;
        sum_used[row + col] = 1;
        diff_used[row - col + n] = 1;
    }
    if (msg) snprintf(msg, msg_size, "valid solution");
    return 1;
}

void board_print(FILE *out, const int *board, int n)
{
    int row, col;
    if (n <= 32) {
        for (row = 0; row < n; row++) {
            for (col = 0; col < n; col++)
                fprintf(out, "%c ", board[col] == row ? 'Q' : '.');
            fprintf(out, "\n");
        }
    }
    fprintf(out, "board[column] = row: [");
    for (col = 0; col < n; col++)
        fprintf(out, "%s%d", col ? ", " : "", board[col]);
    fprintf(out, "]\n");
}
