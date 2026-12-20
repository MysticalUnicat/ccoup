// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "function_ccoup_virtual_kind.h"
/* Get the path that the view of a query has in a mount. Returns 0 if there is no such
 * query. */
static int ccoup_view_path(char path[PATH_MAX], const char *query) {
  char rest[NAME_MAX + 1];
  snprintf(path, PATH_MAX, "/query/%s.c", query);
  char *space = strchr(path, ' ');
  if (space) {
    *space = '/';
  }
  return ccoup_virtual_kind(path, rest, sizeof rest) == CCOUP_V_VIEW && strcmp(rest, query) == 0;
}
