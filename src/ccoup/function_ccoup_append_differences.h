// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_file_text.h"
/* Append a line for each file that is different now from what it was, like
 * ccoup_append_report(). */
static int ccoup_append_differences(struct ccoup_buf *out, const struct ccoup_change_list *old) {
  int rc = 0;
  for (size_t i = 0; !rc && i < old->n; i++) {
    const struct ccoup_change *c = &old->v[i];
    char *now = NULL;
    rc = ccoup_file_text(&now, c->path);
    if (!rc && (now && c->text ? strcmp(now, c->text) != 0 : now != c->text)) {
      rc = ccoup_buf_printf(out, "%s %s\n", !now ? "deleted" : c->text ? "changed" : "new", c->path);
    }
    free(now);
  }
  return rc;
}
