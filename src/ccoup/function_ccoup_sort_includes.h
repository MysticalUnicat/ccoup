// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_include_cmp.h"
#include "function_ccoup_namespace_of.h"
/* Put #include lines in order. A .c starts with the header that declares what
 * it defines. file is relative to the project. */
static int ccoup_sort_includes(struct ccoup_include_list *l, const char *file)
{
    if (l->n)
        qsort(l->v, l->n, sizeof *l->v, ccoup_include_cmp);
    const char *slash = strrchr(file, '/'), *base = slash ? slash + 1 : file, *name;
    const char *dot = strrchr(base, '.');
    if (!dot || strcmp(dot, ".c") != 0 || ccoup_namespace_of(base, &name) < 0)
        return 0;
    char own[PATH_MAX], type[16], symbol[NAME_MAX + 1];
    snprintf(type, sizeof type, "%.*s", (int)(name - base - 1), base);
    snprintf(symbol, sizeof symbol, "%.*s", (int)(dot - name), name);
    if (!ccoup_find_managed(own, sizeof own, l, type, symbol))
        return 0;
    if (!ccoup_add_string(&l->v, &l->n, &l->cap, own))
        return -ENOMEM;
    for (size_t i = 0; i < l->n; i++)
        if (strcmp(l->v[i], own) == 0) {
            char *s = l->v[i];
            memmove(l->v + 1, l->v, i * sizeof *l->v);
            l->v[0] = s;
        }
    return 0;
}
