// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_code_start.h"
#include "function_ccoup_code_until.h"
#include "function_ccoup_skip_word.h"
/* Append what a view shows of a declaration at level signature: the comment above it, and
 * for a function its prototype, for a global its extern declaration or, if it is static,
 * its declaration without the value, and for a struct or union only its name. Returns 1,
 * 0 if there is no such signature and all of it is shown, or -ENOMEM. */
static int ccoup_view_signature(struct ccoup_buf *out, const char *type, const char *name, const char *text) {
  const char *code = ccoup_code_start(text), *end = code + strlen(code), *keyword = NULL;
  int is_function = strcmp(type, "function") == 0, is_global = strcmp(type, "global") == 0;
  if (is_function || is_global) {
    end = ccoup_code_until(code, is_function ? "{;" : "=;{");
    if (!end || end == code || (is_function ? *end != '{' : *end == '{')) {
      return 0;
    }
    while (end > code && isspace((unsigned char)end[-1])) {
      end--;
    }
  } else if (!strcmp(type, "struct") || !strcmp(type, "union")) {
    keyword = ccoup_skip_word(code, end, "struct") ? "struct" : ccoup_skip_word(code, end, "union") ? "union" : NULL;
    if (!keyword) {
      return 0;
    }
  } else {
    return 0;
  }
  int rc = ccoup_buf_add(out, text, (size_t)(code - text));
  if (!rc && keyword) {
    return (rc = ccoup_buf_printf(out, "%s %s;\n", keyword, name)) ? rc : 1;
  }
  if (!rc && is_global && !ccoup_skip_word(code, end, "static") && !ccoup_skip_word(code, end, "extern")) {
    rc = ccoup_buf_printf(out, "extern ");
  }
  if (!rc) {
    rc = ccoup_buf_add(out, code, (size_t)(end - code));
  }
  if (!rc) {
    rc = ccoup_buf_printf(out, ";\n");
  }
  return rc ? rc : 1;
}
