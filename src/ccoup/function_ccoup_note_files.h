// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_file_text.h"
/* Add the texts that files have before the planned changes to before, apart from those
 * that are in it already. */
static int ccoup_note_files(struct ccoup_change_list *before, const struct ccoup_change_list *plan) {
  int rc = 0;
  for (size_t i = 0; !rc && i < plan->n; i++) {
    char *text = NULL;
    if (ccoup_change_find(before, plan->v[i].path)) {
      continue;
    }
    rc = ccoup_file_text(&text, plan->v[i].path);
    if (!rc) {
      rc = ccoup_change_set(before, plan->v[i].path, text);
    }
    free(text);
  }
  return rc;
}
