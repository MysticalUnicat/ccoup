// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_include_line.h"
#include "function_ccoup_include_path.h"
#include "function_ccoup_is_own_include.h"
/* Add the #include lines a file has to a list: its own ones if they can still
 * be found, or only those Ccoup would not add by itself. */
static int ccoup_old_includes(struct ccoup_include_list *l,
                              const struct ccoup_buf *file, int own)
{
    const char *s = file->data, *end = s + file->len;
    char include[512], path[PATH_MAX];
    while (s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        if (ccoup_include_line(include, sizeof include, s, next) &&
            ccoup_is_own_include(include) == own) {
            ccoup_include_path(path, sizeof path, include);
            int ok = !own || include[0] == '<' || strncmp(include, "\"../", 4) == 0 ||
                     ccoup_file_present(l->project, l->plan, path);
            if (ok && !ccoup_add_string(&l->v, &l->n, &l->cap, include))
                return -ENOMEM;
        }
        s = next;
    }
    return 0;
}
