// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
/* Whether a header that was missing is there now, at a place where a file of the
 * project would find it. */
static int ccoup_is_header_found(const char *file, const char *header) {
  char path[PATH_MAX];
  const char *slash = strrchr(file, '/');
  int n = slash ? (int)(slash - file) : 0;
  const char *const dirs[] = {"include", "src", file};
  for (int i = 0; i < 3; i++) {
    snprintf(path, sizeof path, "%.*s/%s", i < 2 ? NAME_MAX : n, dirs[i], header);
    if (faccessat(ccoup_root_fd, path, F_OK, 0) == 0) {
      return 1;
    }
  }
  return header[0] == '/' && access(header, F_OK) == 0;
}
