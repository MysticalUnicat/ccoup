// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_cached_uses.h"
#include "function_ccoup_find_use.h"
#include "function_ccoup_is_same_block.h"
#include "function_ccoup_is_use_in.h"
/* Pick what the targets use. */
static void ccoup_pick_dependencies(struct ccoup_graph *g) {
  for (size_t i = 0; !g->rc && i < g->n; i++) {
    if (!g->v[i].is_target) {
      continue;
    }
    const struct ccoup_entry *e = ccoup_cached_uses(&g->names, g->v[i].path);
    if (!e) {
      g->rc = -ENOMEM;
    }
    for (size_t j = 0; e && !g->rc && j < e->n_uses; j++) {
      if (!ccoup_is_use_in(&e->uses[j], &g->v[i])) {
        continue;
      }
      ccoup_find_use(g, &e->uses[j], g->v[i].path);
      for (size_t k = 0; k < g->n_hits; k++) {
        struct ccoup_node *x = &g->v[g->hits[k]];
        x->is_picked = 1;
        x->is_use |= !ccoup_is_same_block(x, &g->v[i]);
      }
    }
  }
}
