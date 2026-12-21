// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "function_ccoup_virtual_kind.h"
/* Whether a path in the mount is that of a view. */
static int ccoup_is_view_path(const char *path) {
  char prefix[NAME_MAX + 1];
  return ccoup_virtual_kind(path, prefix, sizeof prefix, NULL) == CCOUP_V_VIEW;
}
