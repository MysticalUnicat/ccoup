// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_blocker.h"
static void ccoup_free_blockers(struct ccoup_blocker *b, size_t n) {
  for (size_t i = 0; b && i < n; i++) {
    free(b[i].why);
    free(b[i].waits);
    free(b[i].users);
  }
  free(b);
}
