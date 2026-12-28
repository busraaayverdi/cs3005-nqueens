#include "parse.h"
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

int parse_long(const char *text, long *value)
{
    char *end;
    long v;
    errno = 0;
    v = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE) return 0;
    *value = v;
    return 1;
}

int parse_u64(const char *text, uint64_t *value)
{
    char *end;
    unsigned long long v;
    if (!isdigit((unsigned char)text[0])) return 0;   /* rejects "-1" */
    errno = 0;
    v = strtoull(text, &end, 10);
    if (*end != '\0' || errno == ERANGE) return 0;
    *value = v;
    return 1;
}

int parse_double(const char *text, double *value)
{
    char *end;
    double v;
    errno = 0;
    v = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE) return 0;
    *value = v;
    return 1;
}

char *trim(char *text)
{
    size_t len;
    while (isspace((unsigned char)*text)) text++;
    len = strlen(text);
    while (len > 0 && isspace((unsigned char)text[len - 1])) text[--len] = '\0';
    return text;
}
