// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
/* Leave out the declarations of unmanaged files that cannot be parsed. What stands for the
 * file stays; ccoup_scan_unmanaged_file() adds that before them. */
static void ccoup_drop_unparsed(struct ccoup_graph *g) {
  const char *path = NULL;
  size_t n = 0;
  for (size_t i = 0; i < g->n; i++) {
    struct ccoup_node *x = &g->v[i];
    if (x->name && path && strcmp(x->path, path) == 0) {
      free(x->path);
      free(x->module);
      free(x->type);
      free(x->name);
      continue;
    }
    path = x->name ? NULL : x->path;
    g->v[n++] = *x;
  }
  g->n = n;
}
