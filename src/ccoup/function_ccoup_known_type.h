// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
/* The constant string for a type that was read from the cache. */
static const char *ccoup_known_type(const char *type) {
  static const char *const all[] = {"struct",     "union", "enum", "typedef", "global", "function",
                                    "enumerator", "call",  "name", "macro",   NULL};
  for (int i = 0; type && all[i]; i++) {
    if (strcmp(all[i], type) == 0) {
      return all[i];
    }
  }
  return "unknown";
}
