// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_ccoup_cached_decls.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_cut.h"
#include "ccoup/struct_ccoup_cut_range.h"
#include "function_ccoup_add_cut.h"
#include "function_ccoup_add_include.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_comment_line.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_line_start.h"
#include "function_ccoup_read_file.h"
/* Plan an unmanaged file without the declarations of what is promoted, but with
 * an #include in their place. Comments on prototypes are moved to docs. */
static int ccoup_plan_cut(struct ccoup_change_list *plan, const char *path,
                          const char *type, const char *name, const char *include,
                          struct ccoup_buf *docs, struct ccoup_buf *why)
{
    struct ccoup_cut c = {.type = type, .name = name};
    struct ccoup_buf file = {0}, out = {0}, full = {0};
    int is_header = path[strlen(path) - 1] == 'h', n = 0;
    int rc = ccoup_cached_decls(ccoup_project_path, path, ccoup_add_cut, &c);
    rc = c.rc ? c.rc : rc < 0 ? rc : ccoup_read_file(&file, ccoup_root_fd, path);
    const char *at = file.data; /* copied up to here */
    for (size_t i = 0; !rc && i < c.n; i++) {
        const struct ccoup_cut_range *r = &c.v[i];
        if (!r->is_match)
            continue;
        for (size_t j = 0; !rc && j < c.n; j++)
            if (j != i && c.v[j].first <= r->last && r->first <= c.v[j].last) {
                ccoup_buf_printf(why, "%s:%d declares something else too", path,
                                 r->first);
                rc = -EINVAL;
            }
        const char *start =
            ccoup_line_start(file.data, ccoup_comment_line(file.data, r->first));
        const char *code = ccoup_line_start(file.data, r->first);
        const char *end = ccoup_line_start(file.data, r->last + 1);
        if (!rc)
            rc = ccoup_buf_add(&out, at, (size_t)(start - at));
        if (!rc && !r->is_definition)
            rc = ccoup_buf_add(docs, start, (size_t)(code - start));
        if (!rc && is_header && *include && n == 0)
            rc = ccoup_buf_printf(&out, "#include %s\n", include);
        else if (*end == '\n' &&
                 (!out.len || (out.len > 1 && out.data[out.len - 1] == '\n' &&
                               out.data[out.len - 2] == '\n')))
            end++; /* do not leave two blank lines */
        at = end;
        n++;
    }
    if (!rc && n) {
        rc = ccoup_buf_str(&out, at);
        /* Code needs the new header only if it is still using the name, or
         * maybe the constants of an enum. */
        int is_used = !is_header && *include &&
                      (ccoup_has_word(out.data, name) || strcmp(type, "enum") == 0);
        if (!rc && is_used)
            rc = ccoup_add_include(&full, out.data, include);
        if (!rc)
            rc = ccoup_change_set(plan, path, is_used ? full.data : out.data);
    }
    free(c.v);
    free(file.data);
    free(out.data);
    free(full.data);
    return rc;
}
