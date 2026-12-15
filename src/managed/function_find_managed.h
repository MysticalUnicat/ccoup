// ccoup
#pragma once
#include <dirent.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
/* Find the header of a managed declaration by its file name. Writes what to
 * put after #include to out and returns 1 if there is one. */
static int find_managed(char *out, size_t size, const char *project,
                        const char *type, const char *name)
{
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/src/managed/%s_%s.h", project, type, name);
    if (access(path, F_OK) == 0) {
        snprintf(out, size, "\"%s_%s.h\"", type, name);
        return 1;
    }
    snprintf(path, sizeof path, "%s/include", project);
    DIR *d = opendir(path);
    struct dirent *e;
    int found = 0;
    while (d && !found && (e = readdir(d))) {
        if (e->d_name[0] == '.')
            continue;
        snprintf(path, sizeof path, "%s/include/%s/%s_%s.h", project, e->d_name,
                 type, name);
        if ((found = access(path, F_OK) == 0))
            snprintf(out, size, "\"%s/%s_%s.h\"", e->d_name, type, name);
    }
    if (d)
        closedir(d);
    return found;
}
