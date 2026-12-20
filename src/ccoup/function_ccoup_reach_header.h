// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <string.h>
#include "ccoup/struct_ccoup_check.h"
#include "function_ccoup_reach.h"
#include "function_ccoup_skip_dir.h"
/* Called before the parser opens a file, so that it finds what that includes. */
static void ccoup_reach_header(void *arg, const char *path) {
  struct ccoup_check *c = arg;
  char real[PATH_MAX];
  int rc = ccoup_skip_dir(path, c->base) ? ccoup_reach(c, path + strlen(c->base), real) : 0;
  /* The parser tells by itself if it cannot open a file. */
  if (rc && rc != -ENOENT && rc != -ENOTDIR && rc != -ELOOP && rc != -EACCES && !c->rc) {
    c->rc = rc;
  }
}
