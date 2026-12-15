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
#include "function_append_decl.h"
#include "function_buf_add.h"
#include "function_buf_str.h"
#include "function_decl_cmp.h"
#include "function_scan_dir.h"
#include "function_scan_unmanaged_dir.h"
/* Build the text of /query/prefix/<prefix>.c. */
static int render_prefix(const char *prefix, struct buf *out)
{
    struct decls ds = {0};
    struct unmanaged u = {.prefix = prefix};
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
                rc = scan_dir(&ds, sub, 0, prefix);
        }
        if (d)
            closedir(d);
        else
            close(fd);
    }
    if (!rc)
        rc = scan_dir(&ds, "src/managed", 1, prefix);
    if (!rc)
        rc = scan_unmanaged_dir(&u, "src/unmanaged");
    if (!rc && ds.n)
        qsort(ds.v, ds.n, sizeof *ds.v, decl_cmp);

    char line[PATH_MAX + 64];
    snprintf(line, sizeof line, "// ccoup query: prefix %s (%zu declarations)\n",
             prefix, ds.n + u.n);
    if (!rc)
        rc = buf_str(out, line);
    for (size_t i = 0; !rc && i < ds.n; i++)
        rc = append_decl(out, &ds.v[i]);
    if (!rc && u.text.len)
        rc = buf_add(out, u.text.data, u.text.len);
    free(u.text.data);
    free(u.v);
    free(ds.v);
    return rc;
}
