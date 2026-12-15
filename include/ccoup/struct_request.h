// ccoup
#pragma once
#include "ccoup/struct_parse_options.h"
/* What the MIR callbacks of a parse_file() call need. */
struct request {
    const char *path;
    const char *text; /* of the file */
    const struct parse_options *options;
};
