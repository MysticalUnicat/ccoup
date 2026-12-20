// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_buf.h"
/* Write the text of a view to a file in a mount, and close that. */
static int ccoup_write_mounted(int fd, const struct ccoup_buf *text) {
  int rc = 0;
  for (size_t done = 0; !rc && done < text->len;) {
    /* A mount checks the text after a part that is not whole blocks, which has to be the
     * last. The kernel could split a larger part anywhere. */
    size_t size = text->len - done < 65536 ? text->len - done : 65536;
    ssize_t n = write(fd, text->data + done, size);
    if (n < 0 && errno != EINTR) {
      rc = -errno;
    } else if (n > 0) {
      done += (size_t)n;
    }
  }
  if (close(fd) != 0 && !rc) {
    rc = -errno;
  }
  return rc;
}
