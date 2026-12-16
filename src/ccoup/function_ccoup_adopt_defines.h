// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
/* Use the -D options that a cache was made with. Each ends with a line break. */
static void ccoup_adopt_defines(const char *text) {
  size_t n = 0;
  for (const char *s = text; *s; s++) {
    n += *s == '\n';
  }
  char **v = calloc(n + 1, sizeof *v);
  for (size_t i = 0; v && i < n; i++) {
    size_t len = strcspn(text, "\n");
    if (!(v[i] = strndup(text, len))) {
      return;
    }
    text += len + 1;
  }
  if (v) {
    free(ccoup_project_defines);
    ccoup_project_defines = v;
    ccoup_n_project_defines = n;
  }
}
