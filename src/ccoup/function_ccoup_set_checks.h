// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_ccoup_checks.h"
#include "ccoup/struct_ccoup_view.h"
/* Set what can be checked in an unmanaged file that a view shows. */
static void ccoup_set_checks(struct ccoup_view *v, const char *path, enum ccoup_checks checks) {
  for (size_t i = 0; i < v->n_blocks; i++) {
    if (strcmp(v->blocks[i].path, path) == 0) {
      v->blocks[i].checks = checks;
    }
  }
}
