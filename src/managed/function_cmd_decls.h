// ccoup
#pragma once
#include <stdio.h>
#include <string.h>
#include "ccoup/function_parse_file.h"
#include "function_print_decl.h"
static int cmd_decls(const char *project, const char *file)
{
    int rc = parse_file(project, file, 0, print_decl, NULL, NULL);
    if (rc < 0)
        fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
    return rc ? 1 : 0;
}
