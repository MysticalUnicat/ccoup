// ccoup
#pragma once
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ccoup/struct_dep.h"
#include "ccoup/struct_entry.h"
#include "function_grow.h"
static void add_dep(void *arg, const char *path)
{
    struct entry *e = arg;
    struct dep d = {.path = strdup(path)};
    if (!d.path || !grow((void **)&e->deps, e->n_deps, &e->cap_deps, sizeof d)) {
        free(d.path);
        e->out_of_memory = 1;
        return;
    }
    if (stat(path, &d.st) != 0)
        memset(&d.st, 0, sizeof d.st); /* missing */
    e->deps[e->n_deps++] = d;
}
