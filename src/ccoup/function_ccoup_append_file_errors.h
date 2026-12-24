// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_file_text.h"
/* Append "error <path>: <message>" lines from errors, which has them by file, for the files
 * that the planned changes make different, before they are made. */
static int ccoup_append_file_errors(struct ccoup_buf *out, const struct ccoup_change_list *plan,
                                    const struct ccoup_change_list *errors) {
  int rc = 0;
  for (size_t i = 0; !rc && i < errors->n; i++) {
    const struct ccoup_change *c = errors->v[i].text ? ccoup_change_find(plan, errors->v[i].path) : NULL;
    char *now = NULL;
    if (!c || !c->text || (rc = ccoup_file_text(&now, c->path)) || (now && strcmp(now, c->text) == 0)) {
      free(now);
      continue;
    }
    for (const char *s = errors->v[i].text; !rc && *s; s += *s == '\n') {
      size_t n = strcspn(s, "\n");
      rc = ccoup_buf_printf(out, "error %s: %.*s\n", c->path, (int)n, s);
      s += n;
    }
    free(now);
  }
  return rc;
}
