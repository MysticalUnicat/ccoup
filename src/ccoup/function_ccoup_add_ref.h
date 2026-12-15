// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_parsed_ref.h"
#include "ccoup/struct_ccoup_ref_list.h"
#include "function_ccoup_grow.h"
#include "function_ccoup_show_path.h"
/* Add "<type> <name> <where>" to a ref_list, once. */
static void ccoup_add_ref(void *arg, const struct ccoup_parsed_ref *r)
{
    struct ccoup_ref_list *l = arg;
    char real[PATH_MAX], where[PATH_MAX + 2] = "", *line;
    if (l->rc || (r->path && realpath(r->path, real) && !strcmp(real, l->file)))
        return; /* declared in the file itself */
    if (r->path)
        ccoup_show_path(where, sizeof where, l->project, r->path);
    if (asprintf(&line, "%s %s%s%s", r->type, r->name, *where ? " " : "", where) < 0) {
        l->rc = -ENOMEM;
        return;
    }
    for (size_t i = 0; i < l->n; i++)
        if (strcmp(l->v[i], line) == 0) {
            free(line);
            return;
        }
    if (!ccoup_grow((void **)&l->v, l->n, &l->cap, sizeof *l->v)) {
        free(line);
        l->rc = -ENOMEM;
        return;
    }
    l->v[l->n++] = line;
}
