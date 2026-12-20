// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_read_file.h"
/* Get the text of a file in a mount. */
static int ccoup_read_mounted(struct ccoup_buf *b, const char *mount, const char *path) {
  char full[PATH_MAX];
  if (snprintf(full, sizeof full, "%s%s", mount, path) >= (int)sizeof full) {
    return -ENAMETOOLONG;
  }
  int rc = ccoup_buf_str(b, "");
  return rc ? rc : ccoup_read_file(b, AT_FDCWD, full);
}
