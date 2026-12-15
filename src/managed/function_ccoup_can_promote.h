// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_use.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_cached_uses.h"
#include "function_ccoup_directive.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_is_available.h"
#include "function_ccoup_is_conditional.h"
#include "function_ccoup_is_decl_marker.h"
#include "function_ccoup_is_use_in.h"
#include "function_ccoup_line_start.h"
#include "function_ccoup_overlap.h"
#include "function_ccoup_read_file.h"
/* Whether an unmanaged declaration can be made a managed one. If not, says why. */
static int ccoup_can_promote(struct ccoup_graph *g, const struct ccoup_node *x,
                             struct ccoup_buf *why)
{
    struct ccoup_buf text = {0};
    const struct ccoup_node *other;
    char marker[2 * NAME_MAX];
    int ok = 0;
    snprintf(marker, sizeof marker, "%s %s", x->type, x->name);
    if (!ccoup_is_decl_marker(marker)) {
        ccoup_buf_printf(why, "there are no managed files for a %s", x->type);
        return 0;
    }
    if (strcmp(x->type, "global") == 0 && x->is_static) {
        ccoup_buf_printf(why, "a managed global cannot be static");
        return 0;
    }
    for (size_t i = 0; i < g->n; i++) {
        other = &g->v[i];
        if (other != x && other->name && strcmp(other->name, x->name) == 0 &&
            strcmp(other->type, x->type) == 0) {
            ccoup_buf_printf(why, "it is also in %s", other->path);
            return 0;
        }
    }
    if ((other = ccoup_overlap(g, x))) {
        ccoup_buf_printf(why, "it shares lines with %s %s", other->type, other->name);
        return 0;
    }
    for (size_t i = 0; i < g->n; i++) {
        if (g->v[i].name)
            continue;
        text.len = 0;
        int in_it = strcmp(g->v[i].path, x->path) == 0;
        if (in_it || (!ccoup_read_file(&text, ccoup_root_fd, g->v[i].path) && text.len &&
                      ccoup_has_word(text.data, x->name))) {
            ccoup_buf_printf(why, "%s cannot be parsed by itself%s", g->v[i].path,
                             in_it ? "" : ", and mentions it");
            goto done;
        }
    }
    const struct ccoup_entry *e = ccoup_cached_uses(&g->names, x->path);
    text.len = 0;
    int rc = e ? ccoup_read_file(&text, ccoup_root_fd, x->path) : -ENOMEM;
    if (rc) {
        g->rc = rc;
        goto done;
    }
    if (e->result) {
        ccoup_buf_printf(why, "%s has errors", x->path);
        goto done;
    }
    const char *first = ccoup_line_start(text.data, x->first);
    const char *end = ccoup_line_start(text.data, x->last + 1);
    char *code = strndup(first, (size_t)(end - first));
    if (!code) {
        g->rc = -ENOMEM;
        goto done;
    }
    int has_directive = 0;
    for (const char *s = code; *s; s = ccoup_line_start(s, 2))
        has_directive |= ccoup_directive(s, s + strcspn(s, "\n")) != NULL;
    const char *paren = strchr(code, '(');
    if (has_directive || ccoup_is_conditional(text.data, x->first)) {
        ccoup_buf_printf(why, "there is an #if or the like around or in it");
    } else if (strstr(text.data, "#pragma pack")) {
        ccoup_buf_printf(why, "%s has #pragma pack", x->path);
    } else if (!ccoup_has_word(code, x->name)) {
        ccoup_buf_printf(why, "a macro makes it");
    } else if (strcmp(x->type, "function") == 0 && !x->is_static && paren) {
        *(char *)paren = '\0';
        ok = !ccoup_has_word(code, "inline");
        if (!ok)
            ccoup_buf_printf(why, "it is inline but not static");
    } else {
        ok = 1;
    }
    free(code);
    int needs = 0, is_needed = 0; /* something of its header, by its header */
    for (size_t i = 0; ok && i < e->n_uses; i++) {
        const struct ccoup_use *u = &e->uses[i];
        int is_self = !strcmp(u->type, x->type) && !strcmp(u->name, x->name);
        if (ccoup_is_use_in(u, x))
            ok = ccoup_is_available(g, x, u, why);
        else
            is_needed |= is_self;
        needs |=
            !is_self && ccoup_is_use_in(u, x) && u->path && !strcmp(u->path, x->path);
    }
    if (ok && needs && is_needed && x->path[strlen(x->path) - 1] == 'h') {
        ccoup_buf_printf(why, "it and other code in %s need each other", x->path);
        ok = 0;
    }
done:
    free(text.data);
    return ok && !g->rc;
}
