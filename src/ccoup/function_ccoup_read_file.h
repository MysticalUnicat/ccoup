// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_read_fd.h"
/* Append a file's text. A relative path starts at the directory dir_fd. */
static int ccoup_read_file(struct ccoup_buf *b, int dir_fd, const char *path) {
  int fd = openat(dir_fd, path, O_RDONLY);
  if (fd < 0) {
    return -errno;
  }
  int rc = ccoup_read_fd(b, fd);
  close(fd);
  return rc;
}
