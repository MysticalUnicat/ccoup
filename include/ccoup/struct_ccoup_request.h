// ccoup
#pragma once
#include "ccoup/struct_ccoup_parse_options.h"
/* What the MIR callbacks of a ccoup_parse_file() call need. */
struct ccoup_request {
    const char *path;
    const char *text; /* of the file */
    const struct ccoup_parse_options *options;
};
