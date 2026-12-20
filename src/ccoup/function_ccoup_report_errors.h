// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_printf.h"
/* Append a line for each error in the code of an edit. */
static int ccoup_report_errors(struct ccoup_buf *out, const char *marker, const struct ccoup_buf *errors) {
  int rc = 0;
  for (const char *s = errors->len ? errors->data : ""; !rc && *s; s += *s == '\n') {
    size_t n = strcspn(s, "\n");
    rc = ccoup_buf_printf(out, "error %s: %.*s\n", marker, (int)n, s);
    s += n;
  }
  return rc;
}
