// ccoup
#pragma once
#include <stddef.h>
#include <time.h>
#include "ccoup/struct_dep.h"
#include "ccoup/struct_parsed_decl.h"
struct entry {
    struct entry *next;
    char *file;
    struct parsed_decl *decls;
    size_t n_decls, cap_decls;
    struct dep *deps;
    size_t n_deps, cap_deps;
    int result;       /* of parse_file */
    int out_of_memory;
    struct timespec parsed;
};
