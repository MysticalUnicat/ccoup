// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_reach.h"
#include "function_ccoup_show_path.h"
#include "function_ccoup_skip_dir.h"
/* Show a path that the parser told: relative to the project if it is in that, and never in
 * c->base. */
static void ccoup_checked_path(char out[PATH_MAX], const struct ccoup_check *c, const char *path) {
  char real[PATH_MAX];
  if (!ccoup_skip_dir(path, c->base)) {
    ccoup_show_path(out, PATH_MAX, c->root, path);
    return;
  }
  ccoup_reach(c, path + strlen(c->base), real);
  const char *rest = ccoup_skip_dir(real, c->root);
  snprintf(out, PATH_MAX, "%s", rest ? rest : real);
}
