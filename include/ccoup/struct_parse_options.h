// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_buf.h"
#include "ccoup/typedef_free_name_fn.h"
#include "ccoup/typedef_is_typedef_fn.h"
#include "ccoup/typedef_parsed_decl_fn.h"
#include "ccoup/typedef_parsed_dep_fn.h"
#include "ccoup/typedef_parsed_ref_fn.h"
/* What parse_file() does besides parsing. Callbacks may be NULL. */
struct parse_options {
    parsed_decl_fn *decl; /* for each declaration in the file itself */
    parsed_ref_fn *ref;   /* for each use in the file itself; checks types too */
    int ref_everywhere;   /* also for uses in included files */
    free_name_fn *free_name; /* for each name used but not declared in the file */
    is_typedef_fn *is_typedef;
    parsed_dep_fn *dep;   /* for each file read */
    void *arg;            /* for the callbacks */
    struct buf *errors;   /* append errors here and not to stderr, if not NULL */
    int quiet;            /* do not print errors to stderr */
    char **defines;       /* NAME or NAME=VALUE, like the compiler's -D */
    size_t n_defines;
    const char *text;     /* to parse in place of the file's own, if not NULL */
};
