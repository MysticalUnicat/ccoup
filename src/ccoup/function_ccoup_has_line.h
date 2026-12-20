// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
/* Whether a text has the line that s starts with. */
static int ccoup_has_line(const struct ccoup_buf *text, const char *s) {
  size_t n = strcspn(s, "\n");
  for (const char *t = text->len ? text->data : ""; *t; t += *t == '\n') {
    size_t len = strcspn(t, "\n");
    if (len == n && memcmp(t, s, n) == 0) {
      return 1;
    }
    t += len;
  }
  return 0;
}
