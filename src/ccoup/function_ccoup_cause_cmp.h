// ccoup
#pragma once
#include "ccoup/struct_ccoup_cause.h"
/* Those that block most first. */
static int ccoup_cause_cmp(const void *a, const void *b) {
  const struct ccoup_cause *x = a, *y = b;
  if (x->n_blocked != y->n_blocked) {
    return x->n_blocked < y->n_blocked ? 1 : -1;
  }
  return x->order < y->order ? -1 : x->order > y->order;
}
