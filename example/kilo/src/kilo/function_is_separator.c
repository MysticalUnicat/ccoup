// ccoup
#include "kilo/function_is_separator.h"
#include <ctype.h>
#include <stddef.h>
#include <string.h>
int is_separator(int c) {
    return c == '\0' || isspace(c) || strchr(",.()+-/*=~%[];",c) != NULL;
}
