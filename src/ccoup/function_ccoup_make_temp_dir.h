// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
static int ccoup_make_temp_dir(char dir[PATH_MAX]) {
  const char *tmp = getenv("TMPDIR");
  snprintf(dir, PATH_MAX, "%s/ccoup-XXXXXX", tmp && *tmp ? tmp : "/tmp");
  return mkdtemp(dir) ? 0 : -errno;
}
