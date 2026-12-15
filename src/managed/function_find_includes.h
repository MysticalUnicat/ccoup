// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_parse_options.h"
#include "function_buf_str.h"
#include "function_include_name.h"
#include "function_is_typedef.h"
#include "function_note_decl.h"
#include "function_sort_includes.h"
#include "function_strip_includes.h"
/* Work out the #include lines for a file with this text. Those it has are
 * ignored, except for headers that Ccoup knows nothing about. file is relative
 * to l->project. Returns as parse_file() does. */
static int find_includes(struct include_list *l, const char *file,
                         const struct buf *text, char **defines, size_t n_defines)
{
    /* Macros that cannot be parsed if they are not known to be macros. */
    static const char prelude[] =
        "#include <assert.h>\n#include <inttypes.h>\n#include <stdalign.h>\n"
        "#include <stdarg.h>\n#include <stdbool.h>\n#include <stddef.h>\n"
        "#include <stdnoreturn.h>\n#line 1\n";
    struct buf stripped = {0};
    int rc = buf_str(&stripped, prelude);
    if (!rc && text->len)
        rc = strip_includes(l, &stripped, text);
    size_t n_kept = l->n;
    if (!rc) {
        struct parse_options options = {
            .decl = note_decl, .free_name = include_name, .is_typedef = is_typedef,
            .arg = l, .defines = defines, .n_defines = n_defines,
            .text = stripped.data, .errors = l->errors,
        };
        rc = parse_file(l->project, file, &options);
    }
    if (l->rc)
        rc = l->rc;
    if (n_kept) /* the unknown names are probably from those */
        while (l->n_unknown)
            free(l->unknown[--l->n_unknown]);
    int sorted = sort_includes(l, file);
    free(stripped.data);
    return rc < 0 || !sorted ? rc : sorted;
}
