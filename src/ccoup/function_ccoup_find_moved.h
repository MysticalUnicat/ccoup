// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_is_gone.h"
/* Find the declaration that a marker stands for which a view did not have: one
 * that is gone and only differs in the module or, if the view is about it, in the
 * name. Only one that the view shows in full can be it. Returns NULL if it is a new
 * declaration. */
static struct ccoup_view_block *ccoup_find_moved(struct ccoup_view *v, const struct ccoup_view *new,
                                                 const char *marker) {
  struct ccoup_view_block *found = NULL;
  const char *decl = strchr(marker, ' ');
  size_t n = (size_t)(strrchr(marker, ' ') - marker) + 1, n_found = 0;
  for (size_t i = 0; i < v->n_blocks; i++) {
    struct ccoup_view_block *b = &v->blocks[i];
    if (b->name && b->level == CCOUP_FULL && strcmp(strchr(b->marker, ' '), decl) == 0 && ccoup_is_gone(b, new)) {
      found = b;
      n_found++;
    }
  }
  for (size_t i = 0; !n_found && i < v->n_blocks; i++) {
    struct ccoup_view_block *b = &v->blocks[i];
    if (b->name && b->level == CCOUP_FULL && b->is_target && strncmp(b->marker, marker, n) == 0 &&
        ccoup_is_gone(b, new)) {
      return b;
    }
  }
  return n_found == 1 ? found : NULL; /* else it could be either of them */
}
