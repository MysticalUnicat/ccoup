// ccoup
#pragma once
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_graph.h"
#include "function_free_strings.h"
#include "function_list_unmanaged.h"
#include "function_node_cmp.h"
#include "function_scan_dir.h"
#include "function_scan_unmanaged_file.h"
/* Add all declarations, or only the managed ones. */
static int load_graph(struct graph *g, int only_managed)
{
    /* include/<project_name>/ for every project name directory */
    int fd = openat(root_fd, "include", O_RDONLY | O_DIRECTORY), rc = 0;
    if (fd >= 0) {
        DIR *d = fdopendir(fd);
        struct dirent *e;
        while (d && !rc && (e = readdir(d))) {
            if (e->d_name[0] == '.')
                continue;
            char sub[PATH_MAX];
            struct stat st;
            snprintf(sub, sizeof sub, "include/%s", e->d_name);
            if (fstatat(root_fd, sub, &st, 0) == 0 && S_ISDIR(st.st_mode))
                rc = scan_dir(g, sub, 0);
        }
        if (d)
            closedir(d);
        else
            close(fd);
    }
    if (!rc)
        rc = scan_dir(g, "src/managed", 1);
    if (!rc && g->n)
        qsort(g->v, g->n, sizeof *g->v, node_cmp);
    char **files = NULL;
    size_t n = 0, cap = 0;
    if (!rc && !only_managed)
        rc = list_unmanaged("src/unmanaged", &files, &n, &cap);
    for (size_t i = 0; !rc && i < n; i++)
        rc = scan_unmanaged_file(g, files[i]);
    free_strings(files, n);
    return rc;
}
