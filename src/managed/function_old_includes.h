// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_include_list.h"
#include "function_add_string.h"
#include "function_file_present.h"
#include "function_include_line.h"
#include "function_include_path.h"
#include "function_is_own_include.h"
/* Add the #include lines a file has to a list: its own ones if they can still
 * be found, or only those Ccoup would not add by itself. */
static int old_includes(struct include_list *l, const struct buf *file, int own)
{
    const char *s = file->data, *end = s + file->len;
    char include[512], path[PATH_MAX];
    while (s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        if (include_line(include, sizeof include, s, next) &&
            is_own_include(include) == own) {
            include_path(path, sizeof path, include);
            int ok = !own || include[0] == '<' || strncmp(include, "\"../", 4) == 0 ||
                     file_present(l->project, l->plan, path);
            if (ok && !add_string(&l->v, &l->n, &l->cap, include))
                return -ENOMEM;
        }
        s = next;
    }
    return 0;
}
