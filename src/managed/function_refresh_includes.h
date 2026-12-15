// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_include_list.h"
#include "function_append_decl_text.h"
#include "function_buf_str.h"
#include "function_change_find.h"
#include "function_change_set.h"
#include "function_compose.h"
#include "function_free_include_list.h"
#include "function_has_word.h"
#include "function_list_managed.h"
#include "function_read_file.h"
#include "function_same_includes.h"
/* Plan new #include lines for the other managed files that mention a name whose
 * header was added, moved or removed. */
static int refresh_includes(struct change_list *plan, char **names, size_t n_names)
{
    char **paths = NULL;
    size_t n = 0, cap = 0;
    int rc = n_names ? list_managed(&paths, &n, &cap) : 0;
    for (size_t i = 0; i < n; i++) {
        struct buf file = {0}, text = {0}, out = {0}, errors = {0};
        struct include_list l = {.project = project_path, .plan = plan};
        int uses = 0;
        if (!rc && !change_find(plan, paths[i]))
            rc = read_file(&file, root_fd, paths[i]);
        for (size_t j = 0; !rc && file.len && j < n_names; j++)
            uses |= has_word(file.data, names[j]);
        if (uses) {
            rc = buf_str(&text, "");
            if (!rc)
                rc = append_decl_text(&text, file.data, file.len);
            if (!rc)
                rc = compose(&l, &out, &errors, paths[i], &file, text.data);
            if (!rc && !same_includes(&l, &file))
                rc = change_set(plan, paths[i], out.data);
        }
        free_include_list(&l);
        free(file.data);
        free(text.data);
        free(out.data);
        free(errors.data);
        free(paths[i]);
    }
    free(paths);
    return rc;
}
