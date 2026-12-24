// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_blocker.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_add_edge.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_cached_uses.h"
#include "function_ccoup_can_promote.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_find_unparsed.h"
#include "function_ccoup_is_available.h"
#include "function_ccoup_is_unmanaged_decl.h"
#include "function_ccoup_is_use_in.h"
/* Find out what keeps each unmanaged declaration from being promoted. b has an element for
 * every node of the graph. refused has the reasons of those that were tried in vain, with
 * "<type> <name>" instead of a path; it can be NULL. */
static int ccoup_find_blockers(struct ccoup_graph *g, const struct ccoup_change_list *refused,
                               struct ccoup_blocker *b) {
  int rc = 0;
  for (size_t i = 0; !rc && i < g->n; i++) {
    const struct ccoup_node *x = &g->v[i], *first;
    struct ccoup_buf why = {0}, id = {0};
    if (x->ns < 0 && !x->name) {
      b[i].is_blocked = 1;
      if (asprintf(&b[i].why, "%s cannot be parsed by itself", x->path) < 0) {
        b[i].why = NULL;
        rc = -ENOMEM;
      }
      continue;
    }
    if (!ccoup_is_unmanaged_decl(x)) {
      continue;
    }
    rc = ccoup_buf_printf(&id, "%s %s", x->type, x->name);
    const struct ccoup_change *c = rc ? NULL : ccoup_change_find(refused, id.data);
    b[i].is_blocked = !ccoup_can_promote(g, x, &why, &first) || c;
    if (first) { /* it can have a reason of its own, too */
      why.len = 0;
    }
    if (!rc && c) {
      why.len = 0;
      rc = ccoup_buf_str(&why, c->text);
    }
    rc = rc ? rc : g->rc;
    const struct ccoup_node *file;
    int is_parsed = 1;
    for (size_t at = 0; !rc && b[i].is_blocked && (file = ccoup_find_unparsed(g, x, &at));) {
      is_parsed &= strcmp(file->path, x->path) != 0;
      rc = ccoup_add_edge(b, i, (size_t)(file - g->v));
    }
    const struct ccoup_entry *e = NULL;
    if (!rc && b[i].is_blocked && is_parsed) {
      e = ccoup_cached_uses(&g->names, x->path);
    }
    for (size_t j = 0; !rc && e && j < e->n_uses; j++) {
      struct ccoup_buf reason = {0};
      if (ccoup_is_use_in(&e->uses[j], x) && !ccoup_is_available(g, x, &e->uses[j], &reason, &first)) {
        if (first) {
          rc = ccoup_add_edge(b, i, (size_t)(first - g->v));
        } else if (!why.len) {
          rc = ccoup_buf_str(&why, reason.data ? reason.data : "");
        }
      }
      free(reason.data);
    }
    if (!rc && why.len && !(b[i].why = strdup(why.data))) {
      rc = -ENOMEM;
    }
    free(why.data);
    free(id.data);
  }
  return rc;
}
