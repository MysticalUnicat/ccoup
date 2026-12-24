// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_read_file.h"
/* Find the next node, from *at on, for a file with errors that has a declaration or mentions
 * it. *at is then after it. Returns NULL if there is none. */
static const struct ccoup_node *ccoup_find_unparsed(const struct ccoup_graph *g, const struct ccoup_node *x,
                                                    size_t *at) {
  const struct ccoup_node *found = NULL;
  while (!found && *at < g->n) {
    const struct ccoup_node *y = &g->v[(*at)++];
    struct ccoup_buf text = {0};
    if (!y->name && (strcmp(y->path, x->path) == 0 || (!ccoup_read_file(&text, ccoup_root_fd, y->path) && text.len &&
                                                       ccoup_has_word(text.data, x->name)))) {
      found = y;
    }
    free(text.data);
  }
  return found;
}
