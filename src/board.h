#ifndef BOARD_H
#define BOARD_H
#include <stdio.h>
#include "rng.h"

#define MAX_BOARD 100   /* documented supported range: 1..100 */

/* Representation: board[column] = row. */
void board_shuffle(int *board, int n, Rng *rng);
int  board_conflicts(const int *board, int n);
int  board_is_permutation(const int *board, int n);

/* Independent validator. Returns 1 if valid; otherwise 0 and writes the
 * reason into msg (msg may be NULL). Never looks at a stored fitness. */
int  board_validate(const int *board, int n, char *msg, size_t msg_size);
void board_print(FILE *out, const int *board, int n);
#endif
