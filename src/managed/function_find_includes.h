// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_parse_options.h"
#include "function_add_string.h"
#include "function_buf_str.h"
#include "function_find_managed.h"
#include "function_include_cmp.h"
#include "function_include_name.h"
#include "function_is_typedef.h"
#include "function_namespace_of.h"
#include "function_read_file.h"
#include "function_strip_includes.h"
/* Work out the #include lines for a file, given relative to l->project. Those
 * it has are ignored, except for headers that Ccoup knows nothing about.
 * Returns as parse_file() does. */
static int find_includes(struct include_list *l, const char *file, char **defines,
                         size_t n_defines)
{
    /* Macros that cannot be parsed if they are not known to be macros. */
    static const char prelude[] =
        "#include <assert.h>\n#include <inttypes.h>\n#include <stdalign.h>\n"
        "#include <stdarg.h>\n#include <stdbool.h>\n#include <stddef.h>\n"
        "#include <stdnoreturn.h>\n#line 1\n";
    char path[PATH_MAX], own[PATH_MAX], type[16];
    struct buf text = {0}, stripped = {0};
    int rc = snprintf(path, sizeof path, "%s/%s", l->project, file) < PATH_MAX
                 ? 0 : -ENAMETOOLONG;
    if (!rc)
        rc = read_file(&text, AT_FDCWD, path);
    if (!rc)
        rc = buf_str(&stripped, prelude);
    if (!rc && text.len)
        rc = strip_includes(l, &stripped, &text);
    size_t n_kept = l->n;
    if (!rc) {
        struct parse_options options = {
            .free_name = include_name, .is_typedef = is_typedef, .arg = l,
            .defines = defines, .n_defines = n_defines, .text = stripped.data,
        };
        rc = parse_file(l->project, file, &options);
    }
    if (l->rc)
        rc = l->rc;
    if (n_kept) /* the unknown names are probably from those */
        while (l->n_unknown)
            free(l->unknown[--l->n_unknown]);
    if (l->n)
        qsort(l->v, l->n, sizeof *l->v, include_cmp);

    /* A .c starts with the header that declares what it defines. */
    const char *slash = strrchr(file, '/'), *base = slash ? slash + 1 : file, *name;
    const char *dot = strrchr(base, '.');
    if (rc >= 0 && dot && strcmp(dot, ".c") == 0 && namespace_of(base, &name) >= 0) {
        char symbol[NAME_MAX + 1];
        snprintf(type, sizeof type, "%.*s", (int)(name - base - 1), base);
        snprintf(symbol, sizeof symbol, "%.*s", (int)(dot - name), name);
        if (find_managed(own, sizeof own, l->project, type, symbol)) {
            if (!add_string(&l->v, &l->n, &l->cap, own))
                rc = -ENOMEM;
            for (size_t i = 0; i < l->n; i++)
                if (strcmp(l->v[i], own) == 0) {
                    char *s = l->v[i];
                    memmove(l->v + 1, l->v, i * sizeof *l->v);
                    l->v[0] = s;
                }
        }
    }
    free(text.data);
    free(stripped.data);
    return rc;
}
