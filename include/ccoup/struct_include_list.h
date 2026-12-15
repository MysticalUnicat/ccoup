// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_symbol.h"
/* The #include lines a file needs, and what is needed to work them out. */
struct include_list {
    const char *project;
    char **v;         /* what to write after #include, with quotes or <> */
    size_t n, cap;
    char **unknown;   /* names nothing declares */
    size_t n_unknown, cap_unknown;
    struct symbol *symbols; /* filled when first needed: */
    size_t n_symbols, cap_symbols;
    int has_enums;     /* constants of managed enums are in symbols */
    int has_unmanaged; /* declarations in src/unmanaged are, too */
    const char *include; /* of the header being added to symbols */
    int rc;
};
