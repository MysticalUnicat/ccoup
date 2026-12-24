// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_is_unmanaged_decl.h"
/* Find an unmanaged declaration, other than a constant. */
static const struct ccoup_node *ccoup_find_unmanaged(const struct ccoup_graph *g, const char *type, const char *name) {
  for (size_t i = 0; i < g->n; i++) {
    const struct ccoup_node *x = &g->v[i];
    if (ccoup_is_unmanaged_decl(x) && !strcmp(x->name, name) && !strcmp(x->type, type)) {
      return x;
    }
  }
  return NULL;
}
