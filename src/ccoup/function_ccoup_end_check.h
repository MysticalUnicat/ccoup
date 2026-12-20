// ccoup
#pragma once
#include <stdlib.h>
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_remove_copy.h"
static void ccoup_end_check(struct ccoup_check *c) {
  if (c->base[0]) {
    ccoup_remove_copy(c->base);
  }
  free(c->names.data);
  free(c->messages.data);
}
