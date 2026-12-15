// ccoup
#pragma once
#include "ccoup/typedef_parsed_decl_fn.h"
#include "ccoup/typedef_parsed_dep_fn.h"
/* Parse a file, given relative to the project directory, and call fn for each
 * declaration in the file itself (not in what it includes). dep may be NULL.
 * Syntax errors are printed to stderr unless quiet. Returns 0, 1 if there were
 * syntax errors, or -errno. */
int parse_file(const char *project, const char *file, int quiet,
               parsed_decl_fn *fn, parsed_dep_fn *dep, void *arg);
