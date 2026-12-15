// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/typedef_parsed_decl_fn.h"
#include "ccoup/typedef_parsed_dep_fn.h"
#include "ccoup/typedef_parsed_ref_fn.h"
/* What parse_file() does besides parsing. Callbacks may be NULL. */
struct parse_options {
    parsed_decl_fn *decl; /* for each declaration in the file itself */
    parsed_ref_fn *ref;   /* for each use in the file itself; checks types too */
    parsed_dep_fn *dep;   /* for each file read */
    void *arg;            /* for the callbacks */
    int quiet;            /* do not print errors to stderr */
    char **defines;       /* NAME or NAME=VALUE, like the compiler's -D */
    size_t n_defines;
};
