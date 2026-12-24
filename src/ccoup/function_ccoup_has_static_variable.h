// ccoup
#pragma once
#include <ctype.h>
#include <string.h>
#include "function_ccoup_code_until.h"
#include "function_ccoup_skip_word.h"
/* Whether the body of a function, given with what is before it, has "static" in its code. */
static int ccoup_has_static_variable(const char *code) {
  const char *s = ccoup_code_until(code, "{");
  while (s && (s = ccoup_code_until(s, "s([{)]}"))) { /* so it stops at every bracket, too */
    int is_start = *s == 's' && !isalnum((unsigned char)s[-1]) && s[-1] != '_';
    if (is_start && ccoup_skip_word(s, s + strlen(s), "static")) {
      return 1;
    }
    s++;
  }
  return 0;
}
