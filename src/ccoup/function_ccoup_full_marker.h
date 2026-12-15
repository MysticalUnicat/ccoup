// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_list_modules.h"
#include "function_ccoup_read_marker.h"
/* Fill in the module of a marker in a saved view that has none, if there is only
 * one it can mean. v is the view as it was read. */
static int ccoup_full_marker(char **marker, const struct ccoup_view *v,
                             struct ccoup_buf *reason)
{
    char module[NAME_MAX + 1], type[16], name[NAME_MAX + 1], *full;
    if (!ccoup_read_marker(*marker, module, type, name) || module[0])
        return 0;
    char **modules = NULL;
    size_t n = 0, n_modules = 0, cap = 0, len = strlen(*marker);
    for (size_t i = 0; i < v->n_blocks; i++) {
        const char *other = v->blocks[i].marker, *end = other + strlen(other) - len;
        if (v->blocks[i].name && end > other && end[-1] == ' ' && !strcmp(end, *marker)) {
            snprintf(module, sizeof module, "%.*s", (int)(end - other - 1), other);
            n++;
        }
    }
    int rc = 0;
    if (n == 0 && strncmp(v->query, "module ", 7) == 0) {
        snprintf(module, sizeof module, "%s", v->query + 7);
    } else if (n == 0) {
        rc = ccoup_list_modules(ccoup_project_path, &modules, &n_modules, &cap);
        if (n_modules == 1)
            snprintf(module, sizeof module, "%s", modules[0]);
        ccoup_free_strings(modules, n_modules);
    }
    if (!rc && (n > 1 || !module[0])) {
        ccoup_buf_printf(reason, "\"// ccoup %s\" does not say which module: "
                                 "\"// ccoup <module> %s\"\n", *marker, *marker);
        rc = -EINVAL;
    }
    if (!rc && asprintf(&full, "%s %s", module, *marker) < 0)
        rc = -ENOMEM;
    if (!rc) {
        free(*marker);
        *marker = full;
    }
    return rc;
}
