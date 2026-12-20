// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_query_types.h"
#include "function_ccoup_is_module.h"
#include "function_ccoup_skip_dir.h"
/* For CCOUP_V_VIEW, copies the query into rest, as in struct ccoup_view; for the ones
 * under /query/failed and /query/saved, what follows that. */
static enum ccoup_vkind ccoup_virtual_kind(const char *path, char *rest, size_t size) {
  const char *s;
  if (strcmp(path, "/src.c") == 0 || strcmp(path, "/query/src.c") == 0) {
    snprintf(rest, size, "src");
    return CCOUP_V_VIEW;
  }
  if ((s = ccoup_skip_dir(path, "/src")) || (s = ccoup_skip_dir(path, "/query/module"))) {
    size_t n = strlen(s);
    char module[NAME_MAX + 1];
    if (n < 3 || strcmp(s + n - 2, ".c") != 0 || n - 2 >= sizeof module) {
      return CCOUP_V_NONE;
    }
    snprintf(module, sizeof module, "%.*s", (int)n - 2, s);
    if (!ccoup_is_module(module) || strlen("module ") + n - 2 >= size) {
      return CCOUP_V_NONE;
    }
    snprintf(rest, size, "module %.*s", (int)n - 2, s);
    return CCOUP_V_VIEW;
  }
  if (strcmp(path, "/query") == 0) {
    return CCOUP_V_QUERY;
  }
  if (strcmp(path, "/query/.ccoup") == 0) {
    return CCOUP_V_PROJECT;
  }
  if (strcmp(path, "/query/module") == 0) {
    return CCOUP_V_MODULES;
  }
  if (strcmp(path, "/query/failed") == 0) {
    return CCOUP_V_FAILED;
  }
  if (strcmp(path, "/query/saved") == 0) {
    return CCOUP_V_SAVED;
  }
  int is_failed = (s = ccoup_skip_dir(path, "/query/failed")) != NULL;
  if (is_failed || (s = ccoup_skip_dir(path, "/query/saved"))) {
    if (strlen(s) >= size) {
      return CCOUP_V_NONE;
    }
    snprintf(rest, size, "%s", s);
    if (strchr(s, '/')) {
      return is_failed ? CCOUP_V_FAILED_FILE : CCOUP_V_SAVED_FILE;
    }
    return is_failed ? CCOUP_V_FAILED_VIEW : CCOUP_V_SAVED_VIEW;
  }
  if (!(s = ccoup_skip_dir(path, "/query"))) {
    return CCOUP_V_NONE;
  }
  for (const char *const *t = ccoup_query_types; *t; t++) {
    if (strcmp(s, *t) == 0) {
      return CCOUP_V_QUERY_TYPE;
    }
    const char *name = ccoup_skip_dir(s, *t);
    size_t n = name ? strlen(name) : 0;
    if (n < 3 || strcmp(name + n - 2, ".c") != 0 || strchr(name, '/') || strlen(*t) + 1 + n - 2 >= size) {
      continue;
    }
    snprintf(rest, size, "%.15s %.*s", *t, (int)n - 2, name);
    return CCOUP_V_VIEW;
  }
  return CCOUP_V_NONE;
}
