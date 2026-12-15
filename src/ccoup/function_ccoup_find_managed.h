// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_decl_path.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_list_modules.h"
/* Find the header of a managed declaration by its file name. That of the file's
 * own module comes first; static functions of others do not count. Writes what
 * to put after #include to out and returns 1 if there is one. */
static int ccoup_find_managed(char *out, size_t size, const struct ccoup_include_list *l,
                              const char *type, const char *name)
{
    char path[PATH_MAX];
    char **v = NULL;
    size_t n = 0, cap = 0;
    int found = 0;
    if (l->module[0]) {
        ccoup_decl_path(path, "src", l->module, type, name, 'h');
        if (ccoup_file_present(l->project, l->plan, path)) {
            snprintf(out, size, "\"%s%s%s_%s.h\"", l->in_src ? "" : l->module,
                     l->in_src ? "" : "/", type, name);
            return 1;
        }
        ccoup_decl_path(path, "include", l->module, type, name, 'h');
        if (ccoup_file_present(l->project, l->plan, path)) {
            snprintf(out, size, "\"%s\"", path + 8);
            return 1;
        }
    }
    ccoup_list_modules(l->project, &v, &n, &cap);
    for (size_t i = 0; !found && i < n; i++) {
        ccoup_decl_path(path, "include", v[i], type, name, 'h');
        if ((found = ccoup_file_present(l->project, l->plan, path)))
            snprintf(out, size, "\"%s\"", path + 8);
    }
    ccoup_free_strings(v, n);
    return found;
}
