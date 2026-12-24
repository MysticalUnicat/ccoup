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
/* Append a line for each file that the planned changes make different, before they are
 * made. */
static int ccoup_append_report(struct ccoup_buf *out, const struct ccoup_change_list *plan) {
  int rc = 0;
  for (size_t i = 0; !rc && i < plan->n; i++) {
    const struct ccoup_change *c = &plan->v[i];
    char *now = NULL;
    rc = ccoup_file_text(&now, c->path);
    if (!rc && (now && c->text ? strcmp(now, c->text) != 0 : now != c->text)) {
      rc = ccoup_buf_printf(out, "%s %s\n", !c->text ? "deleted" : now ? "changed" : "new", c->path);
    }
    free(now);
  }
  return rc;
}
