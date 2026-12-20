// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_change.h"
#include "function_ccoup_planned_change.h"
static const char *ccoup_planned_text(void *arg, const char *path, int *is_deleted) {
  const struct ccoup_change *change = ccoup_planned_change(arg, path);
  *is_deleted = change && !change->text;
  return change ? change->text : NULL;
}
