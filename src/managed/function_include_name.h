// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <string.h>
#include "ccoup/struct_include_list.h"
#include "function_add_string.h"
#include "function_resolve_name.h"
/* Add what to include for a name the file uses but does not declare. */
static void include_name(void *arg, const char *use, const char *name)
{
    struct include_list *l = arg;
    char include[PATH_MAX];
    if (l->rc || strncmp(name, "__builtin_", 10) == 0)
        return;
    int ok = resolve_name(l, include, sizeof include, use, name)
                 ? add_string(&l->v, &l->n, &l->cap, include)
                 : add_string(&l->unknown, &l->n_unknown, &l->cap_unknown, name);
    if (!ok)
        l->rc = -ENOMEM;
}
