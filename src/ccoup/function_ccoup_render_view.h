// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_append_decl.h"
#include "function_ccoup_append_unmanaged.h"
#include "function_ccoup_block_level.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_drop_unparsed.h"
#include "function_ccoup_free_graph.h"
#include "function_ccoup_is_same_block.h"
#include "function_ccoup_load_graph.h"
#include "function_ccoup_pick_nodes.h"
#include "function_ccoup_print_settings.h"
/* Make the text of a view from its query. Needs ccoup_query_lock, like everything here
 * that has to do with views. */
static int ccoup_render_view(struct ccoup_view *v) {
  struct ccoup_graph g = {.names = {.project = ccoup_project_path}};
  const struct ccoup_node *last = NULL;
  /* In prefix, module and src, every block is a target. */
  int all_targets = !strchr(v->query, ' ') || !strncmp(v->query, "module ", 7) || !strncmp(v->query, "prefix ", 7);
  int rc = ccoup_load_graph(&g, !strcmp(v->query, "src") || !strncmp(v->query, "module ", 7));
  if (!rc) {
    ccoup_drop_unparsed(&g);
    rc = ccoup_pick_nodes(&g, v->query);
  }
  for (size_t i = 0; !rc && i < g.n; i++) {
    const struct ccoup_node *x = &g.v[i];
    if (!x->is_picked || (x->name && !strcmp(x->type, "enumerator"))) {
      continue;
    }
    /* Roles as bits for the keys of ccoup_setting_keys: targets, users, uses. */
    unsigned roles = all_targets ? 1u : 0u;
    int key, n_decls = 0;
    if (x->ns >= 0) {
      roles |= (x->is_target ? 1u : 0u) | (x->is_user ? 2u : 0u) | (x->is_use ? 4u : 0u);
      enum ccoup_level level = ccoup_block_level(&v->settings, roles, &key);
      rc = ccoup_append_decl(v, x, level, key, &g.names);
      continue;
    }
    /* `int a, b;` is shown once, with the roles of all that the query picked. Declarations
     * are in file order. */
    if (last && !strcmp(last->path, x->path) && last->first == x->first && last->last == x->last) {
      continue;
    }
    last = x;
    size_t j = i;
    while (j > 0 && !strcmp(g.v[j - 1].path, x->path)) {
      j--;
    }
    for (; x->name && j < g.n && !strcmp(g.v[j].path, x->path); j++) {
      const struct ccoup_node *y = &g.v[j];
      if (!y->name || strcmp(y->type, "enumerator") == 0 || !ccoup_is_same_block(x, y)) {
        continue;
      }
      n_decls++;
      if (y->is_picked) {
        roles |= (y->is_target ? 1u : 0u) | (y->is_user ? 2u : 0u) | (y->is_use ? 4u : 0u);
      }
    }
    enum ccoup_level level = ccoup_block_level(&v->settings, roles, &key);
    rc = ccoup_append_unmanaged(v, x, level, key, n_decls == 1);
  }
  ccoup_free_graph(&g);

  struct ccoup_buf all = {0}, settings = {0};
  rc = rc ? rc : ccoup_buf_str(&settings, "");
  if (!rc) {
    rc = ccoup_print_settings(&settings, &v->settings, "; ", "");
  }
  if (!rc) {
    rc = ccoup_buf_printf(&all, "// ccoup view %s: %s%s (%zu declarations)\n", v->id, v->query, settings.data,
                          v->n_blocks);
  }
  if (!rc && v->text.len) {
    rc = ccoup_buf_add(&all, v->text.data, v->text.len);
  }
  free(settings.data);
  free(v->text.data);
  v->text = all;
  return rc;
}
