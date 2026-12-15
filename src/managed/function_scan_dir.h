// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/global_namespaces.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_node.h"
#include "function_add_node.h"
#include "function_is_forward.h"
#include "function_namespace_of.h"
static int scan_dir(struct graph *g, const char *dir, int in_src)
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
        char path[PATH_MAX], type[16], symbol[NAME_MAX + 1];
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        snprintf(type, sizeof type, "%.*s", (int)strlen(namespaces[ns]) - 1,
                 namespaces[ns]);
        snprintf(symbol, sizeof symbol, "%.*s", (int)(dot - name), name);
        add_node(g, &(struct node){
            .path = path, .type = type, .name = symbol, .ns = ns,
            .where = !in_src ? 0 : strcmp(dot, ".h") == 0 ? 1 : 2,
        });
    }
    closedir(d);
    return g->rc;
}
