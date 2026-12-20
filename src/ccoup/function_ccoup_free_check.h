// ccoup
#pragma once
#include <stdlib.h>
#include "ccoup/struct_ccoup_check.h"
static void ccoup_free_check(struct ccoup_check *c) {
  free(c->names.data);
  free(c->messages.data);
}
