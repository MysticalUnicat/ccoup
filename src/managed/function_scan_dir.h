// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_decl.h"
#include "ccoup/struct_decls.h"
#include "function_is_forward.h"
#include "function_namespace_of.h"
static int scan_dir(struct decls *out, const char *dir, int in_src,
                    const char *prefix)
{
    int fd = openat(root_fd, dir, O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return 0; /* missing directory: nothing to scan */
    DIR *d = fdopendir(fd);
    if (!d) {
        close(fd);
        return -errno;
    }
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *name, *dot = strrchr(e->d_name, '.');
        int ns = namespace_of(e->d_name, &name);
        if (ns < 0 || !dot || (strcmp(dot, ".c") && strcmp(dot, ".h")))
            continue;
        if (is_forward(ns, in_src))
            continue;
        if (strncasecmp(name, prefix, strlen(prefix)) != 0)
            continue;
        if (out->n == out->cap) {
            size_t cap = out->cap ? out->cap * 2 : 32;
            struct decl *v = realloc(out->v, cap * sizeof *v);
            if (!v) {
                closedir(d);
                return -ENOMEM;
            }
            out->v = v;
            out->cap = cap;
        }
        struct decl *x = &out->v[out->n++];
        snprintf(x->path, sizeof x->path, "%s/%s", dir, e->d_name);
        x->ns = ns;
        x->where = !in_src ? 0 : strcmp(dot, ".h") == 0 ? 1 : 2;
    }
    closedir(d);
    return 0;
}
