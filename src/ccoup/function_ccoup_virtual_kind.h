// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_query_types.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_errors_kind.h"
#include "function_ccoup_is_module.h"
#include "function_ccoup_read_setting.h"
#include "function_ccoup_skip_dir.h"
/* For CCOUP_V_VIEW, copies the query into rest, as in struct ccoup_view; for the ones
 * under /query/errors, /query/failed, /query/saved, /query/check and /query/checked, what
 * follows that. Only a path in /query/errors can be longer than NAME_MAX.
 * settings, if not NULL, gets those of the directories in /query that the path is in. */
static enum ccoup_vkind ccoup_virtual_kind(const char *path, char *rest, size_t size, struct ccoup_settings *settings) {
  const char *s;
  struct ccoup_settings got = {0};
  if (settings) {
    *settings = got;
  }
  if (strcmp(path, "/query/errors") == 0) {
    return CCOUP_V_ERRORS;
  }
  if ((s = ccoup_skip_dir(path, "/query/errors"))) {
    if (strlen(s) >= size) {
      return CCOUP_V_NONE;
    }
    snprintf(rest, size, "%s", s);
    return ccoup_errors_kind(s);
  }
  if (size > NAME_MAX + 1) {
    size = NAME_MAX + 1; /* a view with a longer query could not be saved */
  }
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
  if (strcmp(path, "/query/check") == 0) {
    return CCOUP_V_CHECK;
  }
  if (strcmp(path, "/query/checked") == 0) {
    return CCOUP_V_CHECKED;
  }
  int is_failed = (s = ccoup_skip_dir(path, "/query/failed")) != NULL;
  int is_checked = !is_failed && (s = ccoup_skip_dir(path, "/query/checked")) != NULL;
  if (is_failed || is_checked || (s = ccoup_skip_dir(path, "/query/saved"))) {
    if (strlen(s) >= size) {
      return CCOUP_V_NONE;
    }
    snprintf(rest, size, "%s", s);
    if (strchr(s, '/')) {
      return is_failed ? CCOUP_V_FAILED_FILE : is_checked ? CCOUP_V_CHECKED_FILE : CCOUP_V_SAVED_FILE;
    }
    return is_failed ? CCOUP_V_FAILED_VIEW : is_checked ? CCOUP_V_CHECKED_VIEW : CCOUP_V_SAVED_VIEW;
  }
  if ((s = ccoup_skip_dir(path, "/query/check"))) {
    if (strlen(s) >= size || strchr(s, '/')) {
      return CCOUP_V_NONE;
    }
    snprintf(rest, size, "%s", s);
    return CCOUP_V_CHECK_FILE;
  }
  if (!(s = ccoup_skip_dir(path, "/query"))) {
    return CCOUP_V_NONE;
  }
  /* Settings are directories that come first. What is below them is as in /query, but for
   * errors, failed, saved, check and checked. */
  if (memchr(s, '=', strcspn(s, "/"))) {
    char plain[PATH_MAX];
    for (size_t n; memchr(s, '=', n = strcspn(s, "/")); s += n + 1) {
      if (ccoup_read_setting(&got, s, n, NULL)) {
        return CCOUP_V_NONE;
      }
      if (!s[n]) {
        if (settings) {
          *settings = got;
        }
        return CCOUP_V_SETTINGS;
      }
    }
    snprintf(plain, sizeof plain, "/query/%s", s);
    enum ccoup_vkind kind = ccoup_virtual_kind(plain, rest, size, NULL);
    if (kind != CCOUP_V_VIEW && kind != CCOUP_V_QUERY_TYPE && kind != CCOUP_V_MODULES) {
      return CCOUP_V_NONE;
    }
    if (settings) {
      *settings = got;
    }
    return kind;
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
