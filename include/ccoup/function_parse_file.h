// ccoup
#pragma once
#include "ccoup/struct_parse_options.h"
/* Parse a file, given relative to the project directory. What it includes is
 * parsed too, but only reported to the dep callback.
 * Returns 0, 1 if there were errors in the code, or -errno. */
int parse_file(const char *project, const char *file,
               const struct parse_options *options);
