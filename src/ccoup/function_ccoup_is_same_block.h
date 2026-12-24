// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_node.h"
/* Whether two declarations are shown as one block of a view: they are the same, or on the
 * same unmanaged lines. */
static int ccoup_is_same_block(const struct ccoup_node *a, const struct ccoup_node *b) {
  return a == b || (a->ns < 0 && b->ns < 0 && a->name && b->name && strcmp(a->path, b->path) == 0 &&
                    a->first == b->first && a->last == b->last);
}
