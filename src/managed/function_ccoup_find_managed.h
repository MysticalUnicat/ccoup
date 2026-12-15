// ccoup
#pragma once
#include <dirent.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_file_present.h"
/* Find the header of a managed declaration by its file name. Writes what to
 * put after #include to out and returns 1 if there is one. */
static int ccoup_find_managed(char *out, size_t size, const struct ccoup_include_list *l,
                              const char *type, const char *name)
{
    char path[PATH_MAX];
    snprintf(path, sizeof path, "src/managed/%s_%s.h", type, name);
    if (ccoup_file_present(l->project, l->plan, path)) {
        snprintf(out, size, "\"%s_%s.h\"", type, name);
        return 1;
    }
    /* Planned files may be in a directory that does not exist yet. */
    snprintf(path, sizeof path, "%s_%s.h", type, name);
    for (size_t i = 0; l->plan && i < l->plan->n; i++) {
        const struct ccoup_change *c = &l->plan->v[i];
        const char *base = strrchr(c->path, '/') + 1;
        if (c->text && strncmp(c->path, "include/", 8) == 0 && !strcmp(base, path)) {
            snprintf(out, size, "\"%s\"", c->path + 8);
            return 1;
        }
    }
    snprintf(path, sizeof path, "%s/include", l->project);
    DIR *d = opendir(path);
    struct dirent *e;
    int found = 0;
    while (d && !found && (e = readdir(d))) {
        if (e->d_name[0] == '.')
            continue;
        snprintf(path, sizeof path, "include/%s/%s_%s.h", e->d_name, type, name);
        if ((found = ccoup_file_present(l->project, l->plan, path)))
            snprintf(out, size, "\"%s/%s_%s.h\"", e->d_name, type, name);
    }
    if (d)
        closedir(d);
    return found;
}
