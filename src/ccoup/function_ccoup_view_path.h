// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_print_settings.h"
#include "function_ccoup_virtual_kind.h"
/* Get the path that the view of a query with settings has in a mount. Returns 0 if there is
 * no such query. */
static int ccoup_view_path(char path[PATH_MAX], const char *query, const struct ccoup_settings *settings) {
  char rest[NAME_MAX + 1];
  struct ccoup_buf dirs = {0};
  if (ccoup_buf_str(&dirs, "") || ccoup_print_settings(&dirs, settings, "", "/")) {
    free(dirs.data);
    return 0;
  }
  int n = snprintf(path, PATH_MAX, "/query/%s%s.c", dirs.data, query);
  free(dirs.data);
  char *space = strchr(path + strlen("/query/"), ' ');
  if (space) {
    *space = '/';
  }
  return n < PATH_MAX && ccoup_virtual_kind(path, rest, sizeof rest, NULL) == CCOUP_V_VIEW && strcmp(rest, query) == 0;
}
