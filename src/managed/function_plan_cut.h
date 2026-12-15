// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_cached_decls.h"
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_cut.h"
#include "ccoup/struct_cut_range.h"
#include "function_add_cut.h"
#include "function_add_include.h"
#include "function_buf_add.h"
#include "function_buf_printf.h"
#include "function_buf_str.h"
#include "function_change_set.h"
#include "function_comment_line.h"
#include "function_has_word.h"
#include "function_line_start.h"
#include "function_read_file.h"
/* Plan an unmanaged file without the declarations of what is promoted, but with
 * an #include in their place. Comments on prototypes are moved to docs. */
static int plan_cut(struct change_list *plan, const char *path, const char *type,
                    const char *name, const char *include, struct buf *docs,
                    struct buf *why)
{
    struct cut c = {.type = type, .name = name};
    struct buf file = {0}, out = {0}, full = {0};
    int is_header = path[strlen(path) - 1] == 'h', n = 0;
    int rc = cached_decls(project_path, path, add_cut, &c);
    rc = c.rc ? c.rc : rc < 0 ? rc : read_file(&file, root_fd, path);
    const char *at = file.data; /* copied up to here */
    for (size_t i = 0; !rc && i < c.n; i++) {
        const struct cut_range *r = &c.v[i];
        if (!r->is_match)
            continue;
        for (size_t j = 0; !rc && j < c.n; j++)
            if (j != i && c.v[j].first <= r->last && r->first <= c.v[j].last) {
                buf_printf(why, "%s:%d declares something else too", path, r->first);
                rc = -EINVAL;
            }
        const char *start = line_start(file.data, comment_line(file.data, r->first));
        const char *code = line_start(file.data, r->first);
        const char *end = line_start(file.data, r->last + 1);
        if (!rc)
            rc = buf_add(&out, at, (size_t)(start - at));
        if (!rc && !r->is_definition)
            rc = buf_add(docs, start, (size_t)(code - start));
        if (!rc && is_header && *include && n == 0)
            rc = buf_printf(&out, "#include %s\n", include);
        else if (*end == '\n' && (!out.len || (out.len > 1 && out.data[out.len - 1] == '\n' &&
                                              out.data[out.len - 2] == '\n')))
            end++; /* do not leave two blank lines */
        at = end;
        n++;
    }
    if (!rc && n) {
        rc = buf_str(&out, at);
        /* Code needs the new header only if it is still using the name, or
         * maybe the constants of an enum. */
        int is_used = !is_header && *include &&
                      (has_word(out.data, name) || strcmp(type, "enum") == 0);
        if (!rc && is_used)
            rc = add_include(&full, out.data, include);
        if (!rc)
            rc = change_set(plan, path, is_used ? full.data : out.data);
    }
    free(c.v);
    free(file.data);
    free(out.data);
    free(full.data);
    return rc;
}
