#ifndef PARSE_H
#define PARSE_H
#include <stdint.h>
/* Strict conversions: the whole text must be a number. Return 1 if valid. */
int parse_long(const char *text, long *value);
int parse_u64(const char *text, uint64_t *value);
int parse_double(const char *text, double *value);
char *trim(char *text);   /* removes spaces at both ends, in place */
#endif
