// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_show_path.h"
/* Note if a file that is read is one that the save deletes. */
static void ccoup_note_taken(void *arg, const char *path) {
  struct ccoup_check *c = arg;
  char shown[PATH_MAX];
  ccoup_show_path(shown, sizeof shown, c->root, path);
  const struct ccoup_change *change = ccoup_change_find(c->plan, shown);
  if (change && !change->text) {
    snprintf(c->taken, sizeof c->taken, "%s", shown);
  }
}
