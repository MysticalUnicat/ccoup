// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_original_path.h"
/* Add a link to the original of a path to c->base. */
static int ccoup_link_entry(const struct ccoup_check *c, const char *dir, const char *name) {
  char path[PATH_MAX], from[PATH_MAX], to[PATH_MAX];
  if (snprintf(path, sizeof path, "%s/%s", dir, name) >= PATH_MAX ||
      snprintf(to, sizeof to, "%s%s", c->base, path) >= PATH_MAX) {
    return -ENAMETOOLONG;
  }
  int rc = ccoup_original_path(from, c, path);
  return rc ? rc : symlink(from, to) != 0 ? -errno : 0;
}
