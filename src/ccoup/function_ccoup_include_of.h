// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "function_ccoup_include_line.h"
/* Find the line of a text that includes a file of the project, and copy what it includes.
 * Returns 0 if there is none. */
static int ccoup_include_of(char *include, size_t size, const char *text, const char *path) {
  int line = 1;
  for (const char *s = text, *end; *s; s = end, line++) {
    end = s + strcspn(s, "\n");
    end += *end == '\n';
    if (!ccoup_include_line(include, size, s, end)) {
      continue;
    }
    size_t n = strlen(include) - 2;
    memmove(include, include + 1, n);
    include[n] = '\0';
    const char *name = include, *last = path + strlen(path);
    while (strncmp(name, "../", 3) == 0 || strncmp(name, "./", 2) == 0) {
      name = strchr(name, '/') + 1;
    }
    n = strlen(name);
    if (n < (size_t)(last - path) && last[-(ptrdiff_t)n - 1] == '/' && strcmp(last - n, name) == 0) {
      return line;
    }
  }
  return 0;
}
