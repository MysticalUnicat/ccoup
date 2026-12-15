// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_resolve_name.h"
/* Add what to include for a name the file uses but does not declare. */
static void ccoup_include_name(void *arg, const char *use, const char *name)
{
    struct ccoup_include_list *l = arg;
    char include[PATH_MAX];
    if (l->rc || strncmp(name, "__builtin_", 10) == 0)
        return;
    int ok = ccoup_resolve_name(l, include, sizeof include, use, name)
                 ? ccoup_add_string(&l->v, &l->n, &l->cap, include)
                 : ccoup_add_string(&l->unknown, &l->n_unknown, &l->cap_unknown, name);
    if (!ok)
        l->rc = -ENOMEM;
}
