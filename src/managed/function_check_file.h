// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/global_n_project_defines.h"
#include "ccoup/global_project_defines.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_parse_options.h"
#include "function_add_unknown.h"
/* Check the code of a file in a project, and what it includes. Returns 1 and the
 * errors if there are any. */
static int check_file(const char *project, const char *file, struct buf *errors)
{
    size_t before = errors->len;
    struct parse_options options = {
        .ref = add_unknown, .ref_everywhere = 1, .arg = errors, .errors = errors,
        .defines = project_defines, .n_defines = n_project_defines,
    };
    int rc = parse_file(project, file, &options);
    return rc < 0 ? rc : rc || errors->len > before;
}
