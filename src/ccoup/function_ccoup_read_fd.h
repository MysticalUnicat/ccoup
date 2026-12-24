// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
/* Append what can be read from an open file. */
static int ccoup_read_fd(struct ccoup_buf *b, int fd) {
  char tmp[8192];
  ssize_t n;
  int rc = 0;
  while ((n = read(fd, tmp, sizeof tmp)) > 0) {
    if ((rc = ccoup_buf_add(b, tmp, (size_t)n))) {
      break;
    }
  }
  return n < 0 ? -errno : rc;
}
