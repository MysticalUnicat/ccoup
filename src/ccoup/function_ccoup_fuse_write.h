// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_handle_of.h"
#include "function_ccoup_resize_buf.h"
#include "function_ccoup_save_view.h"
static int ccoup_fuse_write(const char *path, const char *in, size_t size, off_t off, struct fuse_file_info *fi) {
  (void)path;
  struct ccoup_view_handle *h = ccoup_handle_of(fi);
  if (h->fd >= 0) {
    ssize_t n = pwrite(h->fd, in, size, off);
    return n < 0 ? -errno : (int)n;
  }
  size_t start = fi->flags & O_APPEND ? h->b.len : (size_t)off;
  int rc = start + size > 64 << 20 ? -EFBIG : start + size > h->b.len ? ccoup_resize_buf(&h->b, start + size) : 0;
  if (rc) {
    h->is_dirty = 0; /* closing must not save a part of the text */
    h->rc = rc;
    return rc;
  }
  memcpy(h->b.data + start, in, size);
  h->is_dirty = 1;
  /* Files are saved when closed, but not every editor looks at errors from
   * that (Kakoune does not). So tell about conflicts while writing: after a
   * part of a block that follows whole ones, which is most likely the last. A check
   * tells them in its report. */
  if (!h->check[0] && off % 4096 == 0 && size % 4096 != 0 && (rc = ccoup_save_view(&h->b, 1))) {
    h->is_dirty = 0; /* the text is already in /query/failed */
    h->rc = rc;
    return rc;
  }
  return (int)size;
}
