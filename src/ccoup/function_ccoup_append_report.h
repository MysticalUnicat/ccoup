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
/* Append a line for each file that is different now. */
static int ccoup_append_report(struct ccoup_buf *out, const struct ccoup_change_list *before) {
  int rc = 0;
  for (size_t i = 0; !rc && i < before->n; i++) {
    const struct ccoup_change *old = &before->v[i];
    char *now = NULL;
    rc = ccoup_file_text(&now, old->path);
    if (!rc && (now && old->text ? strcmp(now, old->text) != 0 : now != old->text)) {
      rc = ccoup_buf_printf(out, "%s %s\n", !now ? "deleted" : old->text ? "changed" : "new", old->path);
    }
    free(now);
  }
  return rc;
}
