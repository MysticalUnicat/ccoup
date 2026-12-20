// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "function_ccoup_query_hash.h"
/* If a query with this name, or for "prefix" with a beginning of it, has the hash, copy
 * it to query and return 1. type ends with a space. */
static int ccoup_fit_query(char query[NAME_MAX + 1], const char *type, const char *name, const char *hash) {
  char other[NAME_MAX + 1], got[9];
  size_t n = strlen(type), len = strlen(name);
  size_t shortest = strcmp(type, "prefix ") == 0 ? 1 : len;
  if (n + len >= sizeof other) {
    return 0;
  }
  strcpy(other, type);
  strcpy(other + n, name);
  for (; len > 0 && len >= shortest; len--) {
    other[n + len] = '\0';
    ccoup_query_hash(got, other);
    if (strcmp(got, hash) == 0) {
      strcpy(query, other);
      return 1;
    }
  }
  return 0;
}
