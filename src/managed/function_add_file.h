// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_file.h"
#include "function_file_state.h"
#include "function_grow.h"
/* Note the current state of a file that a view shows a part of. */
static int add_file(struct view *v, const char *path)
{
    struct stat st;
    for (size_t i = 0; i < v->n_files; i++)
        if (strcmp(v->files[i].path, path) == 0)
            return 0;
    struct view_file f = {strdup(path), file_state(path)};
    if (!f.path || !grow((void **)&v->files, v->n_files, &v->cap_files, sizeof f)) {
        free(f.path);
        return -ENOMEM;
    }
    v->files[v->n_files++] = f;
    if (fstatat(root_fd, path, &st, 0) == 0 &&
        (st.st_mtim.tv_sec > v->mtime.tv_sec ||
         (st.st_mtim.tv_sec == v->mtime.tv_sec &&
          st.st_mtim.tv_nsec > v->mtime.tv_nsec)))
        v->mtime = st.st_mtim;
    return 0;
}
