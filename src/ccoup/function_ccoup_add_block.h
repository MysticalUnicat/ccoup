// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_grow.h"
/* Add a copy of a block to a view. */
static int ccoup_add_block(struct ccoup_view *v, const struct ccoup_view_block *b) {
  struct ccoup_view_block c = {
    .marker = strdup(b->marker),
    .text = strdup(b->text),
    .type = b->type ? strdup(b->type) : NULL,
    .name = b->name ? strdup(b->name) : NULL,
    .path = b->path ? strdup(b->path) : NULL,
    .first = b->first,
    .last = b->last,
    .is_target = b->is_target,
    .level = b->level,
    .key = b->key,
    .shown = b->shown ? strdup(b->shown) : NULL,
  };
  if (!c.marker || !c.text || (b->type && !c.type) || (b->name && !c.name) || (b->path && !c.path) ||
      (b->shown && !c.shown) || !ccoup_grow((void **)&v->blocks, v->n_blocks, &v->cap_blocks, sizeof c)) {
    free(c.marker);
    free(c.text);
    free(c.type);
    free(c.name);
    free(c.path);
    free(c.shown);
    return -ENOMEM;
  }
  v->blocks[v->n_blocks++] = c;
  return 0;
}
