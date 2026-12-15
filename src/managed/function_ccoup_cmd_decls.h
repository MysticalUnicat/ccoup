// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_print_decl.h"
static int ccoup_cmd_decls(const char *project, const char *file, char **defines,
                           size_t n_defines)
{
    struct ccoup_parse_options options = {
        .decl = ccoup_print_decl, .defines = defines, .n_defines = n_defines,
    };
    int rc = ccoup_parse_file(project, file, &options);
    if (rc < 0)
        fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
    return rc ? 1 : 0;
}
