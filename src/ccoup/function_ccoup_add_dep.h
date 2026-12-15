// ccoup
#pragma once
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ccoup/struct_ccoup_dep.h"
#include "ccoup/struct_ccoup_entry.h"
#include "function_ccoup_grow.h"
static void ccoup_add_dep(void *arg, const char *path)
{
    struct ccoup_entry *e = arg;
    struct ccoup_dep d = {.path = strdup(path)};
    if (!d.path || !ccoup_grow((void **)&e->deps, e->n_deps, &e->cap_deps, sizeof d)) {
        free(d.path);
        e->out_of_memory = 1;
        return;
    }
    if (stat(path, &d.st) != 0)
        memset(&d.st, 0, sizeof d.st); /* missing */
    e->deps[e->n_deps++] = d;
}
