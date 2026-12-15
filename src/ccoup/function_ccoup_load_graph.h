// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_list_modules.h"
#include "function_ccoup_list_unmanaged.h"
#include "function_ccoup_node_cmp.h"
#include "function_ccoup_scan_dir.h"
#include "function_ccoup_scan_unmanaged_file.h"
/* Add all declarations, or only the managed ones. */
static int ccoup_load_graph(struct ccoup_graph *g, int only_managed)
{
    char **modules = NULL, path[NAME_MAX + 16];
    size_t n_modules = 0, cap_modules = 0;
    int rc = ccoup_list_modules(ccoup_project_path, &modules, &n_modules, &cap_modules);
    for (size_t i = 0; i < n_modules; i++)
        for (int in_src = 0; !rc && in_src < 2; in_src++) {
            snprintf(path, sizeof path, "%s/%.255s", in_src ? "src" : "include",
                     modules[i]);
            rc = ccoup_scan_dir(g, path, in_src);
        }
    ccoup_free_strings(modules, n_modules);
    if (!rc && g->n)
        qsort(g->v, g->n, sizeof *g->v, ccoup_node_cmp);
    char **files = NULL;
    size_t n = 0, cap = 0;
    if (!rc && !only_managed)
        rc = ccoup_list_unmanaged("src/unmanaged", &files, &n, &cap);
    for (size_t i = 0; !rc && i < n; i++)
        rc = ccoup_scan_unmanaged_file(g, files[i]);
    ccoup_free_strings(files, n);
    return rc;
}
