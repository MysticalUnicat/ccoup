// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "ccoup/struct_ccoup_ref_list.h"
#include "function_ccoup_add_ref.h"
#include "function_ccoup_ref_cmp.h"
static int ccoup_cmd_deps(const char *project, const char *file, char **defines,
                          size_t n_defines)
{
    char path[PATH_MAX];
    struct ccoup_ref_list l = {0};
    struct ccoup_parse_options options = {
        .ref = ccoup_add_ref, .arg = &l, .defines = defines, .n_defines = n_defines,
    };
    int rc = snprintf(path, sizeof path, "%s/%s", project, file) < PATH_MAX
                 ? 0 : -ENAMETOOLONG;
    if (!rc && (!realpath(project, l.project) || !realpath(path, l.file)))
        rc = -errno;
    if (!rc)
        rc = ccoup_parse_file(project, file, &options);
    if (l.rc)
        rc = l.rc;
    if (l.n)
        qsort(l.v, l.n, sizeof *l.v, ccoup_ref_cmp);
    for (size_t i = 0; i < l.n; i++) {
        puts(l.v[i]);
        free(l.v[i]);
    }
    free(l.v);
    if (rc < 0)
        fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
    return rc ? 1 : 0;
}
