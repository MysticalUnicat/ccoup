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
#include "ccoup/struct_buf.h"
#include "ccoup/struct_decls.h"
#include "ccoup/struct_unmanaged.h"
#include "ccoup/struct_view.h"
#include "function_append_decl.h"
#include "function_buf_add.h"
#include "function_buf_printf.h"
#include "function_decl_cmp.h"
#include "function_scan_dir.h"
#include "function_scan_unmanaged_dir.h"
/* Make /query/prefix/<v->prefix>.c. Needs query_lock, like everything here that
 * has to do with views. */
static int render_view(struct view *v)
{
    struct decls ds = {0};
    struct unmanaged u = {.prefix = v->prefix, .view = v};
    int rc = 0;

    /* include/<project_name>/ for every project name directory */
    int fd = openat(root_fd, "include", O_RDONLY | O_DIRECTORY);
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
                rc = scan_dir(&ds, sub, 0, v->prefix);
        }
        if (d)
            closedir(d);
        else
            close(fd);
    }
    if (!rc)
        rc = scan_dir(&ds, "src/managed", 1, v->prefix);
    if (!rc && ds.n)
        qsort(ds.v, ds.n, sizeof *ds.v, decl_cmp);
    for (size_t i = 0; !rc && i < ds.n; i++)
        rc = append_decl(v, &ds.v[i]);
    if (!rc)
        rc = scan_unmanaged_dir(&u, "src/unmanaged");

    struct buf all = {0};
    if (!rc)
        rc = buf_printf(&all, "// ccoup view %s: prefix %s (%zu declarations)\n",
                        v->id, v->prefix, v->n_blocks);
    if (!rc && v->text.len)
        rc = buf_add(&all, v->text.data, v->text.len);
    free(v->text.data);
    v->text = all;
    free(u.v);
    free(ds.v);
    return rc;
}
