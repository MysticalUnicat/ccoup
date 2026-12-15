// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_is_unmanaged_include.h"
/* The project file that an #include of a managed header, given with its quotes,
 * stands for. */
static void ccoup_include_path(char *out, size_t size,
                               const struct ccoup_include_list *l, const char *include)
{
    int n = (int)strlen(include) - 2;
    if (!strchr(include, '/')) {
        snprintf(out, size, "src/%s/%.*s", l->module, n, include + 1);
        return;
    }
    snprintf(out, size, "include/%.*s", n, include + 1);
    if (ccoup_is_unmanaged_include(include) ||
        !ccoup_file_present(l->project, l->plan, out)) /* static, seen from outside */
        snprintf(out, size, "src/%.*s", n, include + 1);
}
