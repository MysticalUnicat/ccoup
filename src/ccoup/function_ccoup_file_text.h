// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_read_file.h"
/* Get a copy of the text of a project file, or NULL if it is missing. */
static int ccoup_file_text(char **out, const char *path) {
  struct ccoup_buf b = {0};
  int rc = ccoup_buf_str(&b, "");
  if (!rc) {
    rc = ccoup_read_file(&b, ccoup_root_fd, path);
  }
  if (rc) {
    free(b.data);
    b.data = NULL;
  }
  *out = b.data;
  return rc == -ENOENT ? 0 : rc;
}
