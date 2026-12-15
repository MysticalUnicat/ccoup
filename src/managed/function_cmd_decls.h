// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/struct_parse_options.h"
#include "function_print_decl.h"
static int cmd_decls(const char *project, const char *file, char **defines,
                     size_t n_defines)
{
    struct parse_options options = {
        .decl = print_decl, .defines = defines, .n_defines = n_defines,
    };
    int rc = parse_file(project, file, &options);
    if (rc < 0)
        fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
    return rc ? 1 : 0;
}
