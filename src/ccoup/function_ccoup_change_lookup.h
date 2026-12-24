// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_change_find.h"
/* Find what is planned for a file, in a list or in what that is planned on top of. */
static const struct ccoup_change *ccoup_change_lookup(const struct ccoup_change_list *l, const char *path) {
  const struct ccoup_change *c = NULL;
  while (l && !(c = ccoup_change_find(l, path))) {
    l = l->base;
  }
  return c;
}
