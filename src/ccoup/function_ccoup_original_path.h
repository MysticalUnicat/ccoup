// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_skip_dir.h"
/* Where to find the original of a path in c->base. The project can be below its own mount,
 * so that is not found by its path. That path is a link itself, which "/." passes. */
static int ccoup_original_path(char out[PATH_MAX], const struct ccoup_check *c, const char *path) {
  const char *rest = ccoup_skip_dir(path, c->root);
  int n = strcmp(path, c->root) == 0 ? snprintf(out, PATH_MAX, "%s/.", ccoup_project_path)
          : rest                     ? snprintf(out, PATH_MAX, "%s/%s", ccoup_project_path, rest)
                                     : snprintf(out, PATH_MAX, "%s", *path ? path : "/");
  return n < PATH_MAX ? 0 : -ENAMETOOLONG;
}
