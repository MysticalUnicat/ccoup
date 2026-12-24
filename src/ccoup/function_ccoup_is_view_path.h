// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "function_ccoup_virtual_kind.h"
/* Whether a path in the mount is that of a view, or one to write a view to to check it. */
static int ccoup_is_view_path(const char *path) {
  char prefix[NAME_MAX + 1];
  enum ccoup_vkind kind = ccoup_virtual_kind(path, prefix, sizeof prefix, NULL);
  return kind == CCOUP_V_VIEW || kind == CCOUP_V_CHECK_FILE;
}
