// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_node.h"
/* Whether a node is an unmanaged declaration, and not a constant or a file with errors. */
static int ccoup_is_unmanaged_decl(const struct ccoup_node *x) {
  return x->ns < 0 && x->name && strcmp(x->type, "enumerator") != 0;
}
