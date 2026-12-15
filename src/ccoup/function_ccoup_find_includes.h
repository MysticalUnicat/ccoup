// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_include_name.h"
#include "function_ccoup_is_typedef.h"
#include "function_ccoup_names_text.h"
#include "function_ccoup_note_decl.h"
#include "function_ccoup_set_module.h"
#include "function_ccoup_sort_includes.h"
/* Work out the #include lines for a file with this text. Those it has are
 * ignored, except for headers that Ccoup knows nothing about. file is relative
 * to l->project. Returns as ccoup_parse_file() does. */
static int ccoup_find_includes(struct ccoup_include_list *l, const char *file,
                               const struct ccoup_buf *text, char **defines,
                               size_t n_defines)
{
    struct ccoup_buf stripped = {0};
    ccoup_set_module(l, file);
    int rc = ccoup_names_text(l, &stripped, text);
    size_t n_kept = l->n;
    if (!rc) {
        struct ccoup_parse_options options = {
            .decl = ccoup_note_decl,
            .free_name = ccoup_include_name,
            .is_typedef = ccoup_is_typedef,
            .arg = l,
            .defines = defines,
            .n_defines = n_defines,
            .text = stripped.data,
            .errors = l->errors,
        };
        rc = ccoup_parse_file(l->project, file, &options);
    }
    if (l->rc)
        rc = l->rc;
    if (n_kept) /* the unknown names are probably from those */
        while (l->n_unknown)
            free(l->unknown[--l->n_unknown]);
    int sorted = ccoup_sort_includes(l, file);
    free(stripped.data);
    return rc < 0 || !sorted ? rc : sorted;
}
