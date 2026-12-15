// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_symbol.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_find_includes.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_is_decl_marker.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_with_old_includes.h"
/* Find out what the code of an edit declares. If it cannot be parsed, the edit
 * stays what it was. */
static int ccoup_identify(struct ccoup_edit *e, const struct ccoup_change_list *plan,
                          struct ccoup_buf *reason)
{
    struct ccoup_buf text = {0}, old = {0}, messages = {0};
    struct ccoup_include_list l = {
        .project = ccoup_project_path, .plan = plan, .errors = &messages,
    };
    int rc = e->old ? ccoup_read_file(&old, ccoup_root_fd, e->old->path) : 0;
    if (!rc)
        rc = ccoup_with_old_includes(&text, &old, e->text);
    if (!rc)
        rc = ccoup_find_includes(&l, e->path, &text, ccoup_project_defines,
                                 ccoup_n_project_defines);
    const struct ccoup_symbol *best = NULL;
    int best_score = 0, n = 0;
    for (size_t i = 0; rc >= 0 && i < l.n_decls; i++) {
        const struct ccoup_symbol *d = &l.decls[i];
        if (!d->is_definition)
            continue;
        int same_type = strcmp(d->type, e->type) == 0;
        int is_code = !strcmp(d->type, "function") || !strcmp(d->type, "global");
        int score = 1 + is_code + 4 * same_type +
                    8 * (same_type && strcmp(d->name, e->name) == 0);
        if (score > best_score) {
            best = d;
            best_score = score;
        }
    }
    for (size_t i = 0; best && i < l.n_decls; i++) {
        const struct ccoup_symbol *d = &l.decls[i];
        int is_code = !strcmp(d->type, "function") || !strcmp(d->type, "global");
        n += d->is_definition && (is_code || strcmp(d->type, best->type) == 0);
    }
    int broken = rc == 1;
    if (rc > 0)
        rc = 0;
    if (!rc && !broken && !best) {
        ccoup_buf_printf(reason, "%s: there is no definition in it\n", e->marker);
        rc = -EINVAL;
    } else if (!rc && !broken && n > 1) {
        ccoup_buf_printf(reason, "%s: there is more than one definition in it; put a "
                         "\"// ccoup <type> <name>\" line before each\n", e->marker);
        rc = -EINVAL;
    } else if (!rc && best && (!broken || best_score >= 8)) {
        char marker[2 * NAME_MAX];
        snprintf(marker, sizeof marker, "%s %s", best->type, best->name);
        if (!ccoup_is_decl_marker(marker)) {
            ccoup_buf_printf(reason, "%s: there is no managed file for a %s\n", e->marker,
                             best->type);
            rc = -EINVAL;
        } else if (strcmp(best->type, "global") == 0 && best->is_static) {
            ccoup_buf_printf(reason, "%s: a managed global cannot be static\n",
                             e->marker);
            rc = -EINVAL;
        }
        snprintf(e->type, sizeof e->type, "%s", best->type);
        snprintf(e->name, sizeof e->name, "%s", best->name);
        e->is_static = best->is_static;
    }
    ccoup_free_include_list(&l);
    free(text.data);
    free(old.data);
    free(messages.data);
    return rc;
}
