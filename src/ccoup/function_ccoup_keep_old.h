// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_file_text.h"
/* Remember the texts of the files that a plan is about to change, unless old has some
 * already. A missing file has none. */
static int ccoup_keep_old(struct ccoup_change_list *old, const struct ccoup_change_list *plan) {
  int rc = 0;
  for (size_t i = 0; !rc && i < plan->n; i++) {
    char *text = NULL;
    if (ccoup_change_find(old, plan->v[i].path)) {
      continue;
    }
    rc = ccoup_file_text(&text, plan->v[i].path);
    if (!rc) {
      rc = ccoup_change_set(old, plan->v[i].path, text);
    }
    free(text);
  }
  return rc;
}
