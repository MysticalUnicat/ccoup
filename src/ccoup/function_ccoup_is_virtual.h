// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "function_ccoup_virtual_kind.h"
/* Whether a path in the mount is made up by Ccoup. A file of the project that
 * has the same path is hidden. So is the cache: closing it would undo its locks. */
static int ccoup_is_virtual(const char *path) {
  char rest[NAME_MAX + 1];
  return strncmp(path, "/.ccoup-cache.db", 16) == 0 || strcmp(path, "/query") == 0 ||
         strncmp(path, "/query/", 7) == 0 || ccoup_virtual_kind(path, rest, sizeof rest, NULL) != CCOUP_V_NONE;
}
