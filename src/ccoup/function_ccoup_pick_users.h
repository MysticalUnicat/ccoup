// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_use.h"
#include "function_ccoup_cached_uses.h"
#include "function_ccoup_find_use.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_is_same_block.h"
#include "function_ccoup_is_use_in.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_target_names.h"
/* Pick what uses the targets. */
static void ccoup_pick_users(struct ccoup_graph *g) {
  char **names = NULL;
  size_t n = 0, cap = 0;
  g->rc = ccoup_target_names(g, &names, &n, &cap);
  for (size_t i = 0, next; !g->rc && n && i < g->n; i = next) {
    const char *path = g->v[i].path;
    for (next = i + 1; next < g->n && !strcmp(g->v[next].path, path); next++)
      ;
    /* Parsing takes time, so only look at files that can matter. */
    struct ccoup_buf text = {0};
    int matters = 0;
    if (ccoup_read_file(&text, ccoup_root_fd, path) == 0 && text.len) {
      for (size_t j = 0; j < n; j++) {
        matters |= ccoup_has_word(text.data, names[j]);
      }
    }
    free(text.data);
    const struct ccoup_entry *e = matters ? ccoup_cached_uses(&g->names, path) : NULL;
    if (matters && !e) {
      g->rc = -ENOMEM;
    }
    for (size_t j = 0; e && !g->rc && j < e->n_uses; j++) {
      const struct ccoup_use *u = &e->uses[j];
      size_t k = 0;
      while (k < n && strcmp(names[k], u->name) != 0) {
        k++;
      }
      if (k == n) {
        continue;
      }
      ccoup_find_use(g, u, path);
      int is_target = 0;
      for (k = 0; k < g->n_hits; k++) {
        is_target |= g->v[g->hits[k]].is_target;
      }
      for (k = i; is_target && k < next; k++) {
        if (!ccoup_is_use_in(u, &g->v[k])) {
          continue;
        }
        g->v[k].is_picked = 1;
        for (size_t h = 0; h < g->n_hits; h++) {
          const struct ccoup_node *used = &g->v[g->hits[h]];
          g->v[k].is_user |= used->is_target && !ccoup_is_same_block(used, &g->v[k]);
        }
      }
    }
  }
  for (size_t i = 0; i < n; i++) {
    free(names[i]);
  }
  free(names);
}
