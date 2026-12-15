// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_add_unknown.h"
/* Check the code of a file in a project, and what it includes. Returns 1 and the
 * errors if there are any. */
static int ccoup_check_file(const char *project, const char *file,
                            struct ccoup_buf *errors)
{
    size_t before = errors->len;
    struct ccoup_parse_options options = {
        .ref = ccoup_add_unknown, .ref_everywhere = 1, .arg = errors, .errors = errors,
        .defines = ccoup_project_defines, .n_defines = ccoup_n_project_defines,
    };
    int rc = ccoup_parse_file(project, file, &options);
    return rc < 0 ? rc : rc || errors->len > before;
}
