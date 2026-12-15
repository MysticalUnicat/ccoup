// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_append_decl_text.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_compose.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_list_managed.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_same_includes.h"
/* Plan new #include lines for the other managed files that mention a name whose
 * header was added, moved or removed. */
static int ccoup_refresh_includes(struct ccoup_change_list *plan, char **names,
                                  size_t n_names)
{
    char **paths = NULL;
    size_t n = 0, cap = 0;
    int rc = n_names ? ccoup_list_managed(&paths, &n, &cap) : 0;
    for (size_t i = 0; i < n; i++) {
        struct ccoup_buf file = {0}, text = {0}, out = {0}, errors = {0};
        struct ccoup_include_list l = {.project = ccoup_project_path, .plan = plan};
        int uses = 0;
        if (!rc && !ccoup_change_find(plan, paths[i]))
            rc = ccoup_read_file(&file, ccoup_root_fd, paths[i]);
        for (size_t j = 0; !rc && file.len && j < n_names; j++)
            uses |= ccoup_has_word(file.data, names[j]);
        if (uses) {
            rc = ccoup_buf_str(&text, "");
            if (!rc)
                rc = ccoup_append_decl_text(&text, file.data, file.len);
            if (!rc)
                rc = ccoup_compose(&l, &out, &errors, paths[i], &file, text.data);
            if (!rc && !ccoup_same_includes(&l, &file))
                rc = ccoup_change_set(plan, paths[i], out.data);
        }
        ccoup_free_include_list(&l);
        free(file.data);
        free(text.data);
        free(out.data);
        free(errors.data);
        free(paths[i]);
    }
    free(paths);
    return rc;
}
