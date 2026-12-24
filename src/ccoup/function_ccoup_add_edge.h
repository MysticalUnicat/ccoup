// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/struct_ccoup_blocker.h"
#include "function_ccoup_grow.h"
/* Note that node x waits for node y, unless that is known. */
static int ccoup_add_edge(struct ccoup_blocker *b, size_t x, size_t y) {
  for (size_t i = 0; i < b[x].n_waits; i++) {
    if (b[x].waits[i] == y) {
      return 0;
    }
  }
  if (!ccoup_grow((void **)&b[x].waits, b[x].n_waits, &b[x].cap_waits, sizeof *b[x].waits) ||
      !ccoup_grow((void **)&b[y].users, b[y].n_users, &b[y].cap_users, sizeof *b[y].users)) {
    return -ENOMEM;
  }
  b[x].waits[b[x].n_waits++] = y;
  b[y].users[b[y].n_users++] = x;
  return 0;
}
